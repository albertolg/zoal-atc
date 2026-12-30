#ifndef ZOAL_ATC_UI_HUD_TRANSCRIPT_HPP
#define ZOAL_ATC_UI_HUD_TRANSCRIPT_HPP

#include "hud/canvas.hpp"

#include <cstdint>

namespace zoal_atc::ui::hud {

// The transmissions, newest last: each a speaker's name over a bubble of what
// was said, fading as it ages against `wall_ms`. Returns where they end.
float transcript(const Canvas &c, const gui::HudSession &session, float right, float y,
                 std::int64_t wall_ms, float *widest);

} // namespace zoal_atc::ui::hud

#endif
