#ifndef ZOAL_ATC_UI_HUD_CALL_STRIP_HPP
#define ZOAL_ATC_UI_HUD_CALL_STRIP_HPP

#include "hud/canvas.hpp"

namespace zoal_atc::ui::hud {

// What the position on the tuned channel would take, as buttons, in the order
// it expects to hear them (atc docs/architecture/pilot-menu.md): the readback
// first and filled, then the calls. The pilot chooses how they are laid out --
// stacked down a column at the right of the screen, or running across it in
// rows -- and both ways the channel the pilot was sent to comes first and does
// not scroll.
//
// Draws whichever arrangement the pilot chose under `y`, hung from `right`,
// and returns where it ends.
float call_strip(const Canvas &c, gui::HudSession &session, float right, float y, float *widest);

} // namespace zoal_atc::ui::hud

#endif
