#include "panel/canvas.hpp"
#include "panel/tabs/logbook/logbook.hpp"
#include "panel/components/charts.hpp"
#include "panel/tabs/logbook/figures.hpp"
#include "panel/tabs/logbook/flight_table.hpp"
#include "panel/widgets.hpp"

#include <cmath>

// The Logbook tab: what flights.csv adds up to over a range, and one
// flight's own figures and radio log when one is open.
namespace zoal_atc::ui::panel {
using gui::HudEntry;
using gui::HudTheme;
using gui::HudTone;
using gui::PanelSession;
using zoal_atc::gui::tr;

constexpr float kChartHeight = 186.0f;

// Two centred lines where there is nothing to list.
void nothing_here(const Canvas &canvas, ImVec2 min, ImVec2 max, const std::string &title,
                  const std::string &hint) {
  const float middle = (min.x + max.x) * 0.5f;
  const float y = min.y + (max.y - min.y) * 0.4f;
  const float tp = canvas.css(15.0f);
  const float hp = canvas.css(13.0f);
  canvas.draw->AddText(canvas.face.semibold, tp,
                       ImVec2(middle - measure(canvas.face.semibold, tp, title).x * 0.5f, y),
                   canvas.p.text_feed, title.c_str());
  canvas.draw->AddText(canvas.face.regular, hp,
                       ImVec2(middle - measure(canvas.face.regular, hp, hint).x * 0.5f, y + 24.0f),
                   canvas.p.text_dim, hint.c_str());
}
void logbook_tab(const Canvas &canvas, PanelSession &session, PanelViewState &state, ImVec2 min,
                 ImVec2 max) {
  const Palette &p = canvas.p;
  if (state.open_flight) {
    flight_log(canvas, state, session.fuel_in_lb(), min, max);
    return;
  }
  const gui::LogbookStats &stats = figures(canvas);
  if (stats.career.flights == 0) {
    card(canvas, min, max);
    nothing_here(canvas, min, max, tr("No flights yet"),
                 tr("A flight is added when you have landed, stopped and shut down the engines."));
    return;
  }

  // ---- the range, which everything under it follows ----
  label_text(canvas, ImVec2(min.x + 4.0f, centred(min.y, 28.0f, canvas.css(11.0f))),
             stats.bars.empty() ? ""
                                : bar_name(stats.bars.front()) + " \xE2\x80\x93 " +
                                      bar_name(stats.bars.back()),
             p.text_dim);
  state.logbook_range = static_cast<gui::LogbookRange>(
      segmented(canvas, "logbook_range", max.x, min.y, {tr("30 days"), tr("12 months"), tr("All")},
                static_cast<int>(state.logbook_range), nullptr));

  ImGui::SetCursorScreenPos(ImVec2(min.x, min.y + 28.0f + kGap));
  ImGui::BeginChild("logbook", ImVec2(max.x - min.x, max.y - min.y - 28.0f - kGap),
                    ImGuiChildFlags_None, ImGuiWindowFlags_NoBackground);
  const Canvas inner{canvas.face, canvas.p, ImGui::GetWindowDrawList(), canvas.frame};
  const ImVec2 origin = ImGui::GetCursorScreenPos();
  const float width = ImGui::GetContentRegionAvail().x - (ImGui::GetScrollMaxY() > 0.0f ? 6.0f : 0.0f);
  float y = origin.y;

  y += figure_card(inner, range_figures(stats, session.fuel_in_lb()), ImVec2(origin.x, y), width) +
       kTileGap;

  // Side by side, or the hours above the other two in a narrow window.
  const bool one_row = width >= kHomeOneRow;
  const float chart_w = one_row ? std::floor((width - kTileGap * 2.0f) * 0.54f) : width;
  hours_chart(inner, stats, ImVec2(origin.x, y), ImVec2(origin.x + chart_w, y + kChartHeight));
  float x = origin.x + chart_w + kTileGap;
  float share_w = (width - chart_w - kTileGap * 2.0f) * 0.5f;
  if (!one_row) {
    y += kChartHeight + kTileGap;
    x = origin.x;
    share_w = (width - kTileGap) * 0.5f;
  }
  share_chart(inner, ImVec2(x, y), ImVec2(x + share_w, y + kChartHeight), tr("Aircraft by hours"),
              stats.aircraft, true);
  x += share_w + kTileGap;
  share_chart(inner, ImVec2(x, y), ImVec2(x + share_w, y + kChartHeight),
              tr("Airports by flights"), stats.airports, false);
  y += kChartHeight + kTileGap;

  y += flight_table(inner, state, stats, ImVec2(origin.x, y), width,
                    ImGui::GetWindowHeight() - (y - origin.y));
  ImGui::SetCursorScreenPos(origin);
  ImGui::Dummy(ImVec2(1.0f, y - origin.y));
  ImGui::EndChild();
}

} // namespace zoal_atc::ui::panel
