#include "panel/tabs/logbook/figures.hpp"
#include "panel/canvas.hpp"
#include "panel/components/tile.hpp"
#include "panel/widgets.hpp"

namespace zoal_atc::ui::panel {
using zoal_atc::gui::tr;

constexpr float kFigureHeight = 80.0f;

std::string percent_of_block(std::uint64_t minutes, std::uint64_t block) {
  return std::to_string(block == 0 ? 0 : (minutes * 100 + block / 2) / block) + tr("% of block");
}
// Seven figures on one card: a row, or two in a narrow window. Returns its height.
float figure_card(const Canvas &canvas, const std::vector<Figure> &figures, ImVec2 min,
                  float width) {
  const std::size_t columns = width >= kHomeOneRow ? figures.size() : 4;
  const std::size_t rows = (figures.size() + columns - 1) / columns;
  const float height = kFigureHeight * static_cast<float>(rows);
  card(canvas, min, ImVec2(min.x + width, min.y + height));
  const float each = width / static_cast<float>(columns);
  for (std::size_t i = 0; i < figures.size(); ++i) {
    const Figure &f = figures[i];
    tile(canvas, f.id,
         ImVec2(min.x + each * static_cast<float>(i % columns),
                min.y +
                    kFigureHeight * static_cast<float>(
                                        i / columns)), // NOLINT(bugprone-integer-division): the row
         ImVec2(each, kFigureHeight), f.label, f.value, f.detail, false, nullptr);
  }
  return height;
}

std::string fuel_per_hour(double kg, std::uint64_t minutes, bool in_lb) {
  const double hours = static_cast<double>(minutes) / 60.0;
  return gui::format_fuel(hours > 0.0 ? kg / hours : 0.0, in_lb) + tr(" per hour");
}

std::vector<Figure> range_figures(const gui::LogbookStats &stats, bool in_lb) {
  const gui::FlightTotals &t = stats.totals;
  return {
      {"block", tr("Block"), gui::format_hours(t.block_minutes),
       tr("average ") + gui::format_hours(t.flights == 0 ? 0 : t.block_minutes / t.flights)},
      {"air", tr("Air"), gui::format_hours(t.air_minutes),
       percent_of_block(t.air_minutes, t.block_minutes)},
      {"night", tr("Night"), gui::format_hours(t.night_minutes),
       percent_of_block(t.night_minutes, t.block_minutes)},
      {"flights", tr("Flights"), gui::format_thousands(static_cast<double>(t.flights)),
       std::to_string(stats.airports.size()) +
           (stats.airports.size() == 1 ? tr(" airport") : tr(" airports"))},
      {"landings", tr("Landings"), gui::format_thousands(t.landings),
       std::to_string(t.night_landings) + tr(" at night")},
      {"distance", tr("Distance"), gui::format_thousands(t.distance_nm) + " nm",
       tr("longest ") + gui::format_thousands(t.longest_nm) + " nm"},
      {"fuel", tr("Fuel used"), gui::format_fuel(t.fuel_used_kg, in_lb),
       fuel_per_hour(t.fuel_used_kg, t.block_minutes, in_lb)},
  };
}

// "22:05Z – 23:20Z", with a dash for an end that never came.
std::string between(const std::string &from, const std::string &to) {
  return (from.empty() ? gui::kUnknown : from) + " \xE2\x80\x93 " +
         (to.empty() ? gui::kUnknown : to);
}

std::vector<Figure> flight_figures(const gui::LoggedFlight &f, bool in_lb) {
  return {
      {"aircraft", tr("Aircraft"), f.aircraft_type.empty() ? gui::kUnknown : f.aircraft_type,
       f.registration},
      {"block", tr("Block"), gui::format_hours(f.block_minutes), between(f.out, f.in)},
      {"air", tr("Air"), gui::format_hours(f.air_minutes), between(f.off, f.on)},
      {"night", tr("Night"), gui::format_hours(f.night_minutes),
       percent_of_block(f.night_minutes, f.block_minutes)},
      {"landings", tr("Landings"), std::to_string(f.day_landings + f.night_landings),
       std::to_string(f.night_landings) + tr(" at night")},
      {"distance", tr("Distance"), gui::format_thousands(f.distance_nm) + " nm",
       tr("up to ") + gui::format_thousands(f.max_altitude_ft) + " ft"},
      {"fuel", tr("Fuel used"), gui::format_fuel(f.fuel_used_kg, in_lb),
       fuel_per_hour(f.fuel_used_kg, f.block_minutes, in_lb)},
  };
}

} // namespace zoal_atc::ui::panel
