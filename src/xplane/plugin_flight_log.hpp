#ifndef ZOAL_ATC_XPLANE_PLUGIN_FLIGHT_LOG_HPP
#define ZOAL_ATC_XPLANE_PLUGIN_FLIGHT_LOG_HPP

// Feeds the simulator to the flight timer (telemetry/flight_timer.hpp) and its
// finished flights to the logbook. Main thread only.
namespace zoal_atc::xplane::plugin {

void tick_flight_log();

// Ends the flight being timed where it is, and logs it if it flew.
void end_flight_log();

} // namespace zoal_atc::xplane::plugin

#endif
