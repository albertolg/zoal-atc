#ifndef ZOAL_ATC_UI_PANEL_TABS_LOGBOOK_FLIGHT_TABLE_HPP
#define ZOAL_ATC_UI_PANEL_TABS_LOGBOOK_FLIGHT_TABLE_HPP

#include "panel/canvas.hpp"
#include "zoal_atc/gui/flight_stats.hpp"

// Every flight of the range, newest first; one whose radio log is kept opens
// it.

namespace zoal_atc::ui::panel {

// Every flight of the range, newest first; one whose radio log is kept opens it.
// Returns its height.
float flight_table(const Canvas &canvas, PanelViewState &state,
                   const gui::LogbookStats &stats, ImVec2 min, float width,
                   float at_least);

// One flight: its figures, its plan, and all that was said to and by it.
void flight_log(const Canvas &canvas, PanelViewState &state, bool in_lb, ImVec2 min,
                ImVec2 max);

} // namespace zoal_atc::ui::panel

#endif
