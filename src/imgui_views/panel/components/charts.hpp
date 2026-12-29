#ifndef ZOAL_ATC_UI_PANEL_COMPONENTS_CHARTS_HPP
#define ZOAL_ATC_UI_PANEL_COMPONENTS_CHARTS_HPP

#include "panel/canvas.hpp"
#include "zoal_atc/gui/flight_stats.hpp"

#include <cstdint>

// The pieces the Logbook's charts are built from and Home's sparkline is: a
// column, the busiest bar of a set, a gridline step, a chart's title, a bar's
// name and a mark's tooltip.

namespace zoal_atc::ui::panel {

// A column from the baseline, its top corners eased.
void column(ImDrawList *draw, float x, float width, float base, float height,
            ImU32 colour);

// The busiest bar's minutes, which is what a set of bars is scaled by.
std::uint64_t most_minutes(const std::vector<gui::FlightBar> &bars);

// A round number of minutes between gridlines, for three of them at most.
std::uint64_t grid_step(std::uint64_t most);

// A bar's name as a pilot reads it, in full or shortened to fit an axis.
std::string bar_name(const gui::FlightBar &bar);
std::string bar_tick(const gui::FlightBar &bar);

void chart_title(const Canvas &canvas, ImVec2 min, const std::string &title);

// What a mark stands for, above it.
void tooltip(const Canvas &canvas, ImVec2 at, float left, float right,
             const std::string &value, const std::string &detail);

// Block time through the range, a column each day, month or year.
void hours_chart(const Canvas &canvas, const gui::LogbookStats &stats, ImVec2 min,
                 ImVec2 max);

// The most of something, a bar each: aircraft by time, airports by flights.
void share_chart(const Canvas &canvas, ImVec2 min, ImVec2 max,
                 const std::string &title,
                 const std::vector<gui::FlightShare> &shares, bool by_time);

} // namespace zoal_atc::ui::panel

#endif
