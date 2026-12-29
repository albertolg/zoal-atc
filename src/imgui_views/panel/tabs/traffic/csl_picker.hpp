#ifndef ZOAL_ATC_UI_PANEL_TABS_TRAFFIC_CSL_PICKER_HPP
#define ZOAL_ATC_UI_PANEL_TABS_TRAFFIC_CSL_PICKER_HPP

#include "panel/canvas.hpp"
#include "zoal_atc/gui/traffic_panel.hpp"

// Where the CSL models come from, and the pilot's way to choose one when none
// was found (or to change it): a folder found on this computer, the system's
// folder dialog, or a typed path.

namespace zoal_atc::ui::panel {

void csl_picker(const Canvas &canvas, PanelViewState &state,
                const gui::TrafficPanel &traffic, ImVec2 min, ImVec2 max);

} // namespace zoal_atc::ui::panel

#endif
