#ifndef ZOAL_ATC_UI_HUD_PLAN_NOTICE_HPP
#define ZOAL_ATC_UI_HUD_PLAN_NOTICE_HPP

#include "hud/canvas.hpp"

namespace zoal_atc::ui::hud {

// What the console just filed, for kHudPlanNoticeMs: where the plan says the
// pilot is going. The plugin reloads the plan on its own when the aircraft
// loads, so this is often the only sign one arrived. Clicked, it goes.
// Returns where the notice ends, which is `y` when there is none.
float plan_notice(const Canvas &c, gui::HudSession &session, float right, float y, float *widest);

} // namespace zoal_atc::ui::hud

#endif
