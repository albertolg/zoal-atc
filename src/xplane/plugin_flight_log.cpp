#include "plugin_flight_log.hpp"

#include "plugin_runtime.hpp"
#include "sim_datarefs.hpp"
#include "sim_weather.hpp"
#include "zoal_atc/telemetry/flight_timer.hpp"
#include "zoal_atc/telemetry/ownship_identity.hpp"
#include "zoal_atc/telemetry/telemetry_frame.hpp"
#include "zoal_atc/transport/json_util.hpp"

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <mutex>
#include <optional>
#include <string>
#include <utility>

namespace zoal_atc::xplane::plugin {

namespace {

constexpr std::uint64_t kSampleEveryMs = 500;
constexpr int kMaxEngines = 16;
constexpr int kAircraftNameWidth = 40;
// The end of civil twilight.
constexpr double kNightSunPitchDeg = -6.0;

telemetry::FlightTimer g_flight_timer;
std::uint64_t g_last_sample_ms = 0;

std::mutex g_plan_mutex;
std::optional<std::string> g_pending_plan;

std::int64_t wall_ms() {
  return std::chrono::duration_cast<std::chrono::milliseconds>(
             std::chrono::system_clock::now().time_since_epoch())
      .count();
}

void log_flight(const std::optional<telemetry::FlightRecord> &flight) {
  if (!flight || !g_logbook) {
    return;
  }
  log_line(g_logbook->record_flight(*flight) ? "flight written to the logbook"
                                             : "flight could not be written to the logbook");
}

std::string aircraft_name(XPLMDataRef ref) {
  return telemetry::tcas_string_at(read_array_b(ref, kAircraftNameWidth), 0,
                                   kAircraftNameWidth);
}

void take_pending_plan() {
  std::optional<std::string> plan;
  {
    std::lock_guard<std::mutex> lock(g_plan_mutex);
    plan.swap(g_pending_plan);
  }
  if (!plan || !g_logbook) {
    return;
  }
  if (transport::json_bool_field(*plan, "newFlight").value_or(false)) {
    end_flight_log();
  }
  g_logbook->record_plan(*plan);
}

} // namespace

void queue_flight_plan(std::string payload_json) {
  std::lock_guard<std::mutex> lock(g_plan_mutex);
  g_pending_plan = std::move(payload_json);
}

void tick_flight_log() {
  take_pending_plan();
  const std::uint64_t now = monotonic_ms();
  if (now - g_last_sample_ms < kSampleEveryMs) {
    return;
  }
  g_last_sample_ms = now;

  telemetry::FlightSample s;
  s.steady_ms = now;
  s.wall_ms = wall_ms();
  s.held = read_i(g_datarefs.paused) != 0 || read_i(g_datarefs.in_replay) != 0;
  s.on_ground = read_i(g_datarefs.onground_any) != 0;
  const auto engines = read_array_i(g_datarefs.engine_burning, kMaxEngines);
  s.engine_running =
      std::any_of(engines.begin(), engines.end(), [](std::int32_t on) { return on != 0; });
  s.night = read_f(g_datarefs.sun_pitch_deg) < kNightSunPitchDeg;
  s.groundspeed_kts = telemetry::mps_to_knots(read_f(g_datarefs.groundspeed_mps));
  s.altitude_ft_msl = telemetry::meters_to_feet(read_d(g_datarefs.elevation_m));
  s.latitude_deg = read_d(g_datarefs.latitude);
  s.longitude_deg = read_d(g_datarefs.longitude);
  s.fuel_kg = read_f(g_datarefs.fuel_total_kg);
  s.airport = airport_id();
  s.aircraft_type = aircraft_name(g_datarefs.acf_icao);
  s.registration = aircraft_name(g_datarefs.acf_tailnum);
  log_flight(g_flight_timer.sample(s));
}

const gui::LogbookStats *logbook_figures(gui::LogbookRange range) {
  static gui::LogbookStats stats;
  static std::uint64_t seen_revision = 0;
  static std::int64_t seen_day = 0;
  if (!g_logbook) {
    return nullptr;
  }
  const std::uint64_t revision = g_logbook->flights_revision();
  const std::int64_t today = gui::day_of(wall_ms());
  if (revision == 0 || revision != seen_revision || range != stats.range || today != seen_day) {
    stats = gui::logbook_stats(g_logbook->flights(), range, today);
    seen_revision = g_logbook->flights_revision();
    seen_day = today;
  }
  return &stats;
}

void end_flight_log() {
  log_flight(g_flight_timer.finish());
  if (g_logbook) {
    g_logbook->end_flight();
  }
}

} // namespace zoal_atc::xplane::plugin
