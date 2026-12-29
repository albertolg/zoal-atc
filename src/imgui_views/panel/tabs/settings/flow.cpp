#include "panel/canvas.hpp"
#include "panel/tabs/settings/flow.hpp"

#include <algorithm>

// A label, an entry field and the buttons that act on it, in one row.
namespace zoal_atc::ui::panel {
using gui::HudEntry;
using gui::HudTheme;
using gui::HudTone;
using gui::PanelSession;
using zoal_atc::gui::tr;

bool control_row(Flow &flow, const char *id, const std::string &label,
                 char *buffer, std::size_t capacity, const FieldOptions &options,
                 std::vector<RowButton> buttons) {
  const Canvas &canvas = flow.canvas;
  const float label_w = 150.0f;
  const float x0 = flow.x;
  label_text(canvas, ImVec2(x0 + 2.0f, centred(flow.y, kInputHeight, canvas.css(11.0f))),
             label, canvas.p.text_dim);
  float buttons_w = 0.0f;
  for (const RowButton &b : buttons) {
    buttons_w += button_width(canvas, b.label) + 8.0f;
  }
  const float field_x = x0 + label_w;
  const float field_w = std::max(120.0f, flow.width - label_w - buttons_w);
  const bool entered = field(canvas, id, ImVec2(field_x, flow.y),
                             ImVec2(field_w, kInputHeight), buffer, capacity, options);
  float bx = field_x + field_w + 8.0f;
  ImGui::PushID(id);
  for (const RowButton &b : buttons) {
    const float bw = button_width(canvas, b.label);
    if (button(canvas, b.label.c_str(), ImVec2(bx, flow.y + 1.0f),
               ImVec2(bw, kButtonHeight), b.label, b.variant, b.enabled)) {
      *b.pressed = true;
    }
    bx += bw + 8.0f;
  }
  ImGui::PopID();
  flow.y += kInputHeight;
  return entered;
}

} // namespace zoal_atc::ui::panel
