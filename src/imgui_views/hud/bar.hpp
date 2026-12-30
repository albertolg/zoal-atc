#ifndef ZOAL_ATC_UI_HUD_BAR_HPP
#define ZOAL_ATC_UI_HUD_BAR_HPP

#include "hud/canvas.hpp"

namespace zoal_atc::ui::hud {

// The bar carries the flight number, the radio's annunciators, the console's
// warning and the handle that opens the menu. It comes in the two arrangements
// the pilot can choose: a column as narrow as the flight number with the menu
// under it, or a row across the screen with the menu beside it.

struct Bar {
  // Where the rows hung under the bar start.
  float bottom = 0.0f;
  // How wide the bar's own row is, bar and open menu together. The typing line
  // is as wide as it.
  float row_width = 0.0f;
};

// Draws whichever arrangement the pilot chose, and the menu when it is open.
Bar draw_bar(const Canvas &c, gui::HudSession &session, float right, float top, float *widest);

} // namespace zoal_atc::ui::hud

#endif
