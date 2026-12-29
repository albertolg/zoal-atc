#ifndef ZOAL_ATC_UI_PANEL_TABS_TRAFFIC_LIST_HPP
#define ZOAL_ATC_UI_PANEL_TABS_TRAFFIC_LIST_HPP

#include "panel/ui.hpp"
#include "zoal_atc/gui/traffic_panel.hpp"

// The Traffic tab's list: its column headings, every aircraft under them,
// and what to say when there are none.

namespace zoal_atc::ui::panel {

// `traffic` is the tab's picture, already known to be there; `min` is where the
// list starts, under the summary and the filter.
void traffic_list(const Ui &ui, const gui::TrafficPanel *traffic, ImVec2 min,
                  ImVec2 max);

} // namespace zoal_atc::ui::panel

#endif
