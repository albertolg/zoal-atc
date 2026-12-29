#ifndef ZOAL_ATC_UI_PANEL_TABS_SETTINGS_FLOW_HPP
#define ZOAL_ATC_UI_PANEL_TABS_SETTINGS_FLOW_HPP

#include "panel/widgets.hpp"

#include <cstddef>
#include <string>
#include <vector>

// The settings column: where its rows start, how wide it is, and how far down
// it has got.
//
// The rows themselves are in settings_rows.hpp. What is left here is the ruler
// they advance and the one piece of prose they share -- an error a save left
// behind.

namespace zoal_atc::ui::panel {

struct Flow {
  const Canvas &canvas;
  float x;
  float width;
  float y;
  // Set by the section's drawer before its final row, which then closes without
  // the rule under it: a section ends on its last setting, not on a line.
  bool last = false;

  void gap() { y += 6.0f; }

  // What a save refused, in the danger colour, under the row that raised it.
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

} // namespace zoal_atc::ui::panel

#endif