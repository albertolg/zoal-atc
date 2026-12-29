#ifndef ZOAL_ATC_UI_PANEL_COMPONENTS_LOGBOOK_WORDS_HPP
#define ZOAL_ATC_UI_PANEL_COMPONENTS_LOGBOOK_WORDS_HPP

#include "zoal_atc/gui/flight_stats.hpp"

#include <cstddef>

// How the logbook says a date, a route or a count. Home's tiles and the whole
// Logbook tab read from these, so they say it one way.

namespace zoal_atc::ui::panel {

// "No flights yet", "1 flight", "1,204 flights".
std::string count_flights(std::size_t n);

// "Nov", for a month number; "" for one that is not.
std::string month_name(int month);

// "22 Nov 2026", or the file's own words for a date that is not one.
std::string date_name(const std::string &iso);

// "CYYZ → KJFK", either end an em dash when the plan did not say.
std::string route_name(const gui::LoggedFlight &flight);

} // namespace zoal_atc::ui::panel

#endif
