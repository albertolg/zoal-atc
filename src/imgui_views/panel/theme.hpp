#ifndef ZOAL_ATC_UI_PANEL_THEME_HPP
#define ZOAL_ATC_UI_PANEL_THEME_HPP

#include "zoal_atc/gui/hud_model.hpp"
#include "zoal_atc/gui/hud_session.hpp"
#include "imgui.h"

// The panel's palette, one per theme, and the colour a HudTone wears on a
// seat. The HUD has its own (hud_palette.hpp): it is drawn over the sky rather
// than as a window, so it wants different glass.

namespace zoal_atc::ui::panel {

// --- the palette: tokens.css, per theme ------------------------------------------

struct Palette {
  ImU32 glass, surface, raised, surface_comm, glass_card, glass_well;
  ImU32 border, border_strong;
  ImU32 text, text_dim, text_feed;
  ImU32 accent, on_accent, accent_container, on_accent_container;
  ImU32 tonal, on_tonal, outline;
  ImU32 active, warn, on_warn, warn_surface, danger;
  ImU32 pilot_bubble, pilot_border;
  ImU32 delivery, seat, tower;
  ImU32 shadow;
  // The swatch a theme card shows for itself, whatever theme is worn.
  unsigned swatch_bg, swatch_text, swatch_accent, swatch_active;
};


// The theme's palette. Three of them exist, so each is built once.
const Palette &palette(gui::HudTheme theme);

// A tone's colour on a seat: who is speaking, by colour as well as by name.
ImU32 seat_colour(const Palette &p, gui::HudTone tone);

} // namespace zoal_atc::ui::panel

#endif
