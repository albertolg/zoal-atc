#include "zoal_atc/telemetry/flight_timer.hpp"

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <optional>
#include <string>

namespace {

using zoal_atc::telemetry::FlightRecord;
using zoal_atc::telemetry::FlightSample;
using zoal_atc::telemetry::FlightTimer;

void require(bool condition, const std::string &message) {
  if (!condition) {
    std::cerr << "FAIL: " << message << "\n";
    std::exit(1);
  }
}

constexpr std::int64_t kWall = 1'000'000'000;

// A sim that runs for some seconds at a time, a sample each second.
struct Sim {
  FlightTimer timer;
  FlightSample s;

  Sim() {
    s.wall_ms = kWall;
    s.airport = "CYUL";
    s.aircraft_type = "C172";
    s.registration = "C-GABC";
    s.fuel_kg = 100;
  }

  std::optional<FlightRecord> run(int seconds) {
    std::optional<FlightRecord> ended;
    for (int i = 0; i < seconds; ++i) {
      s.steady_ms += 1000;
      s.wall_ms += 1000;
      if (auto flight = timer.sample(s)) {
        require(!ended, "a flight ends once");
        ended = flight;
      }
    }
    return ended;
  }
  void taxi() { s.on_ground = true; s.groundspeed_kts = 15; s.engine_running = true; }
  void fly() { s.on_ground = false; s.groundspeed_kts = 100; s.engine_running = true; }
  void stop(bool engines) { s.on_ground = true; s.groundspeed_kts = 0; s.engine_running = engines; }
};

void expect_time(std::int64_t got, std::int64_t seconds, const std::string &what) {
  require(got == kWall + seconds * 1000,
          what + ": " + std::to_string((got - kWall) / 1000) + " s, not " + std::to_string(seconds));
}

void test_flight() {
  Sim sim;
  sim.stop(false);
  sim.run(60);
  sim.taxi();
  sim.run(300);  // out at 61
  sim.fly();
  sim.s.altitude_ft_msl = 5500;
  sim.run(1000);  // off at 361
  sim.s.fuel_kg = 80;
  sim.run(1);
  sim.s.fuel_kg = 95;  // refuelled in the sim's menu: nothing is given back
  sim.s.night = true;
  sim.s.airport = "CYOW";
  sim.run(799);  // night from 1362
  sim.taxi();
  sim.run(200);  // on at 2161
  sim.stop(true);
  require(!sim.run(600), "engines running at the stand is still the flight");  // in at 2361
  sim.stop(false);
  const auto flight = sim.run(60);
  require(flight.has_value(), "engines off ends it");
  expect_time(flight->out_ms, 61, "out");
  expect_time(flight->off_ms, 361, "off");
  expect_time(flight->on_ms, 2161, "on");
  expect_time(flight->in_ms, 2361, "in");
  require(flight->from == "CYUL" && flight->to == "CYOW", "the airports");
  require(flight->aircraft_type == "C172" && flight->registration == "C-GABC", "the aircraft");
  // Counted from the sample that showed two seconds of movement.
  require(std::llabs(static_cast<long long>(flight->block_ms) - 2'300'000) <= 2000,
          "block " + std::to_string(flight->block_ms));
  require(flight->air_ms == 1'800'000, "air " + std::to_string(flight->air_ms));
  require(flight->night_ms == 1'000'000, "night " + std::to_string(flight->night_ms));
  require(flight->day_landings == 0 && flight->night_landings == 1, "one night landing");
  require(std::fabs(flight->fuel_used_kg - 20) < 1e-9, "fuel used");
  require(flight->max_altitude_ft == 5500, "max altitude");
  require(!sim.run(600) && !sim.timer.finish(), "parked is no second flight");
}

void test_taxi_is_no_flight() {
  Sim sim;
  sim.taxi();
  sim.run(300);
  sim.fly();
  sim.run(2);  // a bounce
  sim.stop(false);
  require(!sim.run(1200), "a taxi is not logged");
  require(!sim.timer.finish(), "nor when the sim closes");
}

void test_pushback_keeps_out() {
  Sim sim;
  sim.taxi();
  sim.s.engine_running = false;
  sim.run(60);
  sim.stop(false);
  sim.run(240);
  sim.taxi();
  sim.run(300);
  sim.fly();
  sim.run(600);
  const auto flight = sim.timer.finish();
  require(flight.has_value(), "left in the air is still hours flown");
  expect_time(flight->out_ms, 1, "out is the pushback");
  require(flight->on_ms == 0 && flight->in_ms == 0 && flight->to.empty(), "and never landed");
}

void test_pause_is_not_flown() {
  Sim sim;
  sim.fly();  // begun in the air
  sim.run(100);
  sim.s.held = true;
  sim.run(3600);
  sim.s.held = false;
  sim.run(100);
  const auto flight = sim.timer.finish();
  require(flight.has_value() && flight->from.empty(), "begun in the air, from nowhere");
  expect_time(flight->out_ms, 1, "out is when it began");
  require(flight->block_ms <= 200'000 && flight->block_ms >= 190'000,
          "a pause is not flown: " + std::to_string(flight->block_ms));
}

void test_circuits_and_distance() {
  Sim sim;
  sim.taxi();
  sim.run(60);
  for (int i = 0; i < 3; ++i) {
    sim.fly();
    for (int j = 0; j < 60; ++j) {
      sim.s.latitude_deg += 1.0 / 60.0 / 10.0;  // a tenth of a mile
      sim.run(1);
    }
    sim.taxi();
    sim.run(1);
    sim.fly();
    sim.run(2);  // bounced
    sim.taxi();
    sim.run(10);
  }
  sim.s.latitude_deg = 40;  // put somewhere else
  sim.run(1);
  const auto flight = sim.timer.finish();
  require(flight.has_value() && flight->day_landings == 3, "three landings, bounces aside");
  require(std::fabs(flight->distance_nm - 18.0) < 0.1,
          "distance " + std::to_string(flight->distance_nm));
}

} // namespace

int main() {
  test_flight();
  test_taxi_is_no_flight();
  test_pushback_keeps_out();
  test_pause_is_not_flown();
  test_circuits_and_distance();
  std::cout << "flight timer tests passed\n";
  return 0;
}
