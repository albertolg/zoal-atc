#include "hud/bar.hpp"

#include "hud/menu_panel.hpp"
#include "zoal_atc/gui/i18n.hpp"

#include <algorithm>
#include <string>
#include <tuple>

namespace zoal_atc::ui::hud {

using gui::HudSession;
using gui::tr;

namespace {

// The bar is a column: the flight number, the radio's annunciators and the
// handle that opens the menu, one above the other.
constexpr float kBarPadX = 12.0f;
constexpr float kBarPadY = 8.0f;
constexpr float kBarRowGap = 4.0f;
constexpr float kTitleRow = 18.0f;
constexpr float kRadioRow = 14.0f;
constexpr float kRadioGap = 8.0f;
constexpr float kLed = 8.0f;
constexpr float kTitlePx = 13.0f;
constexpr float kWarnPx = 11.0f;
// CSS letter-spacing on the small uppercase labels, in em.
constexpr float kTitleTracking = 0.04f;
constexpr float kWarnTracking = 0.06f;

std::string title_of(const HudSession &session) {
  return session.callsign().empty() ? "zoal-atc" : session.callsign();
}

// The LED, which says whether the console can be reached, and the flight
// number after it, from `x` and centred on `mid`.
void led_and_title(const Canvas &c, bool reachable, const std::string &title, float x, float mid) {
  const Palette &p = c.p;
  const unsigned led = reachable ? p.active : p.warn;
  c.draw->AddCircleFilled(ImVec2(x + kLed * 0.5f, mid), kLed * 1.1f, rgba(led, 0.25f));
  c.draw->AddCircleFilled(ImVec2(x + kLed * 0.5f, mid), kLed * 0.5f, rgba(led));
  x += kLed + 8.0f;
  tracked_text(c, c.face.bold, c.css(kTitlePx), ImVec2(x, mid - c.css(kTitlePx) * 0.5f),
               rgba(p.text), title, kTitleTracking);
}

// The radio's annunciators, as a COM radio shows them (x-z7a/atc#1143): RX
// while a voice is on the channel the pilot transmits on, TX while the
// microphone is open. Dim when out. Each takes `step` from `x`; returns where
// the next thing in the row starts.
float annunciators(const Canvas &c, const HudSession &session, float x, float mid, float step) {
  const Palette &p = c.p;
  for (const auto &[label, lit, ink] :
       {std::tuple<const char *, bool, unsigned>{"RX", session.receiving(), p.active},
        std::tuple<const char *, bool, unsigned>{"TX", session.transmitting(), p.danger}}) {
    tracked_text(c, c.face.bold, c.css(kWarnPx), ImVec2(x, mid - c.css(kWarnPx) * 0.5f),
                 lit ? rgba(ink) : rgba(p.text_dim, 0.45f), label, kWarnTracking);
    x += step;
  }
  return x;
}

float annunciator_width(const Canvas &c) {
  return tracked_width(c, c.face.bold, c.css(kWarnPx), "RX", kWarnTracking);
}

void warning(const Canvas &c, const std::string &warn, float x, float mid) {
  tracked_text(c, c.face.bold, c.css(kWarnPx), ImVec2(x, mid - c.css(kWarnPx) * 0.5f),
               rgba(c.p.warn), warn, kWarnTracking);
}

// What the HUD is dragged by: held, the window follows the mouse. A press
// that does not move is no drag.
void drag_area(const Canvas &c, ImVec2 min, ImVec2 size) {
  bool hovered = false;
  hit("drag", min, size, &hovered);
  c.state.dragging = ImGui::IsItemActive();
  if (hovered || c.state.dragging) {
    ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeAll);
  }
}

// The round handle that opens and shuts the menu.
void menu_handle(const Canvas &c, HudSession &session, ImVec2 min, bool open) {
  const Palette &p = c.p;
  bool hovered = false;
  if (hit("handle", min, ImVec2(kHandle, kHandle), &hovered)) {
    session.toggle_menu();
  }
  const ImVec2 centre(min.x + kHandle * 0.5f, min.y + kHandle * 0.5f);
  if (hovered || open) {
    c.draw->AddCircleFilled(centre, kHandle * 0.5f, rgba(p.accent, 0.16f));
  }
  c.draw->AddCircle(centre, kHandle * 0.5f, edge(p), 0, 1.0f);
  const float size = 14.0f;
  icon(c.draw, open ? Icon::close : Icon::menu,
       ImVec2(centre.x - size * 0.5f, centre.y - size * 0.5f), size, rgba(p.accent));
}

// The bar as a column, as narrow as its widest row, with the menu under it.
// The flight number stays on the bar with the menu open: it is what the pilot
// reads to know whose calls the buttons make.
Bar draw_bar_vertical(const Canvas &c, HudSession &session, float right, float top, float *widest) {
  ImFont *bold = c.face.bold;
  const bool open = session.menu().open();
  const bool reachable = session.reachable();
  const std::string title = title_of(session);
  const std::string warn = tr("CONSOLE UNREACHABLE");
  const bool show_warn = !open && !reachable;
  const float annunciator = annunciator_width(c);
  const float title_w = tracked_width(c, bold, c.css(kTitlePx), title, kTitleTracking);
  const float led_row_w = kLed + 8.0f + title_w;
  const float radio_w = annunciator * 2.0f + kRadioGap;
  const float warn_w =
      show_warn ? tracked_width(c, bold, c.css(kWarnPx), warn, kWarnTracking) : 0.0f;
  const float inner_w = std::max({led_row_w, radio_w, warn_w, kHandle});
  const float bar_width = inner_w + kBarPadX * 2.0f;
  float bar_height = kBarPadY + kTitleRow + kBarRowGap + kRadioRow;
  if (show_warn) {
    bar_height += kBarRowGap + kRadioRow;
  }
  bar_height += kBarRowGap + kHandle + kBarPadY;

  const ImVec2 bar_min(right - bar_width, top);
  const ImVec2 bar_max(right, top + bar_height);
  glass_panel(c, bar_min, bar_max, kBarRadius);
  const float centre_x = bar_min.x + bar_width * 0.5f;
  float row_y = top + kBarPadY;

  led_and_title(c, reachable, title, centre_x - led_row_w * 0.5f, row_y + kTitleRow * 0.5f);
  row_y += kTitleRow + kBarRowGap;
  annunciators(c, session, centre_x - radio_w * 0.5f, row_y + kRadioRow * 0.5f,
               annunciator + kRadioGap);
  row_y += kRadioRow + kBarRowGap;
  if (show_warn) {
    warning(c, warn, centre_x - warn_w * 0.5f, row_y + kRadioRow * 0.5f);
    row_y += kRadioRow + kBarRowGap;
  }
  // The bar above its handle is what the HUD is dragged by.
  const ImVec2 handle_min(centre_x - kHandle * 0.5f, row_y);
  drag_area(c, bar_min, ImVec2(bar_width, std::max(1.0f, handle_min.y - bar_min.y)));
  menu_handle(c, session, handle_min, open);

  const MenuPanel panel = draw_menu_panel(c, session, right, bar_max.y + kGap, true);
  *widest = std::max({*widest, bar_width, panel.width});
  return Bar{open ? panel.bottom : bar_max.y, bar_width};
}

// The bar as a row across the screen, with the menu beside it, so opening the
// menu never changes the height of anything under it.
Bar draw_bar_horizontal(const Canvas &c, HudSession &session, float right, float top,
                        float *widest) {
  ImFont *bold = c.face.bold;
  const bool open = session.menu().open();
  const bool reachable = session.reachable();
  const std::string title = title_of(session);
  const std::string warn = tr("CONSOLE UNREACHABLE");
  const bool show_warn = !open && !reachable;
  const float title_w = tracked_width(c, bold, c.css(kTitlePx), title, kTitleTracking);
  const float warn_w =
      show_warn ? tracked_width(c, bold, c.css(kWarnPx), warn, kWarnTracking) : 0.0f;
  const float annunciator = annunciator_width(c);
  float bar_width = 11.0f + kLed + 8.0f + kHandle + 3.0f;
  bar_width += title_w + 8.0f;
  bar_width += (annunciator + 6.0f) * 2.0f + 2.0f;
  if (show_warn) {
    bar_width += warn_w + 8.0f;
  }

  const ImVec2 bar_min(right - bar_width, top);
  const ImVec2 bar_max(right, top + kBarHeight);
  glass_panel(c, bar_min, bar_max, kBarRadius);
  const float mid = top + kBarHeight * 0.5f;
  float x = bar_min.x + 11.0f;
  led_and_title(c, reachable, title, x, mid);
  x += kLed + 8.0f + title_w + 8.0f;
  x = annunciators(c, session, x, mid, annunciator + 6.0f) + 2.0f;
  if (show_warn) {
    warning(c, warn, x, mid);
    x += warn_w + 8.0f;
  }
  // The bar, all but its handle, is what the HUD is dragged by.
  drag_area(c, bar_min, ImVec2(std::max(1.0f, x - bar_min.x), kBarHeight));
  menu_handle(c, session, ImVec2(x, mid - kHandle * 0.5f), open);

  // In the same row as the bar, to its left.
  const MenuPanel panel = draw_menu_panel(c, session, bar_min.x - kGap, top, false);
  const float row_width = open ? bar_width + kGap + panel.width : bar_width;
  *widest = std::max(*widest, row_width);
  return Bar{bar_max.y, row_width};
}

} // namespace

Bar draw_bar(const Canvas &c, HudSession &session, float right, float top, float *widest) {
  if (session.layout() == gui::HudLayout::horizontal) {
    return draw_bar_horizontal(c, session, right, top, widest);
  }
  return draw_bar_vertical(c, session, right, top, widest);
}

} // namespace zoal_atc::ui::hud
