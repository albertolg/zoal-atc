#include "panel/ui.hpp"
#include "panel/chrome.hpp"

#include <algorithm>
#include <cstdint>

// The panel's frame: the mast, the tabs, the stale banner, and the traffic
// label mode both the Traffic tab and Settings offer.
namespace zoal_atc::ui::panel {
using gui::HudEntry;
using gui::HudTheme;
using gui::HudTone;
using gui::PanelSession;
using zoal_atc::gui::tr;

void status_chip(const Ui &ui, ImVec2 max_right, bool ready,
                 const std::string &value, float *out_left) {
  const Palette &p = ui.p;
  const float px = ui.css(12.0f);
  const float height = 26.0f;
  const float width =
      10.0f + 6.0f + 7.0f + measure(ui.face.semibold, px, value).x + 12.0f;
  const ImVec2 min(max_right.x - width, centred(max_right.y, kMastHeight, height));
  const ImVec2 max(max_right.x, min.y + height);
  ui.draw->AddRectFilled(min, max, p.glass_well, height * 0.5f);
  ui.draw->AddRect(min, max, ready ? p.border : faded(p.warn, 0.4f),
                   height * 0.5f, 1.0f);
  const ImU32 light = ready ? p.active : p.warn;
  const ImVec2 dot(min.x + 10.0f + 3.0f, min.y + height * 0.5f);
  ui.draw->AddCircleFilled(dot, 6.0f, faded(light, 0.18f));
  ui.draw->AddCircleFilled(dot, 3.0f, light);
  ui.draw->AddText(ui.face.semibold, px,
                   ImVec2(min.x + 10.0f + 6.0f + 7.0f, centred(min.y, height, px)),
                   ready ? p.text_feed : p.warn, value.c_str());
  *out_left = min.x;
}

// The round handle the HUD uses, so the two read as one instrument.
bool round_button(const Ui &ui, const char *id, ImVec2 centre, float diameter,
                  Icon which, ImU32 colour) {
  const ImVec2 min(centre.x - diameter * 0.5f, centre.y - diameter * 0.5f);
  ImGui::SetCursorScreenPos(min);
  const bool pressed = ImGui::InvisibleButton(id, ImVec2(diameter, diameter));
  const bool hovered = ImGui::IsItemHovered();
  if (hovered) {
    ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
    ui.draw->AddCircleFilled(centre, diameter * 0.5f, faded(colour, 0.16f));
  }
  ui.draw->AddCircle(centre, diameter * 0.5f, ui.p.border_strong, 0, 1.0f);
  const float size = diameter * 0.5f;
  icon(ui.draw, which, ImVec2(centre.x - size * 0.5f, centre.y - size * 0.5f),
       size, colour);
  return pressed;
}

void mast(const Ui &ui, PanelSession &session, ImVec2 min, float width,
          PanelViewResult &result) {
  const Palette &p = ui.p;
  // The close handle, then the console's verdict, from the right.
  const float right = min.x + width;
  const float close_d = 30.0f;
  if (round_button(ui, "close", ImVec2(right - close_d * 0.5f, min.y + kMastHeight * 0.5f),
                   close_d, Icon::close, p.text_dim)) {
    result.close = true;
  }
  float chip_left = 0.0f;
  status_chip(ui, ImVec2(right - close_d - 10.0f, min.y), session.reachable(),
              tr("Console ") + gui::describe_link(session.link()), &chip_left);

  const float eyebrow_px = 11.0f;
  const float title_px = 20.0f;
  const float eyebrow_box = eyebrow_px * 1.4f;
  const float title_box = title_px * 1.2f;
  const float top = centred(min.y, kMastHeight, eyebrow_box + 1.0f + title_box);
  label_text(ui, ImVec2(min.x + 4.0f, centred(top, eyebrow_box, ui.css(eyebrow_px))),
             "zoal-atc " + ui.frame.version, p.text_dim);
  const float ty = top + eyebrow_box + 1.0f;
  // A bezel caption, not a landing page's headline.
  tracked_text(ui.draw, ui.face, ui.face.bold, ui.css(title_px),
               ImVec2(min.x + 4.0f, centred(ty, title_box, ui.css(title_px))),
               p.text, tr("Radio Panel"), -0.01f);
}
void tabs(const Ui &ui, PanelViewState &state, ImVec2 min) {
  const Palette &p = ui.p;
  const char *labels[] = {tr("Home"), tr("Traffic"), tr("Logbook"), tr("Settings")};
  constexpr int kTabs = 4;
  const float px = ui.css(13.0f);
  float width = 3.0f * 2.0f + 2.0f * (kTabs - 1);
  float widths[kTabs];
  for (int i = 0; i < kTabs; ++i) {
    widths[i] = measure(ui.face.semibold, px, labels[i]).x + 32.0f;
    width += widths[i];
  }
  const ImVec2 max(min.x + width, min.y + kTabsHeight);
  ui.draw->AddRectFilled(min, max, p.glass_well, kTabsHeight * 0.5f);
  ui.draw->AddRect(min, max, p.border, kTabsHeight * 0.5f, 1.0f);
  float x = min.x + 4.0f;
  for (int i = 0; i < kTabs; ++i) {
    const ImVec2 bmin(x, min.y + 4.0f);
    const ImVec2 bsize(widths[i], kTabsHeight - 8.0f);
    const ImVec2 bmax(bmin.x + bsize.x, bmin.y + bsize.y);
    ImGui::SetCursorScreenPos(bmin);
    ImGui::PushID(i);
    if (ImGui::InvisibleButton("tab", bsize)) {
      state.tab = i;
      state.open_flight.reset();  // the tab again is the way back
    }
    const bool hovered = ImGui::IsItemHovered();
    ImGui::PopID();
    const bool selected = state.tab == i;
    ImU32 fg = p.text_dim;
    if (selected) {
      ui.draw->AddRectFilled(bmin, bmax, p.accent_container, bsize.y * 0.5f);
      fg = p.on_accent_container;
    } else if (hovered) {
      ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
      ui.draw->AddRectFilled(bmin, bmax, faded(p.accent, 0.08f), bsize.y * 0.5f);
      fg = p.text;
    }
    const float tw = measure(ui.face.semibold, px, labels[i]).x;
    ui.draw->AddText(ui.face.semibold, px,
                     ImVec2(bmin.x + (bsize.x - tw) * 0.5f, centred(bmin.y, bsize.y, px)),
                     fg, labels[i]);
    x += widths[i] + 2.0f;
  }
}
// --- the stale banner: a caution annunciator -------------------------------------------

float banner_height() { return 13.0f * 1.4f + 14.0f; }

void banner(const Ui &ui, ImVec2 min, float width, const std::string &message) {
  const Palette &p = ui.p;
  const ImVec2 max(min.x + width, min.y + banner_height());
  ui.draw->AddRectFilled(min, max, p.warn_surface, kRadius);
  ui.draw->AddRect(min, max, faded(p.warn, 0.4f), kRadius, 1.0f);
  const float icon_size = 14.0f;
  icon(ui.draw, Icon::warn, ImVec2(min.x + 10.0f, centred(min.y, max.y - min.y, icon_size)),
       icon_size, p.warn);
  tracked_text(ui.draw, ui.face, ui.face.semibold, ui.css(13.0f),
               ImVec2(min.x + 10.0f + icon_size + 8.0f,
                      centred(min.y, max.y - min.y, ui.css(13.0f))),
               p.warn, message, 0.02f);
}
// When the tags over the aircraft are drawn, as the Traffic tab and Settings
// both offer it. Returns the width taken, so a row can place beside it.
float label_mode_picker(const Ui &ui, PanelSession &session, float left, float y,
                        bool ready) {
  const gui::LabelMode modes[] = {gui::LabelMode::all, gui::LabelMode::no_cockpit,
                                  gui::LabelMode::off};
  const gui::LabelMode chosen = session.label_mode();
  const int selected = static_cast<int>(
      std::find(std::begin(modes), std::end(modes), chosen) - std::begin(modes));
  const std::vector<std::string> labels{tr("All views"), tr("Hide in cockpit"), tr("Off")};
  float width = 0.0f;
  const int picked = segmented_at(ui, "label_mode", left, y, labels, selected, &width);
  if (modes[picked] != chosen && ready) {
    const gui::LabelMode mode = modes[picked];
    const std::uint64_t steady = ui.frame.steady_ms;
    ui.later([&session, mode, steady] { session.set_label_mode(mode, steady); });
  }
  return width;
}

} // namespace zoal_atc::ui::panel
