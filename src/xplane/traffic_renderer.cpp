#include "traffic_renderer.hpp"

#include "zoal_atc/traffic/clock_sync.hpp"
#include "zoal_atc/traffic/config_slew.hpp"
#include "zoal_atc/gui/panel_paths.hpp"
#include "zoal_atc/traffic/ground_fit.hpp"
#include "zoal_atc/traffic/push_tug.hpp"

#include "XPMPAircraft.h"
#include "XPMPMultiplayer.h"
#include "XPLMDataAccess.h"
#include "XPLMInstance.h"
#include "XPLMPlugin.h"
#include "XPLMScenery.h"
#include "XPLMUtilities.h"

#include <iterator>
#include <fstream>
#include <filesystem>
#include <cmath>
#include <algorithm>
#include <cstring>

namespace zoal_atc::xplane {

namespace {

void copy_text(char *dst, std::size_t size, const std::string &src) {
  std::strncpy(dst, src.c_str(), size - 1);
  dst[size - 1] = '\0';
}

// The pushback tug: X-Plane's own Tug_GT110, shared by every aircraft and
// loaded the first time one is needed. It is copied, with its datarefs renamed,
// from the simulator's scenery into <plugin_root>/objects.
XPLMObjectRef g_tug_object = nullptr;
bool g_tug_objects_tried = false;

// Its animations, one value per instance, in this order. X-Plane feeds an
// instance's values only to datarefs that exist, so they are registered,
// reading zero.
const char *kTugDatarefs[] = {"zoal_atc/gt110/engine_running",
                              "zoal_atc/gt110/running_misc",
                              "zoal_atc/gt110/tire_rotation_angle_deg0",
                              "zoal_atc/gt110/tire_rotation_angle_deg1",
                              "zoal_atc/gt110/tire_rotation_angle_deg2",
                              "zoal_atc/gt110/tire_rotation_angle_deg3",
                              "zoal_atc/gt110/tire_rotation_angle_deg4",
                              "zoal_atc/gt110/tire_steer_deg",
                              "zoal_atc/gt110/towbar_heading_deg",
                              "zoal_atc/gt110/towbar_pitch_deg",
                              "zoal_atc/gt110/wiper_angle_deg0",
                              "zoal_atc/gt110/wiper_angle_deg1",
                              nullptr};
constexpr int kTugValues = 12;
XPLMDataRef g_tug_datarefs[kTugValues] = {};

float read_zero(void *) { return 0.0f; }

void tug_log(const std::string &text) {
  XPLMDebugString(("zoal-atc: traffic: pushback tug: " + text + "\n").c_str());
}

// Writes the adapted copy of the tug and copies its textures beside it. The
// path of the copy, or nothing where the simulator's tug cannot be read.
std::string prepare_tug_object() {
  namespace fs = std::filesystem;
  char system[1024] = {};
  XPLMGetSystemPath(system);
  char binary[1024] = {};
  XPLMGetPluginInfo(XPLMGetMyID(), nullptr, binary, nullptr, nullptr);
  const fs::path source = fs::u8path(system) / "Resources" / "default scenery" /
                          "airport scenery" / "Dynamic_Vehicles";
  const fs::path target = fs::u8path(gui::plugin_root_from_binary_path(binary)) / "objects";
  std::ifstream in(source / "Tug_GT110.obj", std::ios::binary);
  if (!in) {
    tug_log("cannot read " + (source / "Tug_GT110.obj").u8string());
    return {};
  }
  const std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
  std::error_code error;
  fs::create_directories(target, error);
  const fs::path copy = target / "push_tug_gt110.obj";
  std::ofstream out(copy, std::ios::binary | std::ios::trunc);
  out << traffic::adapt_gt110(text);
  out.close();
  if (!out) {
    tug_log("cannot write " + copy.u8string());
    return {};
  }
  // X-Plane takes the .dds beside a .png the object names, so both.
  for (const char *name : {"GT110albedo", "GT110_LIT", "GT110_NML"}) {
    for (const char *extension : {".png", ".dds"}) {
      const fs::path file = source / (std::string(name) + extension);
      if (fs::exists(file, error)) {
        fs::copy_file(file, target / file.filename(), fs::copy_options::overwrite_existing, error);
        if (error) {
          tug_log("cannot copy " + file.u8string());
        }
      }
    }
  }
  return copy.u8string();
}

bool load_tug_objects() {
  if (!g_tug_objects_tried) {
    g_tug_objects_tried = true;
    // Before the object is loaded, which is when it looks the names up.
    for (int i = 0; i < kTugValues; ++i) {
      g_tug_datarefs[i] = XPLMRegisterDataAccessor(
          kTugDatarefs[i], xplmType_Float, 0, nullptr, nullptr, read_zero, nullptr, nullptr,
          nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr);
    }
    const std::string path = prepare_tug_object();
    if (!path.empty()) {
      g_tug_object = XPLMLoadObject(path.c_str());
      tug_log((g_tug_object != nullptr ? "loaded " : "X-Plane could not load ") + path);
    }
  }
  return g_tug_object != nullptr;
}

void unload_tug_objects() {
  if (g_tug_object != nullptr) {
    XPLMUnloadObject(g_tug_object);
    g_tug_object = nullptr;
  }
  for (auto &dataref : g_tug_datarefs) {
    if (dataref != nullptr) {
      XPLMUnregisterDataAccessor(dataref);
      dataref = nullptr;
    }
  }
  g_tug_objects_tried = false;
}

// One aircraft's tug on screen: its instance, there only while the tug is.
class TugVisual {
public:
  TugVisual() = default;
  TugVisual(const TugVisual &) = delete;
  TugVisual &operator=(const TugVisual &) = delete;
  ~TugVisual() { hide(); }

