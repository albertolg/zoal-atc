#include "panel/canvas.hpp"
#include "panel/tabs/settings/logbook_section.hpp"

namespace zoal_atc::ui::panel {
using gui::HudEntry;
using gui::HudTheme;
using gui::HudTone;
using gui::PanelSession;
using zoal_atc::gui::tr;

// How many radio logs the plugin keeps on disk: a stepper, because the number
// is small and a pilot nudges it rather than types it.
void logbook_settings(Flow &flow, PanelSession &session, const Canvas &inner,
                      std::uint64_t steady) {
  flow.begin_setting();
  const std::uint64_t keep = session.logbook_keep();
  flow.label(tr("Logs kept"));
  flow.strong(keep == 0 ? std::string(tr("All")) : std::to_string(keep));
  flow.gap();
  const float mw = button_width(inner, "\xE2\x88\x92") + 8.0f; // a minus sign
  const float pw = button_width(inner, "+") + 8.0f;
  const bool ready = session.settings_loaded();
  if (button(inner, "logbook_fewer", ImVec2(flow.x + 2.0f, flow.y), ImVec2(mw, kButtonHeight),
             "\xE2\x88\x92", Variant::outlined, ready && keep != 1)) {
    const std::uint64_t next = keep == 0 ? 100 : keep - (keep > 10 ? 5 : 1);
    flow.canvas.later([&session, next, steady] { session.set_logbook_keep(next, steady); });
  }
  if (button(inner, "logbook_more", ImVec2(flow.x + 2.0f + mw + 8.0f, flow.y),
             ImVec2(pw, kButtonHeight), "+", Variant::outlined, ready && keep != 0)) {
    const std::uint64_t next = keep >= 100 ? 0 : keep + (keep >= 10 ? 5 : 1);
    flow.canvas.later([&session, next, steady] { session.set_logbook_keep(next, steady); });
  }
  flow.y += kButtonHeight;
  flow.gap();
  flow.help(tr("Your conversation with ATC is written to the logbook folder inside the "
               "zoal-atc plugin folder, one file per flight, in English and in the "
               "reply language, with the filed plan and the flight's times. flights.csv there "
               "lists every flight and is always kept. Only the newest files are kept; past 100 "
               "keeps them all."));
  flow.end_setting();

  flow.begin_setting();
  flow.label(tr("Fuel in"));
  flow.gap();
  const bool in_lb = session.fuel_in_lb();
  const float uw = std::max(button_width(inner, "kg"), button_width(inner, "lb"));
  if (button(inner, "fuel_kg", ImVec2(flow.x + 2.0f, flow.y), ImVec2(uw, kButtonHeight), "kg",
             in_lb ? Variant::outlined : Variant::filled, ready)) {
    flow.canvas.later([&session, steady] { session.set_fuel_in_lb(false, steady); });
  }
  if (button(inner, "fuel_lb", ImVec2(flow.x + 2.0f + uw + 8.0f, flow.y),
             ImVec2(uw, kButtonHeight), "lb", in_lb ? Variant::filled : Variant::outlined, ready)) {
    flow.canvas.later([&session, steady] { session.set_fuel_in_lb(true, steady); });
  }
  flow.y += kButtonHeight;
  flow.gap();
  flow.help(tr("For the Logbook tab and the flight logs. flights.csv is always in kg."));
  flow.end_setting();
}

} // namespace zoal_atc::ui::panel
