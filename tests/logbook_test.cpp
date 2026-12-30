#include "test_support.hpp"
#include "zoal_atc/gui/logbook.hpp"

#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>
#include <thread>

using test::require;

namespace {

std::string slurp(const std::filesystem::path &path) {
  std::ifstream in(path, std::ios::binary);
  return std::string(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
}

std::size_t logs_in(const std::filesystem::path &dir) {
  std::size_t n = 0;
  for (const auto &entry : std::filesystem::directory_iterator(dir)) {
    if (entry.path().extension() == ".log") {
      ++n;
    }
  }
  return n;
}

} // namespace

int main() {
  using zoal_atc::gui::Logbook;
  const auto root = std::filesystem::temp_directory_path() / "zoal-atc-logbook-test";
  std::filesystem::remove_all(root);

  Logbook book(root.string());
  book.set_callsign("ACA4096");
  book.set_language("es");

  // A controller line heard in Spanish: the Spanish under es/, its English in
  // the English log.
  require(
      book.record(
          R"({"kind":"atc","text":"ACA4096, colación correcta.","english":"ACA4096, readback correct.","language":"es","station":"Toronto Clearance","at":"2026-11-22T22:51:05.123Z"})"),
      "a line is recorded");
  // A pilot call by button: the same, the other way round.
  require(
      book.record(
          R"({"kind":"pilot","text":"Toronto Clearance, ACA4096, solicito rodaje","english":"Toronto Clearance, ACA4096, request taxi","at":"2026-11-22T22:51:20Z"})"),
      "the pilot's line is recorded");
  // A line with no English beside it is English already.
  require(
      book.record(
          R"({"kind":"atc","text":"ACA4096, roger.","station":"Toronto Clearance","at":"2026-11-22T22:52:00Z"})"),
      "an English line is recorded");
  // Delivered again: not written twice.
  require(
      book.record(
          R"({"kind":"atc","text":"ACA4096, colación correcta.","english":"ACA4096, readback correct.","language":"es","station":"Toronto Clearance","at":"2026-11-22T22:51:05.123Z"})"),
      "a redelivery is accepted");
  require(!book.record(R"({"kind":"atc","at":"2026-11-22T22:52:00Z"})"),
          "a payload with no words is no line");
  // Another aircraft's exchange on the frequency, either side of it: not kept.
  require(
      !book.record(
          R"({"kind":"atc","text":"JZA450, taxi via Alpha.","overheard":true,"addressedTo":"JZA450","station":"Toronto Ground","at":"2026-11-22T22:52:10Z"})"),
      "an overheard controller is not recorded");
  require(
      !book.record(
          R"({"kind":"pilot","text":"Taxi via Alpha, JZA450","overheard":true,"spokenBy":"JZA450","at":"2026-11-22T22:52:15Z"})"),
      "an overheard pilot is not recorded");

  const std::string english = slurp(root / "ACA4096-2026-11-22-2251Z.log");
  const std::string spanish = slurp(root / "es" / "ACA4096-2026-11-22-2251Z.log");
  require(english == "[22:51:05Z] Toronto Clearance: ACA4096, readback correct.\n"
                     "[22:51:20Z] ACA4096: Toronto Clearance, ACA4096, request taxi\n"
                     "[22:52:00Z] Toronto Clearance: ACA4096, roger.\n",
          "the English log:\n" + english);
  require(spanish == "[22:51:05Z] Toronto Clearance: ACA4096, colación correcta.\n"
                     "[22:51:20Z] ACA4096: Toronto Clearance, ACA4096, solicito rodaje\n"
                     "[22:52:00Z] Toronto Clearance: ACA4096, roger.\n",
          "the Spanish log:\n" + spanish);

  // A flight: its plan, what was said, its times, and its row in flights.csv.
  {
    const auto dir = root / "flights";
    const std::string plan =
        R"({"hasPlan":true,"callsign":"ACA401","origin":"CYUL","destination":"CYYZ","cruiseAltFt":34000,"aircraftIcao":"A320","route":"DUNUP Q905 LEPOS","importedAt":"2026-11-22T21:00:00Z","newFlight":false})";
    const std::string plan_text = "======== FLIGHT PLAN ========\n"
                                  "Callsign      ACA401\n"
                                  "Aircraft      A320\n"
                                  "From          CYUL\n"
                                  "To            CYYZ\n"
                                  "Cruise        34000 ft\n"
                                  "Route         DUNUP Q905 LEPOS\n"
                                  "=============================\n";
    const auto file = dir / "ACA401-2026-11-22-2200Z.log";
    Logbook flown(dir.string());
    flown.set_callsign("ACA401");
    {
      require(!flown.record_plan(R"({"hasPlan":false})"), "no plan is no plan");
      require(flown.record_plan(plan), "a plan is taken");
      require(!std::filesystem::exists(file), "a plan alone leaves no file");
      flown.record(
          R"({"kind":"atc","text":"ACA401, roger.","station":"Ground","at":"2026-11-22T22:00:00Z"})");
      flown.record_plan(plan); // reloaded: the same plan is not written again
      flown.record(
          R"({"kind":"atc","text":"ACA401, taxi.","station":"Ground","at":"2026-11-22T22:01:00Z"})");
    }
    // Past midnight it is still the same flight.
    flown.record(
        R"({"kind":"atc","text":"ACA401, cleared to land.","station":"Tower","at":"2026-11-23T00:10:00Z"})");
    zoal_atc::telemetry::FlightRecord flight;
    flight.aircraft_type = "A320";
    flight.registration = "C-FD,SN";
    flight.from = "CYUL";
    flight.to = "CYYZ";
    flight.out_ms = 1795385100000; // 2026-11-22T22:05:00Z
    flight.off_ms = flight.out_ms + 10 * 60'000;
    flight.on_ms = flight.out_ms + 70 * 60'000;
    flight.in_ms = flight.out_ms + 75 * 60'000;
    flight.block_ms = 75 * 60'000;
    flight.air_ms = 60 * 60'000;
    flight.night_ms = 5 * 60'000;
    flight.day_landings = 1;
    flight.distance_nm = 273.4;
    flight.fuel_used_kg = 2900.6;
    flight.max_altitude_ft = 34010;
    require(flown.record_flight(flight), "the flight is written");
    const std::string once = slurp(file);
    const std::string expected = plan_text + "[22:00:00Z] Ground: ACA401, roger.\n"
                                             "[22:01:00Z] Ground: ACA401, taxi.\n"
                                             "[00:10:00Z] Tower: ACA401, cleared to land.\n"
                                             "======== FLIGHT TIMES =======\n"
                                             "Aircraft      A320\n"
                                             "Registration  C-FD,SN\n"
                                             "From          CYUL\n"
                                             "To            CYYZ\n"
                                             "Out           22:05Z\n"
                                             "Off           22:15Z\n"
                                             "On            23:15Z\n"
                                             "In            23:20Z\n"
                                             "Block         1:15\n"
                                             "Air           1:00\n"
                                             "Night         0:05\n"
                                             "Landings      1 day, 0 night\n"
                                             "Distance      273 nm\n"
                                             "Fuel used     2,901 kg\n"
                                             "Max altitude  34010 ft\n"
                                             "Total         1:15 in 1 flight\n"
                                             "=============================\n";
    require(once == expected, "the flight's log:\n" + once);

    // The same plan flown again the same day is another file.
    const auto second = dir / "ACA401-2026-11-22-2340Z.log";
    flown.record_plan(plan);
    flown.record(
        R"({"kind":"atc","text":"ACA401, hello again.","station":"Ground","at":"2026-11-22T23:40:00Z"})");
    require(slurp(file) == once, "the first flight's log is closed");
    require(slurp(second) == plan_text + "[23:40:00Z] Ground: ACA401, hello again.\n",
            "the second flight has its own");
    flight.in_ms = 0; // left running on the taxiway
    require(flown.record_flight(flight), "the second flight is written");
    require(slurp(second).find("Total         2:30 in 2 flights") != std::string::npos,
            "hours are totalled");

    const std::string csv = slurp(dir / "flights.csv");
    require(csv.find("\n2026-11-22,ACA401,A320,C-FD SN,CYUL,CYYZ,22:05Z,22:15Z,23:15Z,23:20Z,"
                     "1:15,1:00,0:05,1,0,273,2901,34010,ACA401-2026-11-22-2200Z.log\n") !=
                std::string::npos,
            "flights.csv:\n" + csv);
    require(flown.flights().size() == 2 && Logbook(dir.string()).flights().size() == 2,
            "read back, now and after a restart");
    const auto logged = flown.flights();
    require(logged[0].log_kept && logged[1].log_kept, "both logs are there");
    const auto log = flown.read_log(logged[0]);
    require(log && log->lines.size() == 3, "a log is read back");
    require(log->plan ==
                "CYUL \xE2\x86\x92 CYYZ \xC2\xB7 A320 \xC2\xB7 34000 ft \xC2\xB7 DUNUP Q905 LEPOS",
            "with its plan: " + log->plan);
    require(log->lines[2].time == "00:10:00Z" && log->lines[2].speaker == "Tower" &&
                log->lines[2].position == "tower" && !log->lines[2].pilot &&
                log->lines[2].text == "ACA401, cleared to land.",
            "and who said what");
    auto elsewhere = logged[0];
    elsewhere.log = "../flights/" + elsewhere.log;
    require(!flown.read_log(elsewhere), "a row reaches no other folder");
    flown.set_keep(1);
    require(!flown.flights()[0].log_kept && !flown.read_log(logged[0]) &&
                flown.flights()[1].log_kept,
            "a log that was cleared away is gone");
    require(std::filesystem::exists(dir / "flights.csv"), "flights.csv is not pruned");
  }

  // Who a line is from, the log as heard, and fuel in pounds.
  {
    const auto log =
        zoal_atc::gui::parse_flight_log("[10:00:00Z] C-GABC: Ottawa Ground, taxi: ready\r\n"
                                        "[10:00:05Z] Ottawa Clearance: roger\nsecond line\n",
                                        "C-GABC");
    require(log.lines.size() == 2 && log.lines[0].pilot &&
                log.lines[0].text == "Ottawa Ground, taxi: ready",
            "the pilot's line");
    require(log.lines[1].position == "delivery" && log.lines[1].text == "roger second line" &&
                log.plan.empty(),
            "a line run over, and no plan");

    Logbook heard((root / "heard").string());
    heard.set_callsign("AC1");
    heard.set_language("es");
    heard.set_fuel_in_lb(true);
    heard.record(R"({"kind":"atc","text":"hola","english":"hello","at":"2026-11-22T10:00:00Z"})");
    zoal_atc::telemetry::FlightRecord flight;
    flight.out_ms = 1795385100000;
    flight.fuel_used_kg = 1000;
    require(heard.record_flight(flight), "written");
    const auto back = heard.read_log(heard.flights()[0]);
    require(back && back->lines[0].text == "hola", "as the pilot heard it");
    require(slurp(root / "heard" / "AC1-2026-11-22-1000Z.log").find("2,205 lb") !=
                    std::string::npos &&
                slurp(root / "heard" / "flights.csv").find(",1000,") != std::string::npos,
            "pounds in the log, kilograms in flights.csv");
  }

  // Set up, then started over before leaving: another file, the same plan.
  {
    const auto dir = root / "again";
    Logbook again(dir.string());
    again.set_callsign("AC1");
    again.record_plan(R"({"hasPlan":true,"origin":"CYUL","destination":"CYYZ"})");
    again.record(R"({"kind":"atc","text":"one","at":"2026-11-22T10:00:00Z"})");
    again.end_flight();
    again.record(R"({"kind":"atc","text":"two","at":"2026-11-22T10:30:00Z"})");
    require(logs_in(dir) == 2, "a file each");
    require(slurp(dir / "AC1-2026-11-22-1030Z.log").find("CYUL") != std::string::npos,
            "the plan is kept for the flight that leaves");
  }

  // The old one-a-day logs go, by name, in every folder, and nothing else does.
  {
    const auto dir = root / "old";
    std::filesystem::create_directories(dir / "es");
    const auto touch = [&dir](const char *name) { std::ofstream(dir / name) << "x\n"; };
    for (const char *name : {"ACA401-2026-11-22.log", "C-GABC-2026-11-22.log",
                             "flight-2026-11-22.log", "es/ACA401-2026-11-22.log"}) {
      touch(name);
    }
    for (const char *name : {"ACA401-2026-11-22-2200Z.log", "es/ACA401-2026-11-22-2200Z.log",
                             "flights.csv", "notes.log", "ACA401-2026-11-22.log.bak"}) {
      touch(name);
    }
    Logbook old(dir.string());
    require(old.remove_daily_logs() == 4, "four old logs removed");
    require(logs_in(dir) == 2 && logs_in(dir / "es") == 1, "the new ones kept");
    require(std::filesystem::exists(dir / "flights.csv") &&
                std::filesystem::exists(dir / "ACA401-2026-11-22.log.bak"),
            "and everything else");
    require(Logbook((root / "nowhere").string()).remove_daily_logs() == 0, "no logbook yet");
  }

  // English only for a pilot who hears English.
  Logbook english_only((root / "en-only").string());
  english_only.set_callsign("DAL141");
  english_only.record(R"({"kind":"atc","text":"DAL141, roger.","at":"2026-11-22T10:00:00Z"})");
  require(std::filesystem::exists(root / "en-only" / "DAL141-2026-11-22-1000Z.log"),
          "the English log");
  require(!std::filesystem::exists(root / "en-only" / "en"), "and no language folder");

  // Only the newest files are kept.
  Logbook kept((root / "kept").string());
  kept.set_keep(3);
  for (int day = 10; day < 16; ++day) {
    kept.record("{\"kind\":\"atc\",\"text\":\"AC21, roger.\",\"at\":\"2026-11-" +
                std::to_string(day) + "T10:00:00Z\"}");
    kept.end_flight();
    std::this_thread::sleep_for(std::chrono::milliseconds(20));
  }
  require(logs_in(root / "kept") == 3, "three files kept");
  require(std::filesystem::exists(root / "kept" / "flight-2026-11-15-1000Z.log"),
          "the newest kept");
  require(!std::filesystem::exists(root / "kept" / "flight-2026-11-10-1000Z.log"),
          "the oldest removed");
  kept.set_keep(1);
  require(logs_in(root / "kept") == 1, "a smaller number takes effect at once");
  kept.set_keep(0);
  kept.record(R"({"kind":"atc","text":"AC21, roger.","at":"2026-11-20T10:00:00Z"})");
  require(logs_in(root / "kept") == 2, "zero keeps every file");

  require(zoal_atc::gui::logbook_file_name("a/c 21", "2026-11-22T09:05:59.123Z") ==
              "AC21-2026-11-22-0905Z.log",
          "a callsign is made safe for a file name");

  std::filesystem::remove_all(root);
  std::cout << "logbook tests passed\n";
  return 0;
}