  // On the terrain under it; the aircraft's height only if the probe misses.
  void show(const traffic::PushTug::Pose &pose, XPLMProbeRef probe, float y) {
    if (!load_tug_objects()) {
      return;
    }
    if (tug_ == nullptr) {
      tug_ = XPLMCreateInstance(g_tug_object, kTugDatarefs);
      if (tug_ == nullptr) {
        XPLMDebugString("zoal-atc: traffic: pushback tug could not be created\n");
        return;
      }
      XPLMDebugString("zoal-atc: traffic: pushback tug shown\n");
    }
    XPLMDrawInfo_t where{};
    where.structSize = sizeof(where);
    where.x = static_cast<float>(pose.x);
    where.y = y;
    where.z = static_cast<float>(pose.z);
    where.heading = static_cast<float>(pose.heading_deg);
    XPLMProbeInfo_t info{};
    info.structSize = sizeof(info);
    if (probe != nullptr &&
        XPLMProbeTerrainXYZ(probe, where.x, where.y, where.z, &info) == xplm_ProbeHitTerrain) {
      where.y = info.locationY;
    }
    const float wheels = static_cast<float>(pose.wheel_deg);
    const float values[kTugValues] = {
        1.0f, // engine running: its lights
        1.0f, // the towbar and the beacon shown
        wheels,
        wheels,
        wheels,
        wheels,
        wheels, // the towbar's own wheels
        static_cast<float>(pose.steer_deg),
        static_cast<float>(pose.towbar_deg),
        0.0f, // the bar level with a nose gear
        0.0f,
        0.0f};
    XPLMInstanceSetPosition(tug_, &where, values);
  }

  void hide() {
    if (tug_ != nullptr) {
      XPLMDestroyInstance(tug_);
      tug_ = nullptr;
    }
  }

private:
  XPLMInstanceRef tug_ = nullptr;
};

} // namespace

// One console track drawn by XPMP2. It holds no state of its own beyond what
// XPMP2 needs: where it is comes from the registry every frame.
class ConsoleAircraft : public XPMP2::Aircraft {
public:
  ConsoleAircraft(const traffic::Identity &who,
                  const traffic::TrafficRegistry &registry)
      : XPMP2::Aircraft(who.icao_type, who.airline, who.livery, who.mode_s, "",
                        who.callsign),
        id_(who.id), registry_(registry) {
    relabel(who);
    // Participants first for TCAS slots: a real pilot outranks an AI one.
    aiPrio = who.kind == traffic::TrafficKind::Participant ? 0 : 1;
    SetVisible(false); // until the first state is known
  }

