#include "hud/typing_line.hpp"

#include "zoal_atc/gui/hud_layout.hpp"
#include "zoal_atc/gui/i18n.hpp"

#include <algorithm>

namespace zoal_atc::ui::hud {

using gui::tr;

namespace {

constexpr float kTypeHeight = 28.0f;

} // namespace

float typing_line(const Canvas &c, float right, float y, float bar_width, float *widest,
                  bool clear) {
  const Palette &p = c.p;
  const float most = widest_row();
  const float width = std::clamp(std::max(c.state.strip_width, bar_width), 240.0f, most);
  y += kGap;
  const ImVec2 min(right - width, y);
  const ImVec2 max(right, y + kTypeHeight);
  glass_panel(c, min, max, kTypeHeight * 0.5f);

  const float px = c.css(kActionPx + 1.0f);
  ImGui::PushFont(c.face.regular, px);
  ImGui::PushStyleColor(ImGuiCol_FrameBg, IM_COL32(0, 0, 0, 0));
  ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, IM_COL32(0, 0, 0, 0));
  ImGui::PushStyleColor(ImGuiCol_FrameBgActive, IM_COL32(0, 0, 0, 0));
  ImGui::PushStyleColor(ImGuiCol_Text, rgba(p.text));
  ImGui::PushStyleColor(ImGuiCol_TextDisabled, rgba(p.text_dim));
  ImGui::PushStyleColor(ImGuiCol_InputTextCursor, rgba(p.accent));
  ImGui::PushStyleColor(ImGuiCol_TextSelectedBg, rgba(p.accent, 0.35f));
  ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(0.0f, (kTypeHeight - px) * 0.5f));
  ImGui::SetCursorScreenPos(ImVec2(min.x + 14.0f, min.y));
  ImGui::SetNextItemWidth(width - 28.0f);
  if (ImGui::InputTextWithHint("##hud_typed", tr("Type a call, Enter to send"), c.state.typed,
                               sizeof(c.state.typed), ImGuiInputTextFlags_EnterReturnsTrue) &&
      clear) {
    // Over a voice the line is kept, to be sent once RX goes out
    // (x-z7a/atc#1143).
    c.state.pressed_text = c.state.typed;
    c.state.typed[0] = '\0';
  }
  c.state.typing_active = ImGui::IsItemActive();
  ImGui::PopStyleVar();
  ImGui::PopStyleColor(7);
  ImGui::PopFont();
  *widest = std::max(*widest, width);
  return y + kTypeHeight;
}

} // namespace zoal_atc::ui::hud
