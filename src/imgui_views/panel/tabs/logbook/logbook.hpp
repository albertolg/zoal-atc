#ifndef ZOAL_ATC_UI_PANEL_TABS_LOGBOOK_HPP
#define ZOAL_ATC_UI_PANEL_TABS_LOGBOOK_HPP

#include "panel/canvas.hpp"

// The Logbook tab: what flights.csv adds up to over a range, and one
// flight's own figures and radio log when one is open.

namespace zoal_atc::ui::panel {

void logbook_tab(const Canvas &canvas, PanelSession &session, PanelViewState &state, ImVec2 min,
                 ImVec2 max);

// Two centred lines where there is nothing to list, as this tab says it for an
// empty range and for a log no longer kept.
void nothing_here(const Canvas &canvas, ImVec2 min, ImVec2 max, const std::string &title,
                  const std::string &hint);

} // namespace zoal_atc::ui::panel

#endif
