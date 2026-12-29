#include "panel/canvas.hpp"
#include "panel/components/tile.hpp"
#include "panel/widgets.hpp"

namespace zoal_atc::ui::panel {
using gui::HudEntry;
using gui::HudTheme;
using gui::HudTone;
using gui::PanelSession;
using zoal_atc::gui::tr;

// A label, a value and a detail, on whatever card they stand.
void tile(const Canvas &canvas, const char *id, ImVec2 min, ImVec2 size,
          const std::string &label, const std::string &value,
          const std::string &detail, bool dim, const TileAction *action) {
  const Palette &p = canvas.p;
  const ImVec2 max(min.x + size.x, min.y + size.y);
  const float inner = size.x - 24.0f;

  const float label_box = 16.0f;
  float y = min.y + 9.0f;
  label_text(canvas, ImVec2(min.x + 12.0f, centred(y, label_box, canvas.css(11.0f))),
             label, p.text_dim);
  if (action != nullptr) {
    // The one obvious thing to do with a readout, on its label line so it
    // costs no height.
    const float bw = button_width(canvas, action->label, 12.0f, 8.0f);
    const ImVec2 bmin(max.x - 6.0f - bw, y - 2.0f);
    if (button(canvas, id, bmin, ImVec2(bw, 20.0f), action->label, action->variant,
               action->enabled, 12.0f)) {
      canvas.later(action->run);
    }
  }
  y += label_box + 3.0f;

  const float value_px = canvas.css(19.0f);
  const float value_box = 19.0f * 1.35f;
  canvas.draw->AddText(canvas.face.semibold, value_px,
                       ImVec2(min.x + 12.0f, centred(y, value_box, value_px)),
                   faded(p.text, dim ? 0.45f : 1.0f),
                   fit(canvas.face.semibold, value_px, value, inner).c_str());
  y += value_box + 3.0f;
  if (!detail.empty()) {
    const float detail_px = canvas.css(12.0f);
    canvas.draw->AddText(canvas.face.regular, detail_px,
                         ImVec2(min.x + 12.0f, centred(y, 12.0f * 1.4f, detail_px)),
                     p.text_dim,
                     fit(canvas.face.regular, detail_px, detail, inner).c_str());
  }
}

} // namespace zoal_atc::ui::panel
