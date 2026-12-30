#ifndef ZOAL_ATC_UI_HUD_TYPING_LINE_HPP
#define ZOAL_ATC_UI_HUD_TYPING_LINE_HPP

#include "hud/canvas.hpp"

namespace zoal_atc::ui::hud {

// A pilot who would rather type than speak or press: Enter sends what they
// wrote as a typed call, the way the panel's box does, without opening the
// panel. As wide as the call strip under it, or the bar where there is none.
// `clear` is whether the channel is free to send on; over a voice the line is
// kept. Returns where the line ends.
float typing_line(const Canvas &c, float right, float y, float bar_width, float *widest,
                  bool clear);

} // namespace zoal_atc::ui::hud

#endif
