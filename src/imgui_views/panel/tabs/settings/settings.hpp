#ifndef ZOAL_ATC_UI_PANEL_TABS_SETTINGS_HPP
#define ZOAL_ATC_UI_PANEL_TABS_SETTINGS_HPP

#include "panel/canvas.hpp"

// The Settings tab: appearance, the calls made by button, speech
// recognition, the logbook, the connection, the callsign and the flight
// plan.

namespace zoal_atc::ui::panel {

void settings(const Canvas &canvas, PanelSession &session, PanelViewState &state,
              ImVec2 min, ImVec2 max);

} // namespace zoal_atc::ui::panel

#endif
