#include "zoal_atc/gui/flight_stats.hpp"

#include <cstdlib>
#include <iostream>
#include <numeric>
#include <string>

namespace {

using namespace zoal_atc::gui;

void require(bool condition, const std::string &message) {
  if (!condition) {
    std::cerr << "FAIL: " << message << "\n";
    std::exit(1);
  }
}

constexpr std::int64_t kToday = 20779;  // 2026-11-22

std::string flights() {
  return std::string(kFlightsColumns) +
         "2025-11-30,ACA1,A320,C-FDSN,CYUL,CYYZ,22:05Z,22:15Z,23:15Z,23:20Z,1:15,1:00,0:05,1,0,273,2901,34010,ACA1.log\n"
         "2025-12-01,ACA2,A320,C-FDSN,CYYZ,CYUL,22:05Z,22:15Z,23:15Z,23:20Z,1:10,1:00,1:10,0,1,280,2800,35000\r\n"
         "2026-10-23,ACA3,A320,C-FDSN,CYUL,CYOW,22:05Z,22:15Z,23:15Z,23:20Z,0:50,0:30,0:00,1,0,80,1000,12000\n"
         "not a flight\n"
         "2026-10-24,CGABC,C172,C-GABC,CYOW,CYOW,14:00Z,14:10Z,15:00Z,15:05Z,1:05,0:50,0:00,6,0,40,30,2000\n"
         "2026-11-22,CGABC,C172,C-GABC,CYOW,,14:00Z,14:10Z,,,2:00,1:50,0:00,0,0,160,60,4500\n"
         "sometime,CGABC,C172,C-GABC,CYOW,CYOW,,,,,1:00,1:00,0:00,1,0,10,10,900\n";
}

std::uint64_t sum(const std::vector<FlightBar> &bars) {
  return std::accumulate(bars.begin(), bars.end(), std::uint64_t{0},
                         [](std::uint64_t n, const FlightBar &b) { return n + b.minutes; });
}

} // namespace

int main() {
  require(day_of(1795385100000) == kToday, "the day of a moment");
  require(format_hours(0) == "0:00" && format_hours(65) == "1:05" && format_hours(6000) == "100:00",
          "hours as a logbook has them");

  const auto rows = parse_flights(flights());
  require(rows.size() == 6, "six flights, and neither the header nor a stray line");
  require(rows[0].day == kToday - 357 && rows[4].day == kToday && !rows[5].day, "their days");
  require(rows[1].max_altitude_ft == 35000 && rows[1].night_landings == 1, "a CRLF row");
  require(rows[0].log == "ACA1.log" && rows[1].log.empty(), "a row from before logs were named");
  require(format_fuel(1000, false) == "1,000 kg" && format_fuel(1000, true) == "2,205 lb", "fuel");

  const LogbookStats recent = logbook_stats(rows, LogbookRange::days_30, kToday);
  require(recent.totals.flights == 2, "30 days begin on 24 October");
  require(recent.totals.block_minutes == 185 && recent.recent.block_minutes == 185, "their time");
  require(recent.bars.size() == 30 && sum(recent.bars) == 185, "a bar each day");
  require(recent.bars.front().month == 10 && recent.bars.front().day == 24 &&
              recent.bars.front().minutes == 65 && recent.bars.back().day == 22,
          "from the oldest to today");

  const LogbookStats year = logbook_stats(rows, LogbookRange::months_12, kToday);
  require(year.totals.flights == 4, "a year is twelve whole months");
  require(year.bars.size() == 12 && year.bars.front().year == 2025 &&
              year.bars.front().month == 12 && sum(year.bars) == year.totals.block_minutes,
          "a bar each month, adding up to the total");

  const LogbookStats all = logbook_stats(rows, LogbookRange::all, kToday);
  require(all.totals.flights == 6 && all.career.block_minutes == 440, "a flight with no date counts");
  require(all.totals.landings == 10 && all.totals.night_landings == 1, "landings");
  require(all.totals.longest_nm == 280, "the longest");
  require(all.bars.size() == 13, "thirteen months");
  require(all.aircraft.size() == 2 && all.aircraft[0].name == "C172" &&
              all.aircraft[0].minutes == 245,
          "aircraft by time");
  require(all.airports.size() == 3 && all.airports[0].name == "CYOW" && all.airports[0].flights == 4,
          "a circuit is one flight at its airport");
  require(all.last && all.last->date == "sometime" && all.flights.front().date == "sometime",
          "newest first");

  // Past two years, a bar is a year.
  const LogbookStats years = logbook_stats(rows, LogbookRange::all, kToday + 800);
  require(years.bars.size() == 5 && years.bars[0].year == 2025 && years.bars[0].month == 0 &&
              years.bars[0].minutes == 145 && years.bars[4].year == 2029,
          "bars by year");

  const LogbookStats none = logbook_stats({}, LogbookRange::all, kToday);
  require(none.bars.size() == 12 && !none.last && none.totals.flights == 0, "no flights yet");
  std::cout << "flight stats tests passed\n";
  return 0;
}
