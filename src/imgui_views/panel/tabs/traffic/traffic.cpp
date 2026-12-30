#include "panel/tabs/traffic/traffic.hpp"
#include "panel/components/label_mode.hpp"
#include "panel/tabs/traffic/csl_picker.hpp"
#include "panel/tabs/traffic/tracking_card.hpp"
#include "panel/tabs/traffic/traffic_list.hpp"
#include "panel/widgets.hpp"

#include <algorithm> // std::find
#include <iterator>  // std::begin, std::end

// The Traffic tab: what the console's aircraft add up to, the one being
// tracked, and every other, nearest first.
namespace zoal_atc::ui::panel {
using gui::PanelSession;
using zoal_atc::gui::tr;

void run_track(const Canvas &canvas, const std::string &id) {
  const TrafficActions *actions = canvas.frame.traffic_actions;
  if (actions != nullptr && actions->track) {
    canvas.later([actions, id] { actions->track(id); });
  }
}

void run_follow(const Canvas &canvas, const std::string &id) {
  const TrafficActions *actions = canvas.frame.traffic_actions;
  if (actions != nullptr && actions->follow) {
    canvas.later([actions, id] { actions->follow(id); });
  }
}

// The filter's chooser. Returns its width.
float traffic_filters(const Canvas &canvas, PanelViewState &state, float right, float y) {
  const gui::TrafficFilter filters[] = {gui::TrafficFilter::all, gui::TrafficFilter::pilots,
                                        gui::TrafficFilter::ai};
  const int selected =
      static_cast<int>(std::find(std::begin(filters), std::end(filters), state.traffic_filter) -
                       std::begin(filters));
  float width = 0.0f;
  state.traffic_filter = filters[segmented(canvas, "traffic_filter", right, y,
                                           {tr("All"), tr("Pilots"), tr("AI")}, selected, &width)];
  return width;
}

void traffic_tab(const Canvas &canvas, PanelSession &session, PanelViewState &state, ImVec2 min,
                 ImVec2 max) {
  const Palette &p = canvas.p;
  const float width = max.x - min.x;
  const gui::TrafficPanel *traffic = canvas.frame.traffic;

  // No models: choosing a folder is the only thing this tab can do.
  if (traffic != nullptr && traffic->csl.missing) {
    csl_picker(canvas, state, *traffic, min, max);
    return;
  }
  if (traffic == nullptr || !traffic->available) {
    const std::string why = traffic == nullptr || traffic->unavailable.empty()
                                ? std::string(tr("Traffic is not running in this build."))
                                : tr(traffic->unavailable);
    const float y = min.y + 24.0f;
    const float px = canvas.css(16.0f);
    canvas.draw->AddText(canvas.face.semibold, px, ImVec2(min.x + 4.0f, y), p.text,
                         tr("Traffic is off"));
    paragraph(canvas, ImVec2(min.x + 4.0f, y + 28.0f), std::min(width - 8.0f, 680.0f), why,
              p.text_dim);
    return;
  }

  // ---- the summary and the filter ----
  float y = min.y;
  const std::string summary = std::to_string(traffic->total) + tr(" aircraft") + "  \xC2\xB7  " +
                              std::to_string(traffic->pilots) + tr(" pilots") + "  \xC2\xB7  " +
                              std::to_string(traffic->ai) + " AI";
  label_text(canvas, ImVec2(min.x + 4.0f, centred(y, 28.0f, canvas.css(11.0f))), summary,
             p.text_dim);
  const float filters_w = traffic_filters(canvas, state, max.x, y);
  // Where the models come from, and the way to change it.
  const std::string models = tr("CSL models");
  const float mw = button_width(canvas, models, 12.0f, 12.0f);
  if (button(canvas, "csl_change", ImVec2(max.x - filters_w - 10.0f - mw, y), ImVec2(mw, 28.0f),
             models, state.csl_picking ? Variant::tonal : Variant::text,
             canvas.frame.traffic_actions != nullptr, 12.0f)) {
    state.csl_picking = !state.csl_picking;
    if (state.csl_picking && canvas.frame.traffic_actions->rescan_csl) {
      const TrafficActions *actions = canvas.frame.traffic_actions;
      canvas.later([actions] { actions->rescan_csl(); });
    }
  }
  y += 28.0f + kGap;
  // When the tags are drawn: the same choice Settings › Appearance offers.
  label_mode_picker(canvas, session, min.x + 4.0f, y, session.settings_loaded());
  y += 28.0f + kGap;
  if (!traffic->tcas_holder.empty()) {
    // Drawn, but not on TCAS: the pilot otherwise has no way to know why.
    y += paragraph(canvas, ImVec2(min.x + 4.0f, y), std::min(width - 8.0f, 680.0f),
                   tr("Not on TCAS. It is held by ") + traffic->tcas_holder +
                       tr(". Disable that plugin to see this traffic there."),
                   p.warn) +
         kGap;
  }
  if (state.csl_picking) {
    csl_picker(canvas, state, *traffic, ImVec2(min.x, y), max);
    return;
  }

  // ---- the tracked aircraft ----
  const gui::TrafficPanelRow *tracked = nullptr;
  for (const auto &row : traffic->rows) {
    if (row.tracked) {
      tracked = &row;
    }
  }
  if (tracked != nullptr) {
    y += tracking_card(canvas, *traffic, *tracked, ImVec2(min.x, y), width) + kGap;
  }
  // ---- the list ----
  traffic_list(canvas, traffic, ImVec2(min.x, y), max);
}

} // namespace zoal_atc::ui::panel
