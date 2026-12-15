#include "zoal_atc/gui/flight_stats.hpp"

#include "zoal_atc/gui/panel_session.hpp"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <sstream>

namespace zoal_atc::gui {

const char *const kFlightsColumns =
    "date,callsign,type,registration,from,to,out,off,on,in,block,air,night,"
    "day_landings,night_landings,distance_nm,fuel_used_kg,max_altitude_ft,log\n";

namespace {

constexpr std::size_t kColumns = 19;
constexpr std::int64_t kRecentDays = 30;
// All of it is drawn by the month up to here, and by the year past it.
constexpr int kMaxMonthBars = 24;
constexpr int kMinMonthBars = 12;

struct Date {
  int year = 1970;
  int month = 1;
  int day = 1;
};

// Howard Hinnant's civil calendar conversions: C++17 has none of its own.
std::int64_t days_from_civil(Date d) {
  const std::int64_t y = d.year - (d.month <= 2 ? 1 : 0);
  const std::int64_t era = (y >= 0 ? y : y - 399) / 400;
  const std::int64_t yoe = y - era * 400;
  const std::int64_t doy = (153 * (d.month + (d.month > 2 ? -3 : 9)) + 2) / 5 + d.day - 1;
  return era * 146097 + yoe * 365 + yoe / 4 - yoe / 100 + doy - 719468;
}

Date civil_from_days(std::int64_t z) {
  z += 719468;
  const std::int64_t era = (z >= 0 ? z : z - 146096) / 146097;
  const std::int64_t doe = z - era * 146097;
  const std::int64_t yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
  const std::int64_t doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
  const std::int64_t mp = (5 * doy + 2) / 153;
  Date d;
  d.day = static_cast<int>(doy - (153 * mp + 2) / 5 + 1);
  d.month = static_cast<int>(mp < 10 ? mp + 3 : mp - 9);
  d.year = static_cast<int>(yoe + era * 400 + (d.month <= 2 ? 1 : 0));
  return d;
}

std::optional<std::int64_t> parse_day(const std::string &date) {
  Date d;
  if (std::sscanf(date.c_str(), "%4d-%2d-%2d", &d.year, &d.month, &d.day) != 3 ||
      d.month < 1 || d.month > 12 || d.day < 1 || d.day > 31) {
    return std::nullopt;
  }
  return days_from_civil(d);
}

std::optional<std::uint64_t> parse_hours(const std::string &text) {
  unsigned h = 0;
  unsigned m = 0;
  if (std::sscanf(text.c_str(), "%u:%u", &h, &m) != 2) {
    return std::nullopt;
  }
  return static_cast<std::uint64_t>(h) * 60 + m;
}

int month_index(std::int64_t day) {
  const Date d = civil_from_days(day);
  return d.year * 12 + d.month - 1;
}

void add(FlightTotals &totals, const LoggedFlight &f) {
  ++totals.flights;
  totals.block_minutes += f.block_minutes;
  totals.air_minutes += f.air_minutes;
  totals.night_minutes += f.night_minutes;
  totals.landings += f.day_landings + f.night_landings;
  totals.night_landings += f.night_landings;
  totals.distance_nm += f.distance_nm;
  totals.longest_nm = std::max(totals.longest_nm, f.distance_nm);
  totals.fuel_used_kg += f.fuel_used_kg;
}

void add(FlightBar &bar, const LoggedFlight &f) {
  ++bar.flights;
  bar.minutes += f.block_minutes;
}

std::vector<FlightBar> day_bars(const std::vector<LoggedFlight> &flights, std::int64_t today) {
  std::vector<FlightBar> bars;
  const std::int64_t first = today - kRecentDays + 1;
  for (std::int64_t day = first; day <= today; ++day) {
    const Date d = civil_from_days(day);
    bars.push_back({d.year, d.month, d.day, 0, 0});
  }
  for (const LoggedFlight &f : flights) {
    if (f.day && *f.day >= first && *f.day <= today) {
      add(bars[static_cast<std::size_t>(*f.day - first)], f);
    }
  }
  return bars;
}

std::vector<FlightBar> month_bars(const std::vector<LoggedFlight> &flights, std::int64_t today,
                                  int months) {
  std::vector<FlightBar> bars;
  const int last = month_index(today);
  const int first = last - months + 1;
  for (int m = first; m <= last; ++m) {
    bars.push_back({m / 12, m % 12 + 1, 0, 0, 0});
  }
  for (const LoggedFlight &f : flights) {
    const int m = f.day ? month_index(*f.day) : first - 1;
    if (m >= first && m <= last) {
      add(bars[static_cast<std::size_t>(m - first)], f);
    }
  }
  return bars;
}

std::vector<FlightBar> all_bars(const std::vector<LoggedFlight> &flights, std::int64_t today) {
  const int last = month_index(today);
  int first = last;
  for (const LoggedFlight &f : flights) {
    if (f.day) {
      first = std::min(first, month_index(*f.day));
    }
  }
  if (last - first < kMaxMonthBars) {
    return month_bars(flights, today, std::max(kMinMonthBars, last - first + 1));
  }
  std::vector<FlightBar> bars;
  for (int year = first / 12; year <= last / 12; ++year) {
    bars.push_back({year, 0, 0, 0, 0});
  }
  for (const LoggedFlight &f : flights) {
    const int year = f.day ? month_index(*f.day) / 12 : last / 12 + 1;
    if (year <= last / 12) {
      add(bars[static_cast<std::size_t>(year - first / 12)], f);
    }
  }
  return bars;
}

std::vector<FlightShare> shares(const std::map<std::string, FlightShare> &by_name,
                                bool by_time) {
  std::vector<FlightShare> out;
  for (const auto &[name, share] : by_name) {
    out.push_back(share);
  }
  std::stable_sort(out.begin(), out.end(), [by_time](const auto &a, const auto &b) {
    return by_time ? a.minutes > b.minutes : a.flights > b.flights;
  });
  return out;
}

void add(std::map<std::string, FlightShare> &by_name, const std::string &name,
         const LoggedFlight &f) {
  if (name.empty()) {
    return;
  }
  FlightShare &share = by_name[name];
  share.name = name;
  share.minutes += f.block_minutes;
  ++share.flights;
}

// The oldest day a range takes in; nullopt for all of it.
std::optional<std::int64_t> range_start(LogbookRange range, std::int64_t today) {
  switch (range) {
  case LogbookRange::days_30:
    return today - kRecentDays + 1;
  case LogbookRange::months_12: {
    // Whole months, so the figures are the sum of the bars.
    const int first = month_index(today) - 11;
    return days_from_civil({first / 12, first % 12 + 1, 1});
  }
  case LogbookRange::all:
    break;
  }
  return std::nullopt;
}

} // namespace

std::string format_hours(std::uint64_t minutes) {
  const std::string rest = std::to_string(minutes % 60);
  return std::to_string(minutes / 60) + (rest.size() < 2 ? ":0" : ":") + rest;
}

std::string format_fuel(double kg, bool in_lb) {
  constexpr double kLbPerKg = 2.2046226218;
  return in_lb ? format_thousands(kg * kLbPerKg) + " lb" : format_thousands(kg) + " kg";
}

std::int64_t day_of(std::int64_t wall_ms) {
  constexpr std::int64_t kDayMs = 86'400'000;
  return (wall_ms >= 0 ? wall_ms : wall_ms - kDayMs + 1) / kDayMs;
}

std::vector<LoggedFlight> parse_flights(const std::string &csv) {
  std::vector<LoggedFlight> flights;
  std::istringstream in(csv);
  std::string line;
  while (std::getline(in, line)) {
    if (!line.empty() && line.back() == '\r') {
      line.pop_back();
    }
    std::vector<std::string> cells;
    std::size_t start = 0;
    for (auto comma = line.find(','); comma != std::string::npos;
         comma = line.find(',', start)) {
      cells.push_back(line.substr(start, comma - start));
      start = comma + 1;
    }
    cells.push_back(line.substr(start));
    cells.resize(std::max(cells.size(), kColumns));
    const auto block = parse_hours(cells[10]);
    if (!block) {
      continue;
    }
    LoggedFlight f;
    f.date = cells[0];
    f.callsign = cells[1];
    f.aircraft_type = cells[2];
    f.registration = cells[3];
    f.from = cells[4];
    f.to = cells[5];
    f.out = cells[6];
    f.off = cells[7];
    f.on = cells[8];
    f.in = cells[9];
    f.block_minutes = *block;
    f.air_minutes = parse_hours(cells[11]).value_or(0);
    f.night_minutes = parse_hours(cells[12]).value_or(0);
    f.day_landings = std::atoi(cells[13].c_str());
    f.night_landings = std::atoi(cells[14].c_str());
    f.distance_nm = std::strtod(cells[15].c_str(), nullptr);
    f.fuel_used_kg = std::strtod(cells[16].c_str(), nullptr);
    f.max_altitude_ft = std::strtod(cells[17].c_str(), nullptr);
    f.log = cells[18];
    f.day = parse_day(f.date);
    flights.push_back(std::move(f));
  }
  return flights;
}

LogbookStats logbook_stats(const std::vector<LoggedFlight> &flights, LogbookRange range,
                           std::int64_t today) {
  LogbookStats stats;
  stats.range = range;
  const auto start = range_start(range, today);
  std::map<std::string, FlightShare> aircraft;
  std::map<std::string, FlightShare> airports;
  for (const LoggedFlight &f : flights) {
    add(stats.career, f);
    if (f.day && *f.day > today - kRecentDays && *f.day <= today) {
      add(stats.recent, f);
    }
    if (start && (!f.day || *f.day < *start || *f.day > today)) {
      continue;
    }
    add(stats.totals, f);
    add(aircraft, f.aircraft_type, f);
    add(airports, f.from, f);
    if (f.to != f.from) {
      add(airports, f.to, f);
    }
    stats.flights.push_back(f);
  }
  // The file is in the order flown, so its end is the newest.
  std::reverse(stats.flights.begin(), stats.flights.end());
  if (!flights.empty()) {
    stats.last = flights.back();
  }
  stats.aircraft = shares(aircraft, true);
  stats.airports = shares(airports, false);
  stats.recent_days = day_bars(flights, today);
  switch (range) {
  case LogbookRange::days_30:
    stats.bars = stats.recent_days;
    break;
  case LogbookRange::months_12:
    stats.bars = month_bars(flights, today, 12);
    break;
  case LogbookRange::all:
    stats.bars = all_bars(flights, today);
    break;
  }
  return stats;
}

} // namespace zoal_atc::gui
