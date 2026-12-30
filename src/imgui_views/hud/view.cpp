#include "hud/view.hpp"

#include "hud/bar.hpp"
#include "hud/call_strip.hpp"
#include "hud/canvas.hpp"
#include "hud/plan_notice.hpp"
#include "hud/transcript.hpp"
#include "hud/typing_line.hpp"

#include "imgui.h"

// The radio HUD's drawing, with no X-Plane in it: src/xplane/hud_window.cpp
// draws it in the sim, and tools/panel_preview draws it off-screen so a change
// to the HUD can be looked at without starting the sim. This file is the
// frame; each part it stacks under the bar has a file of its own.

namespace zoal_atc::ui {

namespace {

using hud::Canvas;
using hud::kPad;

// Ends the frame begun by draw_hud, recording how big it was and whether the
// mouse is over it. The window is exactly as big as the HUD, so a mouse
// anywhere in it is over the HUD.
void finish(HudViewState &state, float widest, float y) {
  const ImGuiIO &io = ImGui::GetIO();
  state.hovered = ImGui::IsMousePosValid() && io.MousePos.x >= 0.0f && io.MousePos.y >= 0.0f &&
                  io.MousePos.x < io.DisplaySize.x && io.MousePos.y < io.DisplaySize.y;
  ImGui::End();
  ImGui::PopStyleVar(2);

  state.content_width = widest + kPad * 2.0f;
  state.content_height = y + 4.0f;
}

} // namespace

void draw_hud(gui::HudSession &session, HudViewState &state, const Typeface &face,
              const HudFrame &frame) {
  ImGuiIO &io = ImGui::GetIO();
  ImGui::SetNextWindowPos(ImVec2(0.0f, 0.0f));
  ImGui::SetNextWindowSize(io.DisplaySize);
  ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
  ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
  ImGui::Begin("zoal-atc HUD", nullptr,
               ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoBackground |
                   ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings |
                   ImGuiWindowFlags_NoScrollWithMouse | ImGuiWindowFlags_NoFocusOnAppearing |
                   ImGuiWindowFlags_NoBringToFrontOnFocus);
  const Canvas c{face, hud_style::palette(session.theme()), ImGui::GetWindowDrawList(), state};
  state.typing_active = false;

  // Everything hangs from the window's right edge, so the HUD hugs the
  // screen's corner and grows leftward.
  const float right = io.DisplaySize.x - kPad;
  float widest = 0.0f;

  // The bar, and the menu it opens.
  const hud::Bar bar = hud::draw_bar(c, session, right, kPad, &widest);
  float y = bar.bottom;

  // The flight plan the console just filed.
  y = hud::plan_notice(c, session, right, y, &widest);

  // A minimized HUD at rest is its bar and nothing under it.
  if (!frame.collapsed) {
    // A line to type a call in, as wide as the strip under it.
    if (session.shows_typing()) {
      y = hud::typing_line(c, right, y, bar.row_width, &widest, session.may_key_up());
    }
    // The calls a pilot can make by pressing a button.
    y = hud::call_strip(c, session, right, y, &widest);
    y = hud::transcript(c, session, right, y, frame.wall_ms, &widest);
  }
  finish(state, widest, y);
}

} // namespace zoal_atc::ui
