#include "zoal_atc/telemetry/flight_timer.hpp"

#include "zoal_atc/traffic/traffic_picture.hpp"

#include <algorithm>

namespace zoal_atc::telemetry {

namespace {

constexpr double kMovingKts = 2.0;
// Moving this long is a departure from the stand, not the aircraft settling.
constexpr std::uint64_t kMovingMs = 2'000;
// Off the ground this long is flight, not a bounce.
constexpr std::uint64_t kAirborneMs = 5'000;
// At rest this long after landing, engines off, the flight is over.
constexpr std::uint64_t kParkedMs = 30'000;
// Before takeoff the wait is longer: a pushback ends with the engines off.
constexpr std::uint64_t kAbandonedMs = 10 * 60'000;
// A longer gap between samples is the sim loading, not time flown.
constexpr std::uint64_t kMaxGapMs = 10'000;
// A longer step between samples is the aircraft being moved, not flying.
constexpr double kMaxStepNm = 5.0;

} // namespace

void FlightTimer::begin(const FlightSample &s, std::int64_t out_ms) {
  started_ = true;
  record_ = {};
  record_.out_ms = out_ms;
  record_.aircraft_type = s.aircraft_type;
  record_.registration = s.registration;
  record_.max_altitude_ft = s.altitude_ft_msl;
  rest_since_.reset();
}

void FlightTimer::track_air(const FlightSample &s) {
  if (!s.on_ground) {
    if (!airborne_since_) {
      airborne_since_ = s;
    }
    if (!flown_ && s.steady_ms - airborne_since_->steady_ms >= kAirborneMs) {
      if (!started_) {
        begin(s, airborne_since_->wall_ms);
      }
      flown_ = true;
      record_.off_ms = airborne_since_->wall_ms;
    }
    return;
  }
  if (airborne_since_ && flown_ &&
      s.steady_ms - airborne_since_->steady_ms >= kAirborneMs) {
    record_.on_ms = s.wall_ms;
    record_.to = s.airport;
    ++(s.night ? record_.night_landings : record_.day_landings);
  }
  airborne_since_.reset();
}

std::optional<FlightRecord> FlightTimer::sample(const FlightSample &s) {
  const std::optional<FlightSample> before = last_;
  last_ = s;
  if (s.held || (before && before->held)) {
    // What was being timed resumes from here, so a pause counts toward nothing.
    const std::uint64_t gap = before ? s.steady_ms - before->steady_ms : 0;
    for (auto *since : {&moving_since_, &airborne_since_, &rest_since_}) {
      if (*since) {
        (*since)->steady_ms += gap;
      }
    }
    return std::nullopt;
  }

  if (started_ && before) {
    const std::uint64_t gap = s.steady_ms - before->steady_ms;
    if (gap <= kMaxGapMs) {
      record_.block_ms += gap;
      record_.night_ms += s.night ? gap : 0;
      record_.air_ms += s.on_ground ? 0 : gap;
    }
    const double step = traffic::distance_nm(before->latitude_deg, before->longitude_deg,
                                             s.latitude_deg, s.longitude_deg);
    record_.distance_nm += step <= kMaxStepNm ? step : 0.0;
    // Only what went down: fuel taken on is not fuel saved.
    record_.fuel_used_kg += std::max(0.0, before->fuel_kg - s.fuel_kg);
    record_.max_altitude_ft = std::max(record_.max_altitude_ft, s.altitude_ft_msl);
  }

  track_air(s);

  const bool moving = !s.on_ground || s.groundspeed_kts > kMovingKts;
  if (moving) {
    rest_since_.reset();
    if (!moving_since_) {
      moving_since_ = s;
    }
    if (!started_ && s.on_ground && s.steady_ms - moving_since_->steady_ms >= kMovingMs) {
      const std::string from = moving_since_->airport;
      begin(s, moving_since_->wall_ms);
      record_.from = from;
    }
    return std::nullopt;
  }
  moving_since_.reset();
  if (!started_) {
    return std::nullopt;
  }
  if (!rest_since_) {
    rest_since_ = s;
    rest_block_ms_ = record_.block_ms;
    rest_night_ms_ = record_.night_ms;
  }
  const std::uint64_t rested = s.steady_ms - rest_since_->steady_ms;
  if (!s.engine_running && rested >= (flown_ ? kParkedMs : kAbandonedMs)) {
    return finish();
  }
  return std::nullopt;
}

std::optional<FlightRecord> FlightTimer::finish() {
  std::optional<FlightRecord> out;
  if (started_ && flown_) {
    if (rest_since_) {
      record_.in_ms = rest_since_->wall_ms;
      record_.block_ms = rest_block_ms_;
      record_.night_ms = rest_night_ms_;
    }
    out = record_;
  }
  *this = FlightTimer();
  return out;
}

} // namespace zoal_atc::telemetry
