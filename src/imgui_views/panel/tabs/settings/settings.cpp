#include "panel/canvas.hpp"
#include "panel/tabs/settings/settings.hpp"
#include "panel/components/label_mode.hpp"
#include "panel/tabs/settings/appearance.hpp"
#include "panel/tabs/settings/calls.hpp"
#include "panel/tabs/settings/flow.hpp"
#include "panel/tabs/settings/logbook_section.hpp"
#include "panel/tabs/settings/speech.hpp"
#include "panel/widgets.hpp"

#include <algorithm>
#include <cstdint>

// The Settings tab: appearance, the calls made by button, speech
// recognition, the logbook, the connection, the callsign and the plan.
namespace zoal_atc::ui::panel {
using gui::HudEntry;
using gui::HudTheme;
using gui::HudTone;
using gui::PanelSession;
using zoal_atc::gui::tr;

void settings(const Canvas &canvas, PanelSession &session, PanelViewState &state,
              ImVec2 min, ImVec2 max) {
  const std::uint64_t steady = canvas.frame.steady_ms;

  // A field showing a stored value reloads when the plugin's value changes:
  // once it is first read, and after a save.
  if (session.connection_loaded() &&
      (!state.token_loaded || session.token() != state.token_stored)) {
    state.token_loaded = true;
    state.token_stored = session.token();
    set_buffer(state.token, sizeof(state.token), state.token_stored);
  }
  if (session.settings_loaded() &&
      (!state.pilot_loaded || session.simbrief_pilot_id() != state.pilot_stored)) {
    state.pilot_loaded = true;
    state.pilot_stored = session.simbrief_pilot_id();
    set_buffer(state.pilot_id, sizeof(state.pilot_id), state.pilot_stored);
  }
  // The callsign comes back cleaned, so the field is refilled with what was
  // saved rather than what was typed: "  dal-123 " is stored as DAL 123.
  if (session.settings_loaded() &&
      (!state.own_callsign_loaded ||
       session.own_callsign() != state.own_callsign_stored)) {
    state.own_callsign_loaded = true;
    state.own_callsign_stored = session.own_callsign();
    set_buffer(state.own_callsign, sizeof(state.own_callsign),
               state.own_callsign_stored);
  }

  ImGui::SetCursorScreenPos(min);
  ImGui::BeginChild("settings", ImVec2(max.x - min.x, max.y - min.y),
                    ImGuiChildFlags_None, ImGuiWindowFlags_NoBackground);
  Canvas inner{canvas.face, canvas.p, ImGui::GetWindowDrawList(), canvas.frame};
  const ImVec2 origin = ImGui::GetCursorScreenPos();
  const float scrollbar = ImGui::GetScrollMaxY() > 0.0f ? 14.0f : 0.0f;
  Flow flow{inner, origin.x, ImGui::GetContentRegionAvail().x - scrollbar,
            origin.y};

  // ---- appearance ----
  flow.section(tr("Appearance"));
  flow.begin_setting();
  flow.label(tr("Theme"));
  flow.gap();
  theme_picker(flow, session);
  flow.gap();
  flow.help(tr("Applies to this panel and the HUD, and is remembered for this "
            "aircraft."));
  flow.end_setting();

  flow.begin_setting();
  flow.label(tr("HUD"));
  flow.gap();
  {
    const gui::HudMode mode = session.hud_mode();
    float bx = flow.x + 2.0f;
    for (const auto &[option, label] :
         {std::pair<gui::HudMode, const char *>{gui::HudMode::fixed, "Fixed"},
          std::pair<gui::HudMode, const char *>{gui::HudMode::minimized, "Minimized"}}) {
      const std::string text = tr(label);
      const float width = button_width(inner, text) + 12.0f;
      if (button(inner, option == gui::HudMode::fixed ? "hud_fixed" : "hud_minimized",
                 ImVec2(bx, flow.y), ImVec2(width, kButtonHeight), text,
                 mode == option ? Variant::filled : Variant::outlined,
                 session.settings_loaded()) &&
          mode != option) {
        const gui::HudMode picked = option;
        flow.canvas.later([&session, picked, steady] { session.set_hud_mode(picked, steady); });
      }
      bx += width + 6.0f;
    }
    const std::string reset = tr("Move back to the corner");
    if (button(inner, "hud_reset_position", ImVec2(bx + 10.0f, flow.y),
               ImVec2(button_width(inner, reset) + 12.0f, kButtonHeight), reset,
               Variant::outlined, session.settings_loaded())) {
      flow.canvas.later([&session, steady] { session.reset_hud_position(steady); });
    }
  }
  flow.y += kButtonHeight;
  flow.gap();
  flow.help(tr("Fixed shows the whole HUD all the time. Minimized shows only its bar, and "
            "opens while you point at it and for a while after a controller calls you. "
            "Either way, drag the bar to put the HUD anywhere on the screen."));
  flow.end_setting();

  flow.begin_setting();
  flow.label(tr("Layout"));
  flow.gap();
  {
    const gui::HudLayout layout = session.hud_layout();
    float bx = flow.x + 2.0f;
    for (const auto &[option, label] :
         {std::pair<gui::HudLayout, const char *>{gui::HudLayout::vertical, "Vertical"},
          std::pair<gui::HudLayout, const char *>{gui::HudLayout::horizontal, "Horizontal"}}) {
      const std::string text = tr(label);
      const float width = button_width(inner, text) + 12.0f;
      if (button(inner,
                 option == gui::HudLayout::vertical ? "hud_vertical" : "hud_horizontal",
                 ImVec2(bx, flow.y), ImVec2(width, kButtonHeight), text,
                 layout == option ? Variant::filled : Variant::outlined,
                 session.settings_loaded()) &&
          layout != option) {
        const gui::HudLayout picked = option;
        flow.canvas.later([&session, picked, steady] { session.set_hud_layout(picked, steady); });
      }
      bx += width + 6.0f;
    }
  }
  flow.y += kButtonHeight;
  flow.gap();
  flow.help(tr("Vertical stacks the calls and the menu down the side. Horizontal runs them "
            "across the screen in rows, the way the HUD was laid out before."));
  flow.end_setting();

  flow.begin_setting();
  flow.label(tr("Traffic labels"));
  flow.gap();
  label_mode_picker(inner, session, flow.x + 2.0f, flow.y, session.settings_loaded());
  flow.y += 28.0f;
  flow.gap();
  flow.help(tr("The callsign tags over other aircraft. Hide in cockpit leaves them for the "
            "views from outside, where they are read best, and off draws none."));
  flow.end_setting();

  // ---- calls by button ----
  flow.section(tr("Calls by button"));
  flow.begin_setting();
  calls_settings(flow, session, inner, steady);
  flow.end_setting();

  // ---- speech recognition ----
  flow.section(tr("Speech recognition"));
  speech_settings(flow, session, inner, steady);

  // ---- logbook ----
  flow.section(tr("Logbook"));
  logbook_settings(flow, session, inner, steady);

  // ---- connection ----
  flow.section(tr("Connection"));
  flow.begin_setting();
  flow.label(tr("Console"));
  flow.strong(session.console_url().empty() ? gui::kUnknown
                                            : session.console_url());
  flow.gap();
  flow.help(tr("Where this plugin connects. Fixed here \xE2\x80\x94 change it in "
            "Output/preferences/zoal_atc.cfg if you run your own console."));
  flow.end_setting();

  flow.begin_setting();
  bool reveal = false;
  bool save_token = false;
  // Never gated on a save in flight: saving a token drops the socket on
  // purpose, so this is the request most likely to lose its answer, and
  // locking the field until then would take away the one control that
  // repairs a mistyped credential.
  save_token |= control_row(
      flow, "token", tr("Access token"), state.token, sizeof(state.token),
      {tr("Leave empty if the console is open"), !state.token_revealed, false,
       session.connection_loaded()},
      {{state.token_revealed ? tr("Hide") : tr("Show"), Variant::outlined, true, &reveal},
       {tr("Save token"), Variant::tonal, session.connection_loaded(), &save_token}});
  if (reveal) {
    state.token_revealed = !state.token_revealed;
  }
  if (save_token && session.connection_loaded()) {
    const std::string token = trimmed(state.token);
    canvas.later([&session, token, steady] { session.save_token(token, steady); });
  }
  flow.gap();
  flow.help(tr("Authorises this aircraft with the console. Saving reconnects, so "
            "the status above tells you straight away whether it was "
            "accepted. Unlike everything else here it is stored by the "
            "plugin, not the console \xE2\x80\x94 it has to work while the "
            "console is unreachable, because it is how it becomes reachable. "
            "Save it empty to clear it."));
  flow.error(session.local().error);
  flow.end_setting();

  // ---- callsign ----
  //
  // Group flight mode (x-z7a/zoal-atc#95), for pilots flying together rather
  // than filing a plan for the sake of it. Above the flight plan it belongs
  // to: both are about who this aircraft is, and the mode is what lets the
  // name come from the pilot instead of from SimBrief.
  flow.section(tr("Callsign"));
  flow.begin_setting();
  flow.label(tr("Group flight mode"));
  flow.gap();
  const bool group = session.group_flight();
  if (button(inner, "group_flight", ImVec2(flow.x + 2.0f, flow.y),
             ImVec2(button_width(inner, tr("Off")) + 12.0f, kButtonHeight),
             group ? tr("On") : tr("Off"),
             group ? Variant::filled : Variant::outlined, session.settings_loaded())) {
    flow.canvas.later(
        [&session, group, steady] { session.set_group_flight(!group, steady); });
  }
  flow.y += kButtonHeight;
  flow.gap();
  flow.help(tr("Group flying: ATC calls you the callsign below instead of the one "
            "your simulator reports from your SimBrief plan. Your filed plan, "
            "route and clearances are the same either way."));
  flow.end_setting();

  flow.begin_setting();
  bool save_callsign = false;
  save_callsign |= control_row(
      flow, "own_callsign", tr("Callsign"), state.own_callsign,
      sizeof(state.own_callsign), {tr("For example DAL123"), false, false,
                                   session.settings_loaded()},
      {{tr("Save"), Variant::tonal, session.settings_loaded(), &save_callsign}});
  if (save_callsign && session.settings_loaded()) {
    const std::string callsign = trimmed(state.own_callsign);
    canvas.later(
        [&session, callsign, steady] { session.save_own_callsign(callsign, steady); });
  }
  flow.gap();
  flow.help(tr("Letters, digits and spaces, up to 12; it is saved upper cased. "
            "Used only while group flight mode is on. Save it empty to go back "
            "to the one your simulator reports."));
  flow.error(session.local().error);
  flow.end_setting();

  // ---- flight plan ----
  flow.section(tr("Flight plan"));
  flow.begin_setting();
  bool save_pilot = false;
  save_pilot |= control_row(
      flow, "pilot", tr("SimBrief pilot ID"), state.pilot_id, sizeof(state.pilot_id),
      {tr("Pilot ID"), false, false, session.settings_loaded()},
      {{tr("Save"), Variant::tonal, session.settings_loaded(), &save_pilot}});
  if (save_pilot && session.settings_loaded()) {
    const std::string id = trimmed(state.pilot_id);
    canvas.later([&session, id, steady] { session.save_pilot_id(id, steady); });
  }
  flow.gap();
  flow.help(tr("Remembered for this aircraft, so an import needs no ID. Two pilots "
            "connected to one console each keep their own."));
  flow.end_setting();

  flow.begin_setting();
  flow.label(tr("Imported plan"));
  flow.strong(gui::format_plan_route(session.plan()));
  flow.gap();
  const std::string detail = gui::format_plan_detail(session.plan());
  flow.help(detail.empty() ? tr("No plan imported yet.") : detail);
  flow.gap();
  flow.gap();
  const float iw = button_width(inner, tr("Import now"));
  if (button(inner, "import", ImVec2(flow.x + 2.0f, flow.y),
             ImVec2(iw, kButtonHeight), tr("Import now"), Variant::filled,
             !session.settings().busy())) {
    canvas.later([&session, steady] { session.import_now(steady); });
  }
  flow.y += kButtonHeight;
  flow.error(session.settings().error);
  flow.end_setting(true);

  ImGui::SetCursorScreenPos(origin);
  ImGui::Dummy(ImVec2(1.0f, flow.y - origin.y + 4.0f));
  ImGui::EndChild();
}

} // namespace zoal_atc::ui::panel
