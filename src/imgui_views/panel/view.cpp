#include "panel/view.hpp"

#include "panel/header.hpp"
#include "panel/tabs/home/home.hpp"
#include "panel/tabs/logbook/logbook.hpp"
#include "panel/tabs/settings/settings.hpp"
#include "panel/tabs/traffic/traffic.hpp"
#include "panel/theme.hpp"
#include "panel/canvas.hpp"

#include "imgui.h"

namespace zoal_atc::ui {

// The panel's own layer -- its palette, its frame and its four tabs -- under the
// names it draws with, so this file reads as the panel does.
using namespace panel;

void setup_panel_style() {
  ImGuiStyle &style = ImGui::GetStyle();
  style.ItemSpacing = ImVec2(0.0f, 0.0f);
  style.WindowPadding = ImVec2(0.0f, 0.0f);
  style.WindowBorderSize = 0.0f;
  style.ChildBorderSize = 0.0f;
  style.ScrollbarSize = 8.0f;
  style.ScrollbarRounding = 4.0f;
  style.ScrollbarPadding = 1.0f;
  style.DisabledAlpha = 0.5f;
  ImGuiIO &io = ImGui::GetIO();
  // A window inside a sim: no ini file, no nav highlight on mouse use.
  io.ConfigWindowsMoveFromTitleBarOnly = true;
}

PanelViewResult draw_panel(PanelSession &session, PanelViewState &state,
                           const Typeface &face, const PanelFrame &frame) {
  PanelViewResult result;
  const Palette &p = palette(session.theme());
  ImGuiIO &io = ImGui::GetIO();
  const ImVec2 display = io.DisplaySize;

  ImGuiStyle &style = ImGui::GetStyle();
  style.Colors[ImGuiCol_ScrollbarBg] = ImVec4(0, 0, 0, 0);
  style.Colors[ImGuiCol_ScrollbarGrab] = ImGui::ColorConvertU32ToFloat4(p.border_strong);
  style.Colors[ImGuiCol_ScrollbarGrabHovered] =
      ImGui::ColorConvertU32ToFloat4(faded(p.text_dim, 0.5f));
  style.Colors[ImGuiCol_ScrollbarGrabActive] =
      ImGui::ColorConvertU32ToFloat4(faded(p.text_dim, 0.7f));

  ImGui::SetNextWindowPos(ImVec2(0.0f, 0.0f));
  ImGui::SetNextWindowSize(display);
  ImGui::Begin("zoal-atc panel", nullptr,
               ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoBackground |
                   ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings |
                   ImGuiWindowFlags_NoScrollWithMouse |
                   ImGuiWindowFlags_NoBringToFrontOnFocus);
  ImDrawList *draw = ImGui::GetWindowDrawList();
  const Canvas canvas{face, p, draw, frame};

  // The glass: mostly opaque, so text reads over a bright sky, but not a wall.
  draw->AddRectFilled(ImVec2(0.0f, 0.0f), display, p.glass, kWindowRadius);
  draw->AddRect(ImVec2(0.0f, 0.0f), display, p.border_strong, kWindowRadius, 1.0f);

  const float width = display.x - kPadX * 2.0f;
  float y = kPadTop;
  mast(canvas, session, ImVec2(kPadX, y), width, result);
  y += kMastHeight + kGap;

  tabs(canvas, state, ImVec2(kPadX, y));
  y += kTabsHeight + kGap;

  const std::string stale = session.freshness_message(frame.wall_ms);
  if (!stale.empty()) {
    banner(canvas, ImVec2(kPadX, y), width, stale);
    y += banner_height() + kGap;
  }

  const ImVec2 content_min(kPadX, y);
  const ImVec2 content_max(display.x - kPadX, display.y - kPadBottom);
  if (state.tab == kHomeTab) {
    home(canvas, session, state, content_min, content_max);
  } else if (state.tab == kTrafficTab) {
    traffic_tab(canvas, session, state, content_min, content_max);
  } else if (state.tab == kLogbookTab) {
    logbook_tab(canvas, session, state, content_min, content_max);
  } else {
    settings(canvas, session, state, content_min, content_max);
  }

  // The whole panel is its grip: a press on anything that is not a control --
  // a field, a button, a tab, a scrollbar -- moves the window.
  if (ImGui::IsMouseClicked(ImGuiMouseButton_Left) && !ImGui::IsAnyItemHovered() &&
      !ImGui::IsAnyItemActive()) {
    state.moving = true;
    result.drag_started = true;
  }
  if (state.moving && !ImGui::IsMouseDown(ImGuiMouseButton_Left)) {
    state.moving = false;
  }
  result.dragging = state.moving;
  if (state.moving) {
    ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeAll);
  }

  ImGui::End();
  return result;
}

} // namespace zoal_atc::ui