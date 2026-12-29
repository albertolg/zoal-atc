#include "panel/canvas.hpp"
#include "panel/components/logbook_words.hpp"

#include <cstdlib>

// How the logbook says a date, a route or a count. Home's tiles and the
// whole Logbook tab read from these, so they say it one way.
namespace zoal_atc::ui::panel {
using gui::HudEntry;
using gui::HudTheme;
using gui::HudTone;
using gui::PanelSession;
using zoal_atc::gui::tr;

std::string count_flights(std::size_t n) {
  return n == 0   ? tr("No flights yet")
         : n == 1 ? tr("1 flight")
                  : gui::format_thousands(static_cast<double>(n)) + tr(" flights");
}

std::string month_name(int month) {
  static const char *const kMonths[] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun",
                                        "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
  return month >= 1 && month <= 12 ? tr(kMonths[month - 1]) : "";
}

// "22 Nov 2026", or the file's own words for a date that is not one.
std::string date_name(const std::string &iso) {
  if (iso.size() != 10 || iso[4] != '-' || iso[7] != '-') {
    return iso;
  }
  return std::to_string(std::atoi(iso.c_str() + 8)) + " " +
         month_name(std::atoi(iso.c_str() + 5)) + " " + iso.substr(0, 4);
}

std::string route_name(const gui::LoggedFlight &flight) {
  return (flight.from.empty() ? gui::kUnknown : flight.from) + " \xE2\x86\x92 " +
         (flight.to.empty() ? gui::kUnknown : flight.to);
}

} // namespace zoal_atc::ui::panel
