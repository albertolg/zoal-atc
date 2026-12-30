#include "hud/canvas.hpp"

#include "zoal_atc/gui/hud_layout.hpp"

namespace zoal_atc::ui::hud {

namespace {

ImU32 shadow_of(const Palette &p, float opacity) {
  return faded(rgba(p.shadow, p.shadow_alpha), opacity);
}

} // namespace

float widest_row() { return gui::HudPlacement{}.width - kPad * 2.0f; }

void text(const Canvas &c, ImFont *font, float size, ImVec2 pos, ImU32 colour,
          const std::string &value, float opacity) {
  ui::text(c.draw, font, size, pos, faded(colour, opacity), value, shadow_of(c.p, opacity), 0.0f);
}

float tracked_width(const Canvas &c, ImFont *font, float size, const std::string &value,
                    float tracking) {
  return ui::tracked_width(c.face, font, size, value, tracking);
}

void tracked_text(const Canvas &c, ImFont *font, float size, ImVec2 pos, ImU32 colour,
                  const std::string &value, float tracking, float opacity) {
  ui::tracked_text(c.draw, c.face, font, size, pos, faded(colour, opacity), value, tracking,
                   shadow_of(c.p, opacity));
}

bool hit(const char *id, ImVec2 min, ImVec2 size, bool *hovered) {
  ImGui::SetCursorScreenPos(min);
  const bool clicked = ImGui::InvisibleButton(id, size);
  *hovered = ImGui::IsItemHovered();
  return clicked;
}

void glass_panel(const Canvas &c, ImVec2 min, ImVec2 max, float radius) {
  glass_panel(c, min, max, radius, edge(c.p));
}

void glass_panel(const Canvas &c, ImVec2 min, ImVec2 max, float radius, ImU32 border) {
  c.draw->AddRectFilled(min, max, glass(c.p), radius);
  c.draw->AddRect(min, max, border, radius, 1.0f);
}

} // namespace zoal_atc::ui::hud
