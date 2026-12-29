#ifndef ZOAL_ATC_UI_PANEL_TABS_SETTINGS_LOGBOOK_SECTION_HPP
#define ZOAL_ATC_UI_PANEL_TABS_SETTINGS_LOGBOOK_SECTION_HPP

#include "panel/tabs/settings/flow.hpp"

#include <cstdint>

// How many radio logs are kept, and whether fuel is shown in kg or lb.

namespace zoal_atc::ui::panel {

void logbook_settings(Flow &flow, PanelSession &session, const Canvas &inner,
                              std::uint64_t steady);

} // namespace zoal_atc::ui::panel

#endif