  void relabel(const traffic::Identity &who) {
    label = who.callsign.empty() ? who.id : who.callsign;
    copy_text(acInfoTexts.icaoAcType, sizeof(acInfoTexts.icaoAcType), who.icao_type);
    copy_text(acInfoTexts.icaoAirline, sizeof(acInfoTexts.icaoAirline), who.airline);
    copy_text(acInfoTexts.flightNum, sizeof(acInfoTexts.flightNum), who.callsign);
    pilot_ = who.kind == traffic::TrafficKind::Participant;
    colour_label();
  }

  // Metres above the model's origin for its tag, by wake category as XPMP2
  // places its own labels: the model's height without reading its .obj.
  // Cached, since the model info is a copy; a remodel asks again.
  float label_height() {
    if (label_height_ < 0.0f) {
      if (GetModel() == nullptr) {
        return 7.0f; // no model matched yet: ask again next frame
      }
      const std::string wtc = GetModelInfo().doc8643WTC;
      label_height_ = wtc.empty() ? 7.0f : (wtc[0] == 'L' ? 3.0f : (wtc[0] == 'H' ? 8.0f : 7.0f));
    }
    return label_height_;
  }
  void forget_label_height() { label_height_ = -1.0f; }

  void set_tracked(bool tracked) {
    tracked_ = tracked;
    colour_label();
  }

  void UpdatePosition(float elapsed, int) override {
    auto s = registry_.state(id_, traffic::monotonic_seconds());
    if (!s) {
      tug_.reset();
      tug_visual_.hide();
      SetVisible(false);
      return;
    }
    // Gear, flaps and spoilers at their real travel speeds (#52).
    s = slew_.update(*s, elapsed);
    if (!IsVisible()) {
      SetVisible(true);
    }
    // Our own ground fit, not XPMP2's clamp, which only ever lifts.
    bClampToGround = false;
    SetLocation(s->lat_deg, s->lon_deg, s->alt_ft_msl, s->on_ground);
    fit_to_ground(s->on_ground, elapsed);
    SetHeading(static_cast<float>(s->heading_deg));
    update_tug(s->heading_deg, s->on_ground, elapsed, s->lights & traffic::kLightBeacon);
    SetPitch(static_cast<float>(s->pitch_deg));
    SetRoll(static_cast<float>(s->roll_deg));
    SetGearRatio(static_cast<float>(s->gear));
    SetFlapRatio(static_cast<float>(s->flaps));
    SetSpeedbrakeRatio(static_cast<float>(s->speedbrake));
    SetThrustRatio(static_cast<float>(s->thrust));
    SetLightsNav(s->lights & traffic::kLightNav);
    SetLightsBeacon(s->lights & traffic::kLightBeacon);
    SetLightsStrobe(s->lights & traffic::kLightStrobe);
    SetLightsTaxi(s->lights & traffic::kLightTaxi);
    SetLightsLanding(s->lights & traffic::kLightLanding);
    // Rough engine/prop animation from thrust; a real value can come later.
    SetEngineRotRpm(static_cast<float>(600.0 + 2000.0 * s->thrust));
    SetPropRotRpm(static_cast<float>(600.0 + 1800.0 * s->thrust));
    SetTireRotRpm(static_cast<float>(s->on_ground ? s->groundspeed_kts * 30.0 : 0.0));
  }

  ~ConsoleAircraft() override {
    if (probe_ != nullptr) {
      XPLMDestroyProbe(probe_);
    }
  }

private:
  // A tug for an AI aircraft going backwards. A participant is a real pilot
  // whose own sim has whatever tug it has.
  void update_tug(double heading_deg, bool on_ground, float elapsed, bool beacon) {
    if (pilot_) {
      return;
    }
    const auto pose =
        tug_.update(drawInfo.x, drawInfo.z, heading_deg, on_ground,
                    traffic::PushTug::nose_gear_ahead_m(acInfoTexts.icaoAcType), elapsed, beacon);
    if (pose) {
      tug_visual_.show(*pose, probe_, static_cast<float>(drawInfo.y - GetVertOfs()));
    } else {
      tug_visual_.hide();
    }
  }

