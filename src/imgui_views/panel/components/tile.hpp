#ifndef ZOAL_ATC_UI_PANEL_COMPONENTS_TILE_HPP
#define ZOAL_ATC_UI_PANEL_COMPONENTS_TILE_HPP

#include "panel/widgets.hpp"

// A label, a value and a detail, on whatever card they stand: Home's tiles and
// the Logbook's figures are both made of these.

namespace zoal_atc::ui::panel {

struct TileAction {
  std::string label;
  bool enabled = true;
  std::function<void()> run;
  Variant variant = Variant::text;
};



// A tile. With an `action`, the one obvious thing to do with the readout sits
// on its label line, so it costs no height.
void tile(const Canvas &canvas, const char *id, ImVec2 min, ImVec2 size,
          const std::string &label, const std::string &value,
          const std::string &detail, bool dim, const TileAction *action);

} // namespace zoal_atc::ui::panel

#endif
