#include "panel/canvas.hpp"
#include "panel/tabs/settings/settings_index.hpp"
#include "panel/theme.hpp"

#include <algorithm>
#include <cstdint>

// The themes, as cards each showing the colours it would wear.
//
// The one setting too wide for a control against the right edge of a row, and
// so laid out on its own: the label above, the cards across the pane, the help
// under them.
namespace zoal_atc::ui::panel {
using gui::HudEntry;
using gui::HudTheme;
using gui::HudTone;
using gui::PanelSession;
using zoal_atc::gui::tr;

namespace {

struct ThemeOption {
  HudTheme theme;
  const char *name;
  const char *description;
  unsigned bg, text, accent, active;
};

constexpr ThemeOption kThemes[] = {
    {HudTheme::graphite, "Graphite", "Warm dark glass. The default.", 0x19191b,
     0xefebe5, 0xefb45c, 0xa9d39f},
    {HudTheme::daylight, "Daylight", "Light glass for a bright cockpit.",
     0xf2eee7, 0x27231e, 0xa35d08, 0x3b7738},
    {HudTheme::night, "Night", "Dim and low-glare, for flying in the dark.",
     0x0e0c0b, 0xc8b8a7, 0xcc8748, 0x8cab81},
};

} // namespace

void draw_theme(Flow &flow, PanelSession &session, PanelViewState &) {
  const Canvas &canvas = flow.canvas;
  const Palette &p = canvas.p;

  // The label, where a row's would be.
  flow.y += 10.0f;
  const float label_px = canvas.css(11.0f);
  label_text(canvas, ImVec2(flow.x + 2.0f, centred(flow.y, kButtonHeight, label_px)),
             tr("Theme"), p.text_dim);
  flow.y += kButtonHeight + 6.0f;

  const float gap = 8.0f;
  const float avail = std::min(flow.width, 780.0f);
  int columns = std::clamp(static_cast<int>((avail + gap) / (180.0f + gap)), 1, 3);
  const float card_w =
      (avail - gap * static_cast<float>(columns - 1)) / static_cast<float>(columns);
  // The text column beside the swatch, and the description wrapped into it:
  // every card as tall as the one with the most to say.
  const float text_x = 12.0f + 47.0f + 10.0f;
  const float text_w = card_w - text_x - 12.0f;
  const float desc_px = canvas.css(12.0f);
  const float desc_line = 12.0f * 1.35f;
  std::size_t most_lines = 1;
  for (const ThemeOption &option : kThemes) {
    most_lines = std::max(
        most_lines,
        wrap_lines(canvas.face.regular, desc_px, tr(option.description), text_w).size());
  }
  const float block =
      14.0f * 1.4f + 2.0f + desc_line * static_cast<float>(most_lines);
  const float card_h = std::max(58.0f, block + 20.0f);
  const std::uint64_t steady = canvas.frame.steady_ms;

  int index = 0;
  for (const ThemeOption &option : kThemes) {
    const int col = index % columns;
    const int row = index / columns;
    const ImVec2 min(flow.x + static_cast<float>(col) * (card_w + gap),
                     flow.y + static_cast<float>(row) * (card_h + gap));
    const ImVec2 max(min.x + card_w, min.y + card_h);
    ImGui::SetCursorScreenPos(min);
    ImGui::PushID(index);
    const bool pressed = ImGui::InvisibleButton("theme", ImVec2(card_w, card_h));
    const bool hovered = ImGui::IsItemHovered();
    ImGui::PopID();
    const bool selected = session.theme() == option.theme;
    if (pressed && !selected) {
      const HudTheme theme = option.theme;
      canvas.later([&session, theme, steady] { session.pick_theme(theme, steady); });
    }
    if (hovered) {
      ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
    }
    canvas.draw->AddRectFilled(min, max, p.glass_card, kRadiusLg);
    if (selected) {
      canvas.draw->AddRect(min, max, p.accent, kRadiusLg, 2.0f);
    } else {
      canvas.draw->AddRect(min, max, hovered ? p.border_strong : p.border, kRadiusLg,
                           1.0f);
    }

    // The swatch shows the theme's own colours, whatever is being worn.
    const ImVec2 smin(min.x + 12.0f, centred(min.y, card_h, 21.0f));
    const ImVec2 smax(smin.x + 47.0f, smin.y + 21.0f);
    canvas.draw->AddRectFilled(smin, smax, rgba(option.bg), 10.5f);
    canvas.draw->AddRect(smin, smax, IM_COL32(128, 128, 128, 77), 10.5f, 1.0f);
    const unsigned dots[] = {option.text, option.accent, option.active};
    for (int d = 0; d < 3; ++d) {
      canvas.draw->AddCircleFilled(
          ImVec2(smin.x + 7.0f + 4.5f + static_cast<float>(d) * 12.0f,
                 smin.y + 10.5f),
          4.5f, rgba(dots[d]));
    }

    const float tx = min.x + text_x;
    const float name_px = canvas.css(14.0f);
    const float top = centred(min.y, card_h, block);
    canvas.draw->AddText(canvas.face.semibold, name_px,
                         ImVec2(tx, centred(top, 14.0f * 1.4f, name_px)), p.text,
                         tr(option.name));
    float dy = top + 14.0f * 1.4f + 2.0f;
    for (const std::string &line :
         wrap_lines(canvas.face.regular, desc_px, tr(option.description), text_w)) {
      canvas.draw->AddText(canvas.face.regular, desc_px,
                           ImVec2(tx, centred(dy, desc_line, desc_px)), p.text_dim,
                           line.c_str());
      dy += desc_line;
    }
    ++index;
  }
  const int rows = (index + columns - 1) / columns;
  flow.y += static_cast<float>(rows) * card_h + static_cast<float>(rows - 1) * gap;

  // The help, and the rule that closes the section's row.
  flow.y += 6.0f;
  flow.y += paragraph(canvas, ImVec2(flow.x + 2.0f, flow.y),
                      std::min(flow.width - 4.0f, 680.0f),
                      tr("Applies to this panel and the HUD, and is remembered "
                         "for this aircraft."),
                      p.text_dim);
  flow.y += 10.0f;
  if (!flow.last) {
    canvas.draw->AddLine(ImVec2(flow.x + 2.0f, flow.y),
                         ImVec2(flow.x + flow.width - 2.0f, flow.y), p.border, 1.0f);
    flow.y += 1.0f;
  }
}

} // namespace zoal_atc::ui::panel