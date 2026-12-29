#ifndef ZOAL_ATC_UI_PANEL_TABS_SETTINGS_SPEECH_HPP
#define ZOAL_ATC_UI_PANEL_TABS_SETTINGS_SPEECH_HPP

#include "panel/tabs/settings/flow.hpp"

#include <cstdint>

// Whisper's size and device (x-z7a/zoal-atc#66): a row of buttons each, like
// the HUD's mode.

namespace zoal_atc::ui::panel {

void speech_settings(Flow &flow, PanelSession &session, const Canvas &inner,
                             std::uint64_t steady);

} // namespace zoal_atc::ui::panel

#endif
