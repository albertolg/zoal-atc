#include "plugin_flight_log.hpp"

#include "plugin_runtime.hpp"
#include "sim_datarefs.hpp"
#include "sim_weather.hpp"
#include "zoal_atc/telemetry/flight_timer.hpp"
#include "zoal_atc/telemetry/ownship_identity.hpp"
#include "zoal_atc/telemetry/telemetry_frame.hpp"

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <optional>

namespace zoal_atc::xplane::plugin {

namespace {

constexpr std::uint64_t kSampleEveryMs = 500;
constexpr int kMaxEngines = 16;
constexpr int kAircraftNameWidth = 40;
// The end of civil twilight.
constexpr double kNightSunPitchDeg = -6.0;

telemetry::FlightTimer g_flight_timer;
std::uint64_t g_last_sample_ms = 0;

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

} // namespace

void tick_flight_log() {
  const std::uint64_t now = monotonic_ms();
  if (now - g_last_sample_ms < kSampleEveryMs) {
    return;
  }
  g_last_sample_ms = now;

  telemetry::FlightSample s;
  s.steady_ms = now;
  s.wall_ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                  std::chrono::system_clock::now().time_since_epoch())
                  .count();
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

void end_flight_log() { log_flight(g_flight_timer.finish()); }

} // namespace zoal_atc::xplane::plugin
