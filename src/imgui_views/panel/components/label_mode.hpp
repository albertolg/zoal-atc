#ifndef ZOAL_ATC_UI_PANEL_COMPONENTS_LABEL_MODE_HPP
#define ZOAL_ATC_UI_PANEL_COMPONENTS_LABEL_MODE_HPP

#include "panel/canvas.hpp"

// When the tags over the aircraft are drawn. The Traffic tab and Settings ›
// Appearance both offer it, and they must offer the same choice.

namespace zoal_atc::ui::panel {

// A segmented chooser over the three modes. Returns the width taken, so a
// row can place beside it.
float label_mode_picker(const Canvas &canvas, PanelSession &session, float left,
                        float y, bool ready);

} // namespace zoal_atc::ui::panel

#endif
