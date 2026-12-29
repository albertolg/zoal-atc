#ifndef ZOAL_ATC_UI_PANEL_TABS_LOGBOOK_FIGURES_HPP
#define ZOAL_ATC_UI_PANEL_TABS_LOGBOOK_FIGURES_HPP

#include "panel/canvas.hpp"
#include "zoal_atc/gui/flight_stats.hpp"

// The figures: seven on a card, for a range and for one flight, so the two
// read the same way.

namespace zoal_atc::ui::panel {

struct Figure {
  const char *id;
  std::string label, value, detail;
};

// Seven figures on one card: a row, or two in a narrow window. Returns its
// height.
float figure_card(const Canvas &canvas, const std::vector<Figure> &figures, ImVec2 min,
                  float width);

std::vector<Figure> range_figures(const gui::LogbookStats &stats, bool in_lb);
std::vector<Figure> flight_figures(const gui::LoggedFlight &f, bool in_lb);

} // namespace zoal_atc::ui::panel

#endif
