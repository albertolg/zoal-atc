#ifndef ZOAL_ATC_UI_PANEL_TABS_HOME_COMM_LOG_HPP
#define ZOAL_ATC_UI_PANEL_TABS_HOME_COMM_LOG_HPP

#include "panel/canvas.hpp"

// The radio log: every transmission as a bubble, following the newest
// unless the pilot has scrolled up to read something.

namespace zoal_atc::ui::panel {

void comm_log(const Canvas &canvas, PanelSession &session, PanelViewState &state,
              ImVec2 min, ImVec2 size);

} // namespace zoal_atc::ui::panel

#endif
