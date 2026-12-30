#ifndef ZOAL_ATC_TELEMETRY_FLIGHT_TIMER_HPP
#define ZOAL_ATC_TELEMETRY_FLIGHT_TIMER_HPP

#include <cstdint>
#include <optional>
#include <string>

namespace zoal_atc::telemetry {

// FlightSample is what the simulator says at one moment. The clocks are passed
// in, so a whole flight can be tested without a sim.
struct FlightSample {
  std::uint64_t steady_ms = 0; // a clock that never stops or jumps
  std::int64_t wall_ms = 0;    // Unix time
  bool held = false;           // paused, or showing a replay
  bool on_ground = true;
  bool engine_running = false;
  bool night = false;
  double groundspeed_kts = 0.0;
  double altitude_ft_msl = 0.0;
  double latitude_deg = 0.0;
  double longitude_deg = 0.0;
  double fuel_kg = 0.0;
  std::string airport; // the nearest one
  std::string aircraft_type;
  std::string registration;
};

// FlightRecord is one line of a pilot's logbook. A time that never happened, as
// when the flight was left in the air, is zero.
struct FlightRecord {
  std::string aircraft_type;
  std::string registration;
  std::string from;        // empty when the flight began in the air
  std::string to;          // empty when it never landed
  std::int64_t out_ms = 0; // first moved
  std::int64_t off_ms = 0; // left the ground
  std::int64_t on_ms = 0;  // last touched down
  std::int64_t in_ms = 0;  // came to rest
  // Time flown, with pauses left out.
  std::uint64_t block_ms = 0;
  std::uint64_t air_ms = 0;
  std::uint64_t night_ms = 0; // the part of block_ms flown at night
  int day_landings = 0;
  int night_landings = 0;
  double distance_nm = 0.0;
  double fuel_used_kg = 0.0;
  double max_altitude_ft = 0.0;
};

// FlightTimer times a flight from the aircraft first moving until it is at rest
// after landing with its engines off. An aircraft that only taxied has not
// flown, and gives no record.
class FlightTimer {
public:
  // sample returns the record of a flight that has just ended.
  std::optional<FlightRecord> sample(const FlightSample &s);

  // finish ends the flight where it is: another aircraft or airport was loaded,
  // or the sim is closing. nullopt when nothing was flown.
  std::optional<FlightRecord> finish();

private:
  void begin(const FlightSample &s, std::int64_t out_ms);
  void track_air(const FlightSample &s);

  FlightRecord record_;
  bool started_ = false;
  bool flown_ = false;
  // Each the time its state began, while it lasts.
  std::optional<FlightSample> moving_since_;
  std::optional<FlightSample> airborne_since_;
  std::optional<FlightSample> rest_since_;
  // Block and night time as they stood when the aircraft came to rest.
  std::uint64_t rest_block_ms_ = 0;
  std::uint64_t rest_night_ms_ = 0;
  std::optional<FlightSample> last_;
};

} // namespace zoal_atc::telemetry

#endif
