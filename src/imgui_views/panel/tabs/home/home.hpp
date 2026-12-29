#ifndef ZOAL_ATC_UI_PANEL_TABS_HOME_HPP
#define ZOAL_ATC_UI_PANEL_TABS_HOME_HPP

#include "panel/canvas.hpp"

// The Home tab: the flight and its plan, what the logbook adds up to, and
// the radio with the composer docked under it.

namespace zoal_atc::ui::panel {

void home(const Canvas &canvas, PanelSession &session, PanelViewState &state,
          ImVec2 min, ImVec2 max);

} // namespace zoal_atc::ui::panel

#endif
