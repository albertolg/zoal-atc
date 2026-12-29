#ifndef ZOAL_ATC_UI_PANEL_COMPONENTS_BUBBLE_HPP
#define ZOAL_ATC_UI_PANEL_COMPONENTS_BUBBLE_HPP

#include "panel/canvas.hpp"
#include "zoal_atc/gui/hud_model.hpp"

// One transmission as a chat bubble. The Home radio log and an open flight's
// log in the Logbook tab both draw it, so one radio has one look. The HUD draws
// the same bubble; this is the panel's half of that.

namespace zoal_atc::ui::panel {

struct Bubble {
  std::vector<std::string> lines;
  std::string speaker;
  std::string tag;
  float width = 0.0f;  // the bubble
  float row = 0.0f;    // the bubble or its label, whichever is wider
  float height = 0.0f; // label, gap and bubble
};

constexpr float kBubblePadX = 13.0f;
constexpr float kBubblePadY = 8.0f;
constexpr float kBubblePx = 15.0f;
constexpr float kBubbleLine = 15.0f * 1.45f;
constexpr float kSpeakerBox = 16.0f;
constexpr float kSpeakerGap = 3.0f;



// How tall and wide a transmission will be, and what it says: measured before
// it is drawn, because a long log only draws what is on screen.
Bubble measure_bubble(const Canvas &canvas, const HudEntry &entry,
                      const std::string &own_callsign, float max_width);

// One transmission, as a chat bubble: who spoke is carried by side, by colour
// and by a name above it -- three cues, because this is read at a glance.
void bubble(const Canvas &canvas, const HudEntry &entry, const Bubble &b, float left,
            float right, float y);

} // namespace zoal_atc::ui::panel

#endif
