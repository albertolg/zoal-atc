#ifndef ZOAL_ATC_UI_PANEL_TABS_TRAFFIC_TRACKING_CARD_HPP
#define ZOAL_ATC_UI_PANEL_TABS_TRAFFIC_TRACKING_CARD_HPP

#include "panel/canvas.hpp"
#include "zoal_atc/gui/traffic_panel.hpp"

// The tracked aircraft, live: its readouts, the camera's controls, and the
// way back to the list.

namespace zoal_atc::ui::panel {

// The tracked aircraft, live, with the camera's controls. Returns its height.
float tracking_card(const Canvas &canvas, const gui::TrafficPanel &traffic,
                    const gui::TrafficPanelRow &row, ImVec2 min, float width);

} // namespace zoal_atc::ui::panel

#endif
