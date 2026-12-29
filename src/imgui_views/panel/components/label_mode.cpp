#include "panel/canvas.hpp"
#include "panel/components/label_mode.hpp"
#include "panel/widgets.hpp"

#include <algorithm>
#include <cstdint>

namespace zoal_atc::ui::panel {
using gui::PanelSession;
using zoal_atc::gui::tr;

// When the tags over the aircraft are drawn, as the Traffic tab and Settings
// both offer it. Returns the width taken, so a row can place beside it.
float label_mode_picker(const Canvas &canvas, PanelSession &session, float left, float y,
                        bool ready) {
  const gui::LabelMode modes[] = {gui::LabelMode::all, gui::LabelMode::no_cockpit,
                                  gui::LabelMode::off};
  const gui::LabelMode chosen = session.label_mode();
  const int selected = static_cast<int>(
      std::find(std::begin(modes), std::end(modes), chosen) - std::begin(modes));
  const std::vector<std::string> labels{tr("All views"), tr("Hide in cockpit"), tr("Off")};
  float width = 0.0f;
  const int picked = segmented_at(canvas, "label_mode", left, y, labels, selected, &width);
  if (modes[picked] != chosen && ready) {
    const gui::LabelMode mode = modes[picked];
    const std::uint64_t steady = canvas.frame.steady_ms;
    canvas.later([&session, mode, steady] { session.set_label_mode(mode, steady); });
  }
  return width;
}

} // namespace zoal_atc::ui::panel
