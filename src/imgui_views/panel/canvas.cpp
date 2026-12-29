#include "panel/canvas.hpp"

// The frame's text and path helpers: the CSS the panel replaced, in
// ImGui.
namespace zoal_atc::ui::panel {
using gui::HudEntry;
using gui::HudTheme;
using gui::HudTone;
using gui::PanelSession;
using zoal_atc::gui::tr;

// A path with its own radius at each corner: CSS can tuck one corner of a
// bubble in to 4px, which ImGui's all-or-nothing corner flags cannot.
void rounded_path(ImDrawList *draw, ImVec2 a, ImVec2 b, float tl, float tr,
                  float br, float bl) {
  auto corner = [&](ImVec2 centre, float r, float from, float to,
                    ImVec2 point) {
    if (r <= 0.0f) {
      draw->PathLineTo(point);
    } else {
      draw->PathArcTo(centre, r, from, to);
    }
  };
  corner(ImVec2(a.x + tl, a.y + tl), tl, kPi, 1.5f * kPi, a);
  corner(ImVec2(b.x - tr, a.y + tr), tr, 1.5f * kPi, 2.0f * kPi,
         ImVec2(b.x, a.y));
  corner(ImVec2(b.x - br, b.y - br), br, 0.0f, 0.5f * kPi, b);
  corner(ImVec2(a.x + bl, b.y - bl), bl, 0.5f * kPi, kPi, ImVec2(a.x, b.y));
}

void label_text(const Canvas &canvas, ImVec2 pos, const std::string &value,
                ImU32 colour, float px, float tracking, ImFont *font) {
  tracked_text(canvas.draw, canvas.face, font ? font : canvas.face.semibold, canvas.css(px),
               pos, colour, upper(value), tracking);
}

float label_width(const Canvas &canvas, const std::string &value, float px,
                  float tracking, ImFont *font) {
  return tracked_width(canvas.face, font ? font : canvas.face.semibold, canvas.css(px),
                       upper(value), tracking);
}

} // namespace zoal_atc::ui::panel
