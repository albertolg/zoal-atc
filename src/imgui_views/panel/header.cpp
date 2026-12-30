#include "panel/header.hpp"
#include "panel/canvas.hpp"

#include <algorithm>
#include <cstdint>

// Everything the panel draws above the tab's content: the mast, the tabs
// and the stale banner.
namespace zoal_atc::ui::panel {
using gui::PanelSession;
using zoal_atc::gui::tr;

void status_chip(const Canvas &canvas, ImVec2 max_right, bool ready, const std::string &value,
                 float *out_left) {
  const Palette &p = canvas.p;
  const float px = canvas.css(12.0f);
  const float height = 26.0f;
  const float width = 10.0f + 6.0f + 7.0f + measure(canvas.face.semibold, px, value).x + 12.0f;
  const ImVec2 min(max_right.x - width, centred(max_right.y, kMastHeight, height));
  const ImVec2 max(max_right.x, min.y + height);
  canvas.draw->AddRectFilled(min, max, p.glass_well, height * 0.5f);
  canvas.draw->AddRect(min, max, ready ? p.border : faded(p.warn, 0.4f), height * 0.5f, 1.0f);
  const ImU32 light = ready ? p.active : p.warn;
  const ImVec2 dot(min.x + 10.0f + 3.0f, min.y + height * 0.5f);
  canvas.draw->AddCircleFilled(dot, 6.0f, faded(light, 0.18f));
  canvas.draw->AddCircleFilled(dot, 3.0f, light);
  canvas.draw->AddText(canvas.face.semibold, px,
                       ImVec2(min.x + 10.0f + 6.0f + 7.0f, centred(min.y, height, px)),
                       ready ? p.text_feed : p.warn, value.c_str());
  *out_left = min.x;
}

namespace {

// The chip's words, with the version after them, and the sentence pointing at
// it brings up.
struct UpdateWords {
  const char *chip;
  const char *meaning;
  bool calls; // something the pilot may want to act on, so drawn in the accent
};

UpdateWords update_words(update::UpdateNotice::Kind kind) {
  using Kind = update::UpdateNotice::Kind;
  switch (kind) {
  case Kind::available:
    return {tr("New version "),
            tr("A newer version of the plugin is out. Turn on Settings, Updates to have it "
               "installed for you, or download it from the plugin's releases page."),
            true};
  case Kind::downloading:
    return {tr("Downloading "), tr("The new version is being downloaded in the background."),
            false};
  case Kind::restart:
    return {tr("Restart to use "),
            tr("The new version is installed. X-Plane uses it the next time it starts; this "
               "flight goes on with the version it started with."),
            true};
  case Kind::updated:
    return {tr("Updated to "), tr("The plugin was updated the last time X-Plane ran."), false};
  case Kind::none:
    break;
  }
  return {"", "", false};
}

} // namespace

void update_chip(const Canvas &canvas, ImVec2 max_right, const update::UpdateNotice &notice,
                 float *out_left) {
  *out_left = max_right.x;
  if (notice.kind == update::UpdateNotice::Kind::none) {
    return;
  }
  const Palette &p = canvas.p;
  const UpdateWords words = update_words(notice.kind);
  const std::string value = words.chip + notice.version;
  const float px = canvas.css(12.0f);
  const float height = 26.0f;
  const float width = 12.0f + measure(canvas.face.semibold, px, value).x + 12.0f;
  const ImVec2 min(max_right.x - width, centred(max_right.y, kMastHeight, height));
  const ImVec2 max(max_right.x, min.y + height);
  canvas.draw->AddRectFilled(min, max, words.calls ? p.accent_container : p.glass_well,
                             height * 0.5f);
  if (!words.calls) {
    canvas.draw->AddRect(min, max, p.border, height * 0.5f, 1.0f);
  }
  canvas.draw->AddText(canvas.face.semibold, px, ImVec2(min.x + 12.0f, centred(min.y, height, px)),
                       words.calls ? p.on_accent_container : p.text_dim, value.c_str());
  *out_left = min.x;

  if (!ImGui::IsMouseHoveringRect(min, max)) {
    return;
  }
  // Over whatever is drawn after the mast, under the chip and ending where it
  // does, so it cannot run off the panel's right edge.
  const Canvas over{canvas.face, canvas.p, ImGui::GetForegroundDrawList(), canvas.frame};
  const float pad = 10.0f;
  const float text_width = 300.0f;
  const float text_height = paragraph_height(over, text_width, words.meaning, 13.0f);
  const ImVec2 box_max(max.x, max.y + 6.0f + text_height + pad * 2.0f);
  const ImVec2 box_min(max.x - text_width - pad * 2.0f, max.y + 6.0f);
  over.draw->AddRectFilled(box_min, box_max, p.raised, kRadius);
  over.draw->AddRect(box_min, box_max, p.border_strong, kRadius, 1.0f);
  paragraph(over, ImVec2(box_min.x + pad, box_min.y + pad), text_width, words.meaning, p.text,
            13.0f);
}

// The round handle the HUD uses, so the two read as one instrument.
bool round_button(const Canvas &canvas, const char *id, ImVec2 centre, float diameter, Icon which,
                  ImU32 colour) {
  const ImVec2 min(centre.x - diameter * 0.5f, centre.y - diameter * 0.5f);
  ImGui::SetCursorScreenPos(min);
  const bool pressed = ImGui::InvisibleButton(id, ImVec2(diameter, diameter));
  const bool hovered = ImGui::IsItemHovered();
  if (hovered) {
    ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
    canvas.draw->AddCircleFilled(centre, diameter * 0.5f, faded(colour, 0.16f));
  }
  canvas.draw->AddCircle(centre, diameter * 0.5f, canvas.p.border_strong, 0, 1.0f);
  const float size = diameter * 0.5f;
  icon(canvas.draw, which, ImVec2(centre.x - size * 0.5f, centre.y - size * 0.5f), size, colour);
  return pressed;
}

void mast(const Canvas &canvas, PanelSession &session, ImVec2 min, float width,
          PanelViewResult &result) {
  const Palette &p = canvas.p;
  // The close handle, then the console's verdict, from the right.
  const float right = min.x + width;
  const float close_d = 30.0f;
  if (round_button(canvas, "close", ImVec2(right - close_d * 0.5f, min.y + kMastHeight * 0.5f),
                   close_d, Icon::close, p.text_dim)) {
    result.close = true;
  }
  float chip_left = 0.0f;
  status_chip(canvas, ImVec2(right - close_d - 10.0f, min.y), session.reachable(),
              tr("Console ") + gui::describe_link(session.link()), &chip_left);
  float update_left = 0.0f;
  update_chip(canvas, ImVec2(chip_left - 8.0f, min.y), canvas.frame.update, &update_left);

  const float eyebrow_px = 11.0f;
  const float title_px = 20.0f;
  const float eyebrow_box = eyebrow_px * 1.4f;
  const float title_box = title_px * 1.2f;
  const float top = centred(min.y, kMastHeight, eyebrow_box + 1.0f + title_box);
  label_text(canvas, ImVec2(min.x + 4.0f, centred(top, eyebrow_box, canvas.css(eyebrow_px))),
             "zoal-atc " + canvas.frame.version, p.text_dim);
  const float ty = top + eyebrow_box + 1.0f;
  // A bezel caption, not a landing page's headline.
  tracked_text(canvas.draw, canvas.face, canvas.face.bold, canvas.css(title_px),
               ImVec2(min.x + 4.0f, centred(ty, title_box, canvas.css(title_px))), p.text,
               tr("Radio Panel"), -0.01f);
}
void tabs(const Canvas &canvas, PanelViewState &state, ImVec2 min) {
  const Palette &p = canvas.p;
  const char *labels[] = {tr("Home"), tr("Traffic"), tr("Logbook"), tr("Settings")};
  constexpr int kTabs = 4;
  const float px = canvas.css(13.0f);
  float width = 3.0f * 2.0f + 2.0f * (kTabs - 1);
  float widths[kTabs];
  for (int i = 0; i < kTabs; ++i) {
    widths[i] = measure(canvas.face.semibold, px, labels[i]).x + 32.0f;
    width += widths[i];
  }
  const ImVec2 max(min.x + width, min.y + kTabsHeight);
  canvas.draw->AddRectFilled(min, max, p.glass_well, kTabsHeight * 0.5f);
  canvas.draw->AddRect(min, max, p.border, kTabsHeight * 0.5f, 1.0f);
  float x = min.x + 4.0f;
  for (int i = 0; i < kTabs; ++i) {
    const ImVec2 bmin(x, min.y + 4.0f);
    const ImVec2 bsize(widths[i], kTabsHeight - 8.0f);
    const ImVec2 bmax(bmin.x + bsize.x, bmin.y + bsize.y);
    ImGui::SetCursorScreenPos(bmin);
    ImGui::PushID(i);
    if (ImGui::InvisibleButton("tab", bsize)) {
      state.tab = i;
      state.open_flight.reset(); // the tab again is the way back
    }
    const bool hovered = ImGui::IsItemHovered();
    ImGui::PopID();
    const bool selected = state.tab == i;
    ImU32 fg = p.text_dim;
    if (selected) {
      canvas.draw->AddRectFilled(bmin, bmax, p.accent_container, bsize.y * 0.5f);
      fg = p.on_accent_container;
    } else if (hovered) {
      ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
      canvas.draw->AddRectFilled(bmin, bmax, faded(p.accent, 0.08f), bsize.y * 0.5f);
      fg = p.text;
    }
    const float tw = measure(canvas.face.semibold, px, labels[i]).x;
    canvas.draw->AddText(canvas.face.semibold, px,
                         ImVec2(bmin.x + (bsize.x - tw) * 0.5f, centred(bmin.y, bsize.y, px)), fg,
                         labels[i]);
    x += widths[i] + 2.0f;
  }
}
// --- the stale banner: a caution annunciator -------------------------------------------

float banner_height() { return 13.0f * 1.4f + 14.0f; }

void banner(const Canvas &canvas, ImVec2 min, float width, const std::string &message) {
  const Palette &p = canvas.p;
  const ImVec2 max(min.x + width, min.y + banner_height());
  canvas.draw->AddRectFilled(min, max, p.warn_surface, kRadius);
  canvas.draw->AddRect(min, max, faded(p.warn, 0.4f), kRadius, 1.0f);
  const float icon_size = 14.0f;
  icon(canvas.draw, Icon::warn, ImVec2(min.x + 10.0f, centred(min.y, max.y - min.y, icon_size)),
       icon_size, p.warn);
  tracked_text(
      canvas.draw, canvas.face, canvas.face.semibold, canvas.css(13.0f),
      ImVec2(min.x + 10.0f + icon_size + 8.0f, centred(min.y, max.y - min.y, canvas.css(13.0f))),
      p.warn, message, 0.02f);
}

} // namespace zoal_atc::ui::panel
