#ifndef ZOAL_ATC_UI_PANEL_CANVAS_HPP
#define ZOAL_ATC_UI_PANEL_CANVAS_HPP

#include "panel/view.hpp"
#include "panel/theme.hpp"
#include "zoal_atc/gui/i18n.hpp"
#include "imgui.h"

#include <functional>
#include <utility>

// One frame's drawing context, the panel's sizes in boxels, and the text and
// path helpers nearly every draw call goes through.
//
// A boxel is the React panel's CSS pixel, scaled by the face: every number in
// the panel is one of these, which is what keeps it looking like the CSS it
// replaced.

namespace zoal_atc::ui::panel {

// Inside this namespace `gui` is zoal_atc::gui, and `tr` is its translator, as
// they were in the one file this was cut out of.
using gui::HudEntry;
using gui::HudTheme;
using gui::HudTone;
using gui::PanelSession;
using zoal_atc::gui::tr;

constexpr float kPi = 3.14159265358979f;

// --- sizes, in boxels: the React panel's CSS px ----------------------------------

constexpr float kPadTop = 12.0f;
constexpr float kPadX = 14.0f;
constexpr float kPadBottom = 14.0f;
constexpr float kGap = 10.0f;
constexpr float kRadius = 10.0f;
constexpr float kRadiusLg = 14.0f;
constexpr float kButtonHeight = 34.0f;
constexpr float kInputHeight = 36.0f;
// From here Home's cards stand in one row.
constexpr float kHomeOneRow = 980.0f;
constexpr float kTileGap = 6.0f;
constexpr float kTileHeight = 80.0f;
constexpr float kLabelTracking = 0.07f;
constexpr float kStickSlack = 48.0f;
constexpr float kWindowRadius = 16.0f;

// A row of the Traffic tab's list. The Logbook's flight table stands on the
// same heading height, so the two tables read as one.
constexpr float kTrafficRow = 32.0f;
constexpr float kTrafficHead = 22.0f;

// One frame's drawing context.
struct Canvas {
  const Typeface &face;
  const Palette &p;
  ImDrawList *draw;
  const PanelFrame &frame;

  float css(float px) const { return face.css(px); }

  void later(std::function<void()> action) const {
    if (frame.later != nullptr) {
      frame.later->push_back(std::move(action));
    } else {
      action();
    }
  }
};

inline float centred(float top, float box, float size) {
  return top + (box - size) * 0.5f;
}

// A path with its own radius at each corner: CSS can tuck one corner of a
// bubble in to 4px, which ImGui's all-or-nothing corner flags cannot.
void rounded_path(ImDrawList *draw, ImVec2 a, ImVec2 b, float tl, float tr,
                  float br, float bl);

// Tracked, upper-cased text -- a label -- and how wide it will be.
void label_text(const Canvas &canvas, ImVec2 pos, const std::string &value,
                ImU32 colour, float px = 11.0f, float tracking = kLabelTracking,
                ImFont *font = nullptr);

float label_width(const Canvas &canvas, const std::string &value, float px = 11.0f,
                  float tracking = kLabelTracking, ImFont *font = nullptr);

// What the logbook adds up to over the range chosen on its tab. Nothing when
// there is no logbook: the figures then read as no flights yet.
inline const gui::LogbookStats &figures(const Canvas &canvas) {
  static const gui::LogbookStats kNone;
  return canvas.frame.logbook != nullptr ? *canvas.frame.logbook : kNone;
}

} // namespace zoal_atc::ui::panel

#endif
