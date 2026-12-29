#include "panel/canvas.hpp"
#include "panel/components/bubble.hpp"
#include "panel/theme.hpp"
#include "zoal_atc/gui/display_numbers.hpp"
#include "zoal_atc/gui/hud_model.hpp"

#include <algorithm>
#include <cmath>

// One transmission as a chat bubble. The Home radio log and an open flight's
// log in the Logbook tab both draw it, so one radio has one look.
namespace zoal_atc::ui::panel {
using gui::HudEntry;
using gui::HudTheme;
using gui::HudTone;
using gui::PanelSession;
using zoal_atc::gui::tr;

Bubble measure_bubble(const Canvas &canvas, const HudEntry &entry,
                      const std::string &own_callsign, float max_width) {
  Bubble b;
  b.speaker = upper(tr(gui::hud_speaker(entry, own_callsign)));
  if (entry.overheard) {
    b.tag = upper(entry.addressed_to.empty() ? "overheard"
                                             : tr("to ") + entry.addressed_to);
  }
  const float px = canvas.css(kBubblePx);
  b.lines = wrap_lines(canvas.face.regular, px, gui::display_numbers(entry.text),
                       max_width - kBubblePadX * 2.0f);
  float words = 0.0f;
  for (const std::string &line : b.lines) {
    words = std::max(words, measure(canvas.face.regular, px, line).x);
  }
  b.width = std::min(max_width, std::ceil(words) + kBubblePadX * 2.0f);
  float label = label_width(canvas, b.speaker, 11.0f, kLabelTracking, canvas.face.bold) + 8.0f;
  if (!b.tag.empty()) {
    label += 6.0f + label_width(canvas, b.tag, 10.0f, 0.06f, canvas.face.bold) + 14.0f;
  }
  b.row = std::max(b.width, label);
  b.height = kSpeakerBox + kSpeakerGap +
             kBubbleLine * static_cast<float>(b.lines.size()) +
             kBubblePadY * 2.0f;
  return b;
}
void bubble(const Canvas &canvas, const HudEntry &entry, const Bubble &b, float left,
            float right, float y) {
  const Palette &p = canvas.p;
  const bool from_pilot = entry.kind != "atc";
  const ImU32 seat = seat_colour(p, gui::hud_tone(entry));

  // The speaker, on the bubble's own side.
  float label_w = label_width(canvas, b.speaker, 11.0f, kLabelTracking, canvas.face.bold);
  float tag_w = 0.0f;
  if (!b.tag.empty()) {
    tag_w = label_width(canvas, b.tag, 10.0f, 0.06f, canvas.face.bold) + 14.0f;
  }
  const float whole = label_w + (tag_w > 0.0f ? 6.0f + tag_w : 0.0f);
  float x = from_pilot ? right - 4.0f - whole : left + 4.0f;
  label_text(canvas, ImVec2(x, centred(y, kSpeakerBox, canvas.css(11.0f))), b.speaker,
             seat, 11.0f, kLabelTracking, canvas.face.bold);
  if (tag_w > 0.0f) {
    x += label_w + 6.0f;
    const ImVec2 tmin(x, y);
    const ImVec2 tmax(x + tag_w, y + kSpeakerBox);
    canvas.draw->AddRectFilled(tmin, tmax, p.raised, kSpeakerBox * 0.5f);
    label_text(canvas, ImVec2(x + 7.0f, centred(y, kSpeakerBox, canvas.css(10.0f))),
               b.tag, p.text_dim, 10.0f, 0.06f, canvas.face.bold);
  }
  y += kSpeakerBox + kSpeakerGap;

  const float bx = from_pilot ? right - b.width : left;
  const ImVec2 bmin(bx, y);
  const ImVec2 bmax(bx + b.width, y + b.height - kSpeakerBox - kSpeakerGap);
  // The speaker's corner tucked in.
  const float tl = from_pilot ? kRadiusLg : 4.0f;
  const float tr = from_pilot ? 4.0f : kRadiusLg;
  ImU32 fill = p.surface_comm;
  ImU32 edge = mix(seat & ~IM_COL32_A_MASK, seat, 0.30f);
  ImU32 words = p.text;
  if (entry.overheard) {
    // Another aircraft's clearance must not read as this cockpit's, or a
    // routing bug looks like normal operation.
    fill = 0;
    words = p.text_feed;
  } else if (from_pilot) {
    fill = p.pilot_bubble;
    edge = p.pilot_border;
  }
  if (fill != 0) {
    rounded_path(canvas.draw, bmin, bmax, tl, tr, kRadiusLg, kRadiusLg);
    canvas.draw->PathFillConvex(fill);
  }
  if (entry.overheard) {
    const ImDrawFlags corners =
        ImDrawFlags_RoundCornersAll &
        ~(from_pilot ? ImDrawFlags_RoundCornersTopRight
                     : ImDrawFlags_RoundCornersTopLeft);
    dashed_rect(canvas.draw, bmin, bmax, p.border_strong, kRadiusLg, corners);
  } else {
    rounded_path(canvas.draw, ImVec2(bmin.x + 0.5f, bmin.y + 0.5f),
                 ImVec2(bmax.x - 0.5f, bmax.y - 0.5f), tl, tr, kRadiusLg,
                 kRadiusLg);
    canvas.draw->PathStroke(edge, 1.0f, ImDrawFlags_Closed);
  }
  const float px = canvas.css(kBubblePx);
  float ly = bmin.y + kBubblePadY;
  for (const std::string &line : b.lines) {
    canvas.draw->AddText(canvas.face.regular, px,
                         ImVec2(bmin.x + kBubblePadX, centred(ly, kBubbleLine, px)),
                     words, line.c_str());
    ly += kBubbleLine;
  }
}

} // namespace zoal_atc::ui::panel
