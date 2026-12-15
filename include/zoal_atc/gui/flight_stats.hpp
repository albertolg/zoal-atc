#ifndef ZOAL_ATC_GUI_FLIGHT_STATS_HPP
#define ZOAL_ATC_GUI_FLIGHT_STATS_HPP

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace zoal_atc::gui {

// What flights.csv (gui/logbook.hpp) adds up to: the figures on the panel's Home
// and Logbook tabs. Numbers only; the view words them.

// The columns of flights.csv, in order.
extern const char *const kFlightsColumns;

// LoggedFlight is one row of flights.csv.
struct LoggedFlight {
  std::string date;  // "YYYY-MM-DD", UTC
  std::string callsign;
  std::string aircraft_type;
  std::string registration;
  std::string from;
  std::string to;
  std::string out;  // "HH:MMZ", as are the rest; empty when it never happened
  std::string off;
  std::string on;
  std::string in;
  std::uint64_t block_minutes = 0;
  std::uint64_t air_minutes = 0;
  std::uint64_t night_minutes = 0;
  int day_landings = 0;
  int night_landings = 0;
  double distance_nm = 0.0;
  double fuel_used_kg = 0.0;
  double max_altitude_ft = 0.0;
  std::string log;        // its radio log's file name; empty when it has none
  bool log_kept = false;  // whether that file is still there (gui::Logbook)
  // Days since 1970-01-01, or nullopt for a date this cannot read: a pilot may
  // have edited the file.
  std::optional<std::int64_t> day;
};

// parse_flights reads flights.csv, oldest row first. A row with no block time,
// the header among them, is not a flight.
std::vector<LoggedFlight> parse_flights(const std::string &csv);

// "H:MM", as a logbook has it.
std::string format_hours(std::uint64_t minutes);

// "2,901 kg", or the same fuel in pounds.
std::string format_fuel(double kg, bool in_lb);

// The day a moment falls on in UTC, in days since 1970-01-01.
std::int64_t day_of(std::int64_t wall_ms);

enum class LogbookRange { days_30, months_12, all };

struct FlightTotals {
  std::size_t flights = 0;
  std::uint64_t block_minutes = 0;
  std::uint64_t air_minutes = 0;
  std::uint64_t night_minutes = 0;
  int landings = 0;
  int night_landings = 0;
  double distance_nm = 0.0;
  double longest_nm = 0.0;
  double fuel_used_kg = 0.0;
};

// FlightBar is the block time of a day, a month (day 0) or a year (month 0).
struct FlightBar {
  int year = 0;
  int month = 0;
  int day = 0;
  std::uint64_t minutes = 0;
  std::size_t flights = 0;
};

// FlightShare is one aircraft type or airport of the flights in a range.
struct FlightShare {
  std::string name;
  std::uint64_t minutes = 0;
  std::size_t flights = 0;
};

struct LogbookStats {
  // Every flight there is, and the last 30 days of them.
  FlightTotals career;
  FlightTotals recent;
  std::vector<FlightBar> recent_days;
  std::optional<LoggedFlight> last;

  // The range asked for.
  LogbookRange range = LogbookRange::all;
  FlightTotals totals;
  // Oldest first, and the empty ones too, so a gap in the flying shows as one.
  // Days for 30 days, months for a year, and months or, past two years, years
  // for all of it.
  std::vector<FlightBar> bars;
  std::vector<FlightShare> aircraft;  // most time first
  std::vector<FlightShare> airports;  // most flights first, left or landed at
  std::vector<LoggedFlight> flights;  // newest first
};

// logbook_stats adds up flights as of `today`, a day since 1970-01-01.
LogbookStats logbook_stats(const std::vector<LoggedFlight> &flights, LogbookRange range,
                           std::int64_t today);

} // namespace zoal_atc::gui

#endif
