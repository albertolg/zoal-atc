#ifndef ZOAL_ATC_UI_HUD_CANVAS_HPP
#define ZOAL_ATC_UI_HUD_CANVAS_HPP

#include "hud/view.hpp"
#include "hud_palette.hpp"
#include "kit.hpp"

#include <string>

#include "imgui.h"

// One frame's drawing context, the sizes more than one part of the HUD is
// built from, and the text and hit-area helpers every part goes through.
//
// Sizes are in boxels: the React HUD's CSS pixels (hud.css), so the HUD looks
// the same as the one it replaced.

namespace zoal_atc::ui::hud {

using hud_style::edge;
using hud_style::glass;
using hud_style::Palette;

constexpr float kPad = 2.0f; // inside the window's edge
constexpr float kGap = 6.0f; // between the row and the lines
constexpr float kBarHeight = 32.0f;
constexpr float kBarRadius = 16.0f;
constexpr float kHandle = 24.0f;
constexpr float kIcon = 15.0f;
constexpr float kErrorMaxWidth = 380.0f;
// Type sizes are the React HUD's CSS sizes, in CSS px; Canvas::css converts
// them (see ui::Typeface::em_to_line).
constexpr float kActionPx = 12.0f;

// One frame's drawing context.
struct Canvas {
  const Typeface &face;
  const Palette &p;
  ImDrawList *draw;
  // What the HUD remembers between frames, and what this frame's presses are
  // recorded in.
  HudViewState &state;

  // A CSS px size as an ImGui font size, for the face the HUD is set in.
  float css(float px) const { return face.css(px); }
};

// As wide as anything hung under the bar may be.
float widest_row();

// The HUD sits over the sky with no glass behind some of its text, so text
// carries a shadow in the opposite tone.
void text(const Canvas &c, ImFont *font, float size, ImVec2 pos, ImU32 colour,
          const std::string &value, float opacity = 1.0f);

float tracked_width(const Canvas &c, ImFont *font, float size, const std::string &value,
                    float tracking);

void tracked_text(const Canvas &c, ImFont *font, float size, ImVec2 pos, ImU32 colour,
                  const std::string &value, float tracking, float opacity = 1.0f);

// A hit area at `min`, `size` big. Returns whether it was clicked, and says
// whether the mouse is over it.
bool hit(const char *id, ImVec2 min, ImVec2 size, bool *hovered);

// The tinted glass every part of the HUD stands on, with its edge.
void glass_panel(const Canvas &c, ImVec2 min, ImVec2 max, float radius);
void glass_panel(const Canvas &c, ImVec2 min, ImVec2 max, float radius, ImU32 border);

} // namespace zoal_atc::ui::hud

#endif
