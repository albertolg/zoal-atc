#ifndef ZOAL_ATC_UI_PANEL_TABS_SETTINGS_FLOW_HPP
#define ZOAL_ATC_UI_PANEL_TABS_SETTINGS_FLOW_HPP

#include "panel/widgets.hpp"

#include <cstddef>

// The settings column: a section rule and the rows under it, and a label
// with an entry field and the buttons that act on it.

namespace zoal_atc::ui::panel {

struct Flow {
  const Canvas &canvas;
  float x;
  float width;
  float y;
  bool first_section = true;

  void section(const std::string &title) {
    const Palette &p = canvas.p;
    if (!first_section) {
      y += 14.0f;
    }
    first_section = false;
    const float box = 12.0f * 1.4f;
    label_text(canvas, ImVec2(x, centred(y, box, canvas.css(12.0f))), title, p.accent,
               12.0f, 0.08f, canvas.face.bold);
    y += box + 4.0f;
    canvas.draw->AddLine(ImVec2(x, y), ImVec2(x + width, y), p.border_strong, 1.0f);
    y += 1.0f;
  }

  void begin_setting() { y += 10.0f; }

  void end_setting(bool last = false) {
    y += 10.0f;
    if (!last) {
      canvas.draw->AddLine(ImVec2(x, y), ImVec2(x + width, y), canvas.p.border, 1.0f);
      y += 1.0f;
    }
  }

  void gap() { y += 6.0f; }

  void label(const std::string &value) {
    const float box = 16.0f;
    label_text(canvas, ImVec2(x + 2.0f, centred(y, box, canvas.css(11.0f))), value,
               canvas.p.text_dim);
    y += box;
  }

  void strong(const std::string &value) {
    const float px = canvas.css(15.0f);
    const float box = 15.0f * 1.4f;
    canvas.draw->AddText(canvas.face.semibold, px, ImVec2(x + 2.0f, centred(y, box, px)),
                         canvas.p.text, fit(canvas.face.semibold, px, value, width).c_str());
    y += box;
  }

  void help(const std::string &value) {
    // Held to a reading measure: a 1400px line is read once and lost on the
    // way back.
    y += paragraph(canvas, ImVec2(x + 2.0f, y), std::min(width - 4.0f, 680.0f),
                   value, canvas.p.text_dim);
  }

  void error(const std::string &value) {
    if (value.empty()) {
      return;
    }
    gap();
    y += paragraph(canvas, ImVec2(x + 2.0f, y), width - 4.0f, value, canvas.p.danger);
  }
};


// A label, an entry field and the buttons that act on it, in one row.
struct RowButton {
  std::string label;
  Variant variant;
  bool enabled;
  bool *pressed;
};

// Returns whether Enter was pressed in the field.
bool control_row(Flow &flow, const char *id, const std::string &label,
                 char *buffer, std::size_t capacity,
                 const FieldOptions &options, std::vector<RowButton> buttons);

} // namespace zoal_atc::ui::panel

#endif
