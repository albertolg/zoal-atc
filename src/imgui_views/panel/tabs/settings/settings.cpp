#include "panel/canvas.hpp"
#include "panel/tabs/settings/settings.hpp"

#include "panel/tabs/settings/settings_index.hpp"
#include "panel/tabs/settings/settings_rows.hpp"
#include "panel/theme.hpp"
#include "zoal_atc/gui/i18n.hpp"

#include <algorithm>
#include <cstdint>
#include <string>
#include <vector>

// The Settings tab: a sidebar of sections and a search over them, and the
// settings of the chosen one on the right.
//
// Typing in the search narrows the pane to what matches, grouped under the
// section each setting belongs to, so a pilot can see where a setting lives
// without going to look for it. Clearing the field puts the chosen section
// back.
namespace zoal_atc::ui::panel {
using gui::HudEntry;
using gui::HudTheme;
using gui::HudTone;
using gui::PanelSession;
using zoal_atc::gui::tr;

namespace {

// The sidebar's width, in boxels. Fixed rather than collapsing to icons: the
// panel is 760px at its narrowest, which leaves the pane 536px, and a rail of
// icons for nine sections would be a legend to learn.
constexpr float kSidebarWidth = 180.0f;
constexpr float kSidebarGap = 16.0f;
constexpr float kSectionRow = 32.0f;

// One entry of the sidebar. Returns whether it was pressed.
bool sidebar_entry(const Canvas &canvas, const Section &section, bool selected,
                   bool dimmed, ImVec2 min, ImVec2 max) {
  const Palette &p = canvas.p;
  ImGui::SetCursorScreenPos(min);
  ImGui::PushID(section.title);
  const bool pressed =
      ImGui::InvisibleButton("section", ImVec2(max.x - min.x, max.y - min.y)) &&
      !dimmed;
  const bool hovered = ImGui::IsItemHovered() && !dimmed;
  ImGui::PopID();
  if (hovered) {
    ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
  }
  if (selected) {
    canvas.draw->AddRectFilled(min, max, p.accent_container, kRadius);
  } else if (hovered) {
    canvas.draw->AddRectFilled(min, max, faded(p.accent, 0.08f), kRadius);
  }
  const float px = canvas.css(13.0f);
  canvas.draw->AddText(canvas.face.semibold, px,
                       ImVec2(min.x + 12.0f, centred(min.y, max.y - min.y, px)),
                       selected ? p.on_accent_container
                                : (dimmed ? faded(p.text_dim, 0.45f) : p.text_dim),
                       fit(canvas.face.semibold, px, tr(section.title),
                           max.x - min.x - 20.0f)
                           .c_str());
  return pressed;
}

// One setting the pane is about to draw, and the section it belongs under.
struct Visible {
  const Section *section;
  const Setting *setting;
};

} // namespace

void settings(const Canvas &canvas, PanelSession &session, PanelViewState &state,
              ImVec2 min, ImVec2 max) {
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

  const std::vector<Section> &sections = settings_sections();
  const int chosen = std::clamp(state.settings_section, 0,
                                static_cast<int>(sections.size()) - 1);

  // What the pane is going to draw, decided before any of it is: the search
  // narrows the list, and the last row's rule depends on knowing how many
  // there are. Recomputed after a section is chosen, so the pane draws the
  // section on the frame the pilot picked it rather than the frame before.
  auto gather = [&sections, chosen](const std::string &query) {
    const bool searching = !query.empty();
    std::vector<Visible> found;
    for (std::size_t i = 0; i < sections.size(); ++i) {
      const Section &section = sections[i];
      if (!searching && static_cast<int>(i) != chosen) {
        continue;
      }
      for (const Setting &setting : section.settings) {
        if (setting_matches(setting, section, query)) {
          found.push_back(Visible{&section, &setting});
        }
      }
    }
    return found;
  };
  std::vector<Visible> visible = gather(state.settings_search);
  bool searching = state.settings_search[0] != '\0';

  // ---- the sidebar ----
  const ImVec2 side_min(min.x, min.y);
  const ImVec2 side_max(min.x + kSidebarWidth, max.y);
  ImGui::SetCursorScreenPos(side_min);
  field(canvas, "settings_search", side_min,
        ImVec2(kSidebarWidth, kInputHeight), state.settings_search,
        sizeof(state.settings_search), {tr("Search settings"), false, false, true});

  float sy = side_min.y + kInputHeight + 8.0f;
  if (searching) {
    // What the search found, so a pilot knows whether to keep typing.
    const float px = canvas.css(11.0f);
    const std::string count = std::to_string(visible.size()) +
                              (visible.size() == 1 ? tr(" setting") : tr(" settings"));
    canvas.draw->AddText(canvas.face.regular, px,
                         ImVec2(side_min.x + 12.0f, centred(sy, 22.0f, px)),
                         canvas.p.text_dim, count.c_str());
    sy += 26.0f;
  }
  for (std::size_t i = 0; i < sections.size(); ++i) {
    const Section &section = sections[i];
    if (sidebar_entry(canvas, section, !searching && static_cast<int>(i) == chosen,
                      searching && !section_matches(section, state.settings_search),
                      ImVec2(side_min.x, sy), ImVec2(side_max.x, sy + kSectionRow))) {
      state.settings_section = static_cast<int>(i);
      // Choosing a section leaves the search behind: the pilot has said where
      // they want to be, and the results are no longer what they asked for.
      set_buffer(state.settings_search, sizeof(state.settings_search), "");
      visible = gather(state.settings_search);
      searching = false;
      break;
    }
    sy += kSectionRow + 2.0f;
  }

  // ---- the pane ----
  ImGui::SetCursorScreenPos(ImVec2(side_max.x + kSidebarGap, min.y));
  ImGui::BeginChild("settings_pane",
                    ImVec2(max.x - side_max.x - kSidebarGap, max.y - min.y),
                    ImGuiChildFlags_None, ImGuiWindowFlags_NoBackground);
  Canvas inner{canvas.face, canvas.p, ImGui::GetWindowDrawList(), canvas.frame};
  const ImVec2 origin = ImGui::GetCursorScreenPos();
  const float scrollbar = ImGui::GetScrollMaxY() > 0.0f ? 14.0f : 0.0f;
  Flow flow{inner, origin.x, ImGui::GetContentRegionAvail().x - scrollbar, origin.y};

  const float heading_px = canvas.css(18.0f);
  const std::string heading =
      searching
          ? tr("Results")
          : tr(sections[static_cast<std::size_t>(
                   std::clamp(state.settings_section, 0,
                              static_cast<int>(sections.size()) - 1))]
                   .title);
  canvas.draw->AddText(canvas.face.bold, heading_px,
                       ImVec2(flow.x, centred(flow.y, 28.0f, heading_px)),
                       canvas.p.text, heading.c_str());
  flow.y += 32.0f;

  // The section each result belongs under, so a search's results say where the
  // setting lives without the pilot having to go and look.
  const Section *under = nullptr;
  for (std::size_t i = 0; i < visible.size(); ++i) {
    const Visible &what = visible[i];
    if (searching && what.section != under) {
      under = what.section;
      flow.y += 6.0f;
      label_text(canvas, ImVec2(flow.x + 2.0f, centred(flow.y, 20.0f, canvas.css(11.0f))),
                 tr(under->title), canvas.p.accent, 11.0f, 0.08f, canvas.face.bold);
      flow.y += 22.0f;
    }
    flow.last = i + 1 == visible.size();
    what.setting->draw(flow, session, state);
  }

  if (visible.empty()) {
    const float px = canvas.css(15.0f);
    canvas.draw->AddText(canvas.face.semibold, px, ImVec2(flow.x + 2.0f, flow.y + 12.0f),
                         canvas.p.text, tr("Nothing matches"));
    paragraph(canvas, ImVec2(flow.x + 2.0f, flow.y + 36.0f),
              std::min(flow.width - 4.0f, 680.0f),
              tr("Try a word for what you want to change, such as voice, hud or "
                 "logbook."),
              canvas.p.text_dim);
  }

  ImGui::SetCursorScreenPos(origin);
  ImGui::Dummy(ImVec2(1.0f, flow.y - origin.y + 4.0f));
  ImGui::EndChild();
}

} // namespace zoal_atc::ui::panel