  // Wheels on X-Plane's terrain rather than the console's field elevation
  // (traffic::GroundFit). Far above the ground the terrain is probed only now
  // and then: a cruising aircraft has nothing to fit.
  void fit_to_ground(bool on_ground, float elapsed) {
    const bool near_ground = on_ground || clearance_m_ < 1500.0 || fit_.offset() != 0.0;
    if (!near_ground && ++skipped_ < 30) {
      return;
    }
    skipped_ = 0;
    if (probe_ == nullptr) {
      probe_ = XPLMCreateProbe(xplm_ProbeY);
    }
    XPLMProbeInfo_t info{};
    info.structSize = sizeof(info);
    if (probe_ == nullptr ||
        XPLMProbeTerrainXYZ(probe_, drawInfo.x, drawInfo.y, drawInfo.z, &info) !=
            xplm_ProbeHitTerrain) {
      return;
    }
    const double terrain = static_cast<double>(info.locationY) + GetVertOfs();
    clearance_m_ = drawInfo.y - terrain;
    drawInfo.y = static_cast<float>(fit_.update(drawInfo.y, terrain, on_ground, elapsed));
  }

  // Cyan while the pilot tracks it from the panel's Traffic tab, green for a
  // person, XPMP2's yellow for the console's AI.
  void colour_label() {
    if (tracked_) {
      colLabel[0] = 0.3f; colLabel[1] = 0.85f; colLabel[2] = 1.0f;
    } else if (pilot_) {
      colLabel[0] = 0.4f; colLabel[1] = 1.0f; colLabel[2] = 0.4f;
    } else {
      colLabel[0] = 1.0f; colLabel[1] = 1.0f; colLabel[2] = 0.0f;
    }
  }

  std::string id_;
  bool pilot_ = false;
  bool tracked_ = false;
  float label_height_ = -1.0f;
  traffic::GroundFit fit_;
  traffic::ConfigSlew slew_;
  traffic::PushTug tug_;
  TugVisual tug_visual_;
  XPLMProbeRef probe_ = nullptr;
  double clearance_m_ = 0.0; // 0 until probed: probe from the start
  int skipped_ = 0;
  const traffic::TrafficRegistry &registry_;
};

TrafficRenderer::TrafficRenderer(const traffic::TrafficRegistry &registry)
    : registry_(registry) {}

TrafficRenderer::~TrafficRenderer() {
  remove_all();
  unload_tug_objects();
}

void TrafficRenderer::apply(const traffic::TrafficRegistry::Changes &changes) {
  for (const auto &id : changes.removed) {
    aircraft_.erase(id);
  }
  for (const auto &who : changes.added) {
    auto aircraft = std::make_unique<ConsoleAircraft>(who, registry_);
    aircraft->set_tracked(who.id == tracked_);
    aircraft_[who.id] = std::move(aircraft);
  }
  for (const auto &who : changes.remodelled) {
    if (auto found = aircraft_.find(who.id); found != aircraft_.end()) {
      found->second->ChangeModel(who.icao_type, who.airline, who.livery);
      found->second->forget_label_height();
      found->second->relabel(who);
    }
  }
  for (const auto &who : changes.relabelled) {
    if (auto found = aircraft_.find(who.id); found != aircraft_.end()) {
      found->second->relabel(who);
    }
  }
}

void TrafficRenderer::remove_all() { aircraft_.clear(); }

void TrafficRenderer::set_tracked(const std::string &id) {
  if (id == tracked_) {
    return;
  }
  if (auto found = aircraft_.find(tracked_); found != aircraft_.end()) {
    found->second->set_tracked(false);
  }
  tracked_ = id;
  if (auto found = aircraft_.find(tracked_); found != aircraft_.end()) {
    found->second->set_tracked(true);
  }
}

std::vector<TrafficRenderer::Anchor> TrafficRenderer::anchors() const {
  std::vector<Anchor> out;
  out.reserve(aircraft_.size());
  for (const auto &[id, aircraft] : aircraft_) {
    if (!aircraft->IsRendered()) {
      continue;
    }
    const XPLMDrawInfo_t &at = aircraft->drawInfo;
    out.push_back(Anchor{id, at.x, at.y + aircraft->label_height(), at.z,
                         aircraft->GetCameraDist()});
  }
  return out;
}

std::set<std::uint32_t> TrafficRenderer::mode_s_ids() const {
  std::set<std::uint32_t> ids;
  for (const auto &[id, aircraft] : aircraft_) {
    ids.insert(static_cast<std::uint32_t>(aircraft->GetModeS_ID()));
  }
  return ids;
}

} // namespace zoal_atc::xplane
