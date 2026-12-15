#ifndef ZOAL_ATC_XPLANE_PLUGIN_FLIGHT_LOG_HPP
#define ZOAL_ATC_XPLANE_PLUGIN_FLIGHT_LOG_HPP

#include "zoal_atc/gui/flight_stats.hpp"

#include <string>

// Feeds the simulator to the flight timer (telemetry/flight_timer.hpp) and its
// finished flights to the logbook. Main
// thread only, but for queue_flight_plan.
namespace zoal_atc::xplane::plugin {

void tick_flight_log();

// Takes a flight_plan payload from the receiver thread, for the next tick. One
// the console says is a new flight's ends the flight before it.
void queue_flight_plan(std::string payload_json);

// Ends the flight being timed where it is, logs it if it flew, and closes its log.
void end_flight_log();

// The logbook's figures for the panel, worked out again only when a flight is
// written, the range changes or the day turns. Null without a logbook.
const gui::LogbookStats *logbook_figures(gui::LogbookRange range);

} // namespace zoal_atc::xplane::plugin

#endif
