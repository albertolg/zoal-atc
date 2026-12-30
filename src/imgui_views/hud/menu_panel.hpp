#ifndef ZOAL_ATC_UI_HUD_MENU_PANEL_HPP
#define ZOAL_ATC_UI_HUD_MENU_PANEL_HPP

#include "hud/canvas.hpp"

namespace zoal_atc::ui::hud {

struct MenuPanel {
  // Where the panel ends, which is where it started when it is not open.
  float bottom = 0.0f;
  float width = 0.0f;
};

// The menu's panel: the console's error when there is one, otherwise its
// buttons. `panel_right` is where its right edge sits and `min_y` its top;
// `stacked` runs the buttons down a column, which is what the vertical HUD
// does, or across a row at the bar's own height, which is what the horizontal
// one does so that opening the menu never changes the height.
MenuPanel draw_menu_panel(const Canvas &c, gui::HudSession &session, float panel_right, float min_y,
                          bool stacked);

} // namespace zoal_atc::ui::hud

#endif
