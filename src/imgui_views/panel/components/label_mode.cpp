#include "panel/canvas.hpp"
#include "panel/components/label_mode.hpp"
#include "panel/widgets.hpp"

#include <algorithm>
#include <cstdint>

namespace zoal_atc::ui::panel {
using gui::PanelSession;
using zoal_atc::gui::tr;

// The three modes, and the words each is called. One list, so the Traffic
// tab's chooser and Settings' row cannot drift apart.
const std::vector<gui::LabelMode> &label_modes() {
  static const std::vector<gui::LabelMode> kModes{gui::LabelMode::all,
                                                  gui::LabelMode::no_cockpit,
                                                  gui::LabelMode::off};
  return kModes;
}

std::vector<std::string> label_mode_labels() {
  return {tr("All views"), tr("Hide in cockpit"), tr("Off")};
}

// When the tags over the aircraft are drawn, as the Traffic tab and Settings
// both offer it. Returns the width taken, so a row can place beside it.
float label_mode_picker(const Canvas &canvas, PanelSession &session, float left, float y,
                        bool ready) {
  const std::vector<gui::LabelMode> &modes = label_modes();
  const gui::LabelMode chosen = session.label_mode();
  const int selected = static_cast<int>(
      std::find(modes.begin(), modes.end(), chosen) - modes.begin());
  const std::vector<std::string> labels = label_mode_labels();
  float width = 0.0f;
  const int picked = segmented_at(canvas, "label_mode", left, y, labels, selected, &width);
  if (modes[static_cast<std::size_t>(picked)] != chosen && ready) {
    const gui::LabelMode mode = modes[static_cast<std::size_t>(picked)];
    const std::uint64_t steady = canvas.frame.steady_ms;
    canvas.later([&session, mode, steady] { session.set_label_mode(mode, steady); });
  }
  return width;
}

} // namespace zoal_atc::ui::panel
