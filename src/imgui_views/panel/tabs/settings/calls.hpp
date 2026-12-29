#ifndef ZOAL_ATC_UI_PANEL_TABS_SETTINGS_CALLS_HPP
#define ZOAL_ATC_UI_PANEL_TABS_SETTINGS_CALLS_HPP

#include "panel/tabs/settings/flow.hpp"

#include <cstdint>

// The calls made by button: the language a pilot is answered in, the voice
// their own calls are spoken in, and what the HUD shows of them.

namespace zoal_atc::ui::panel {

void calls_settings(Flow &flow, PanelSession &session, const Canvas &inner,
                            std::uint64_t steady);

} // namespace zoal_atc::ui::panel

#endif
