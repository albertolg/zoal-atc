#include "hud/transcript.hpp"

#include "zoal_atc/gui/display_numbers.hpp"
#include "zoal_atc/gui/hud_layout.hpp"
#include "zoal_atc/gui/i18n.hpp"

#include <algorithm>
#include <string>
#include <vector>

namespace zoal_atc::ui::hud {

using gui::HudLine;
using gui::HudSession;
using gui::HudTone;
using gui::tr;

namespace {

constexpr float kBubblePadX = 13.0f;
constexpr float kBubblePadY = 8.0f;
constexpr float kBubbleRadius = 12.0f;
constexpr float kSpeakerGap = 3.0f;
constexpr float kBubblePx = 14.0f;
constexpr float kSpeakerPx = 11.0f;
constexpr float kTagPx = 10.0f;
// The bubbles' CSS line-height (1.45): ImGui would set lines at the font's own
// 1.17, which reads cramped in a two-line clearance.
constexpr float kBubbleLine = 14.0f * 1.45f;
// CSS letter-spacing on the small uppercase labels, in em.
constexpr float kSpeakerTracking = 0.07f;

unsigned seat_colour(const Palette &p, HudTone tone) {
  switch (tone) {
  case HudTone::pilot:
    return p.active;
  case HudTone::delivery:
    return p.delivery;
  case HudTone::surface:
    return p.seat;
  case HudTone::tower:
    return p.tower;
  case HudTone::radar:
    return p.accent;
  case HudTone::advisory:
  case HudTone::atc:
    break;
  }
  return p.text_dim;
}

} // namespace

float transcript(const Canvas &c, const HudSession &session, float right, float y,
                 std::int64_t wall_ms, float *widest) {
  if (!session.shows_transcript()) {
    return y;
  }
  ImDrawList *draw = c.draw;
  const Palette &p = c.p;
  ImFont *regular = c.face.regular;
  ImFont *bold = c.face.bold;
  const float bubble_max = widest_row();
  const float wrap = bubble_max - kBubblePadX * 2.0f;
  for (const HudLine &line : session.feed().lines()) {
    const float opacity = gui::hud_line_opacity(line, wall_ms);
    if (opacity <= 0.0f) {
      continue;
    }
    const gui::HudEntry &entry = line.entry;
    const bool from_pilot = entry.kind != "atc";
    const HudTone tone = gui::hud_tone(entry);
    const unsigned seat = seat_colour(p, tone);
    const std::string speaker = upper(gui::tr(gui::hud_speaker(entry, session.callsign())));
    const std::string tag =
        entry.overheard
            ? (entry.addressed_to.empty() ? "overheard" : tr("to ") + entry.addressed_to)
            : "";

    const std::vector<std::string> lines =
        wrap_lines(regular, c.css(kBubblePx), gui::display_numbers(entry.text), wrap);
    float words_w = 0.0f;
    for (const std::string &part : lines) {
      words_w = std::max(words_w, measure(regular, c.css(kBubblePx), part).x);
    }
    const float bubble_w = std::min(bubble_max, words_w + kBubblePadX * 2.0f);
    const float bubble_h = kBubbleLine * static_cast<float>(lines.size()) + kBubblePadY * 2.0f;
    const float speaker_w = tracked_width(c, bold, c.css(kSpeakerPx), speaker, kSpeakerTracking);
    float label_w = speaker_w + 8.0f;
    const float tag_w = tag.empty() ? 0.0f : measure(regular, c.css(kTagPx), tag).x + 14.0f;
    if (!tag.empty()) {
      label_w += 6.0f + tag_w;
    }
    const float row_w = std::max(bubble_w, label_w);
    const float label_h = 16.0f;

    y += kGap;
    const float row_left = right - row_w;
    // A controller's name sits on the left of its row, this cockpit's on the
    // right, so whose words they were reads before the words do.
    float lx = from_pilot ? right - label_w + 4.0f : row_left + 4.0f;
    tracked_text(c, bold, c.css(kSpeakerPx), ImVec2(lx, y + (label_h - c.css(kSpeakerPx)) * 0.5f),
                 rgba(seat), speaker, kSpeakerTracking, opacity);
    if (!tag.empty()) {
      lx += speaker_w + 6.0f;
      const ImVec2 tmin(lx, y);
      const ImVec2 tmax(lx + tag_w, y + label_h);
      draw->AddRectFilled(tmin, tmax, faded(rgba(p.raised), opacity), label_h * 0.5f);
      draw->AddText(regular, c.css(kTagPx), ImVec2(lx + 7.0f, y + (label_h - c.css(kTagPx)) * 0.5f),
                    faded(rgba(p.text_dim), opacity), tag.c_str());
    }
    y += label_h + kSpeakerGap;

    const float bubble_left = from_pilot ? right - bubble_w : row_left;
    const ImVec2 bmin(bubble_left, y);
    const ImVec2 bmax(bubble_left + bubble_w, y + bubble_h);
    // The speaker's corner is tucked in, as in the panel's radio log.
    const ImDrawFlags corners =
        ImDrawFlags_RoundCornersAll &
        ~(from_pilot ? ImDrawFlags_RoundCornersTopRight : ImDrawFlags_RoundCornersTopLeft);
    ImU32 fill = glass(p);
    ImU32 border = rgba(seat, 0.30f);
    ImU32 words_colour = rgba(p.text);
    if (entry.overheard) {
      fill = rgba(p.sunken, 0.45f);
      border = rgba(p.border, p.border_alpha);
      words_colour = rgba(p.text_feed);
    } else if (from_pilot) {
      // The panel's sage wash would vanish over the sky; mixed into the glass.
      fill = rgba(blend(p.sunken, p.active, 0.21f), 0.77f);
      border = rgba(p.active, 0.26f);
    }
    draw->AddRectFilled(bmin, bmax, faded(fill, opacity), kBubbleRadius, corners);
    draw->AddRect(bmin, bmax, faded(border, opacity), kBubbleRadius, 1.0f, corners);
    float ly = bmin.y + kBubblePadY + (kBubbleLine - c.css(kBubblePx)) * 0.5f;
    for (const std::string &part : lines) {
      text(c, regular, c.css(kBubblePx), ImVec2(bmin.x + kBubblePadX, ly), words_colour, part,
           opacity);
      ly += kBubbleLine;
    }
    y += bubble_h;
    *widest = std::max(*widest, row_w);
  }
  return y;
}

} // namespace zoal_atc::ui::hud
