#include "panel/canvas.hpp"
#include "panel/tabs/home/comm_log.hpp"
#include "panel/components/bubble.hpp"
#include "panel/widgets.hpp"
#include "zoal_atc/gui/hud_model.hpp"

#include <algorithm>
#include <cmath>

// The radio log: every transmission as a bubble, following the newest
// unless the pilot has scrolled up to read something.
namespace zoal_atc::ui::panel {
using gui::HudEntry;
using gui::HudTheme;
using gui::HudTone;
using gui::PanelSession;
using zoal_atc::gui::tr;

void comm_log(const Canvas &canvas, PanelSession &session, PanelViewState &state,
              ImVec2 min, ImVec2 size) {
  const Palette &p = canvas.p;
  const auto &all_entries = session.comm();
  // "Only me and ATC": drop the party line, the other aircraft's calls and the
  // replies addressed to them.
  std::vector<HudEntry> own_entries;
  if (session.radio_own_only()) {
    for (const HudEntry &entry : all_entries) {
      if (!entry.overheard) {
        own_entries.push_back(entry);
      }
    }
  }
  const auto &entries = session.radio_own_only() ? own_entries : all_entries;

  // New lines: follow them if the pilot is at the bottom, count them if not.
  bool follow = false;
  if (session.comm_revision() != state.comm_revision) {
    if (state.stick) {
      follow = true;
      state.pending_below = 0;
    } else if (entries.size() > state.comm_count) {
      state.pending_below += static_cast<int>(entries.size() - state.comm_count);
    } else {
      state.pending_below += 1;
    }
    state.comm_revision = session.comm_revision();
    state.comm_count = entries.size();
  }
  if (session.radio_own_only() != state.own_only_drawn) {
    // The list changed under the reader: show the newest again.
    state.own_only_drawn = session.radio_own_only();
    state.comm_count = entries.size();
    state.pending_below = 0;
    state.stick = true;
    follow = true;
  }
  if (state.jump) {
    state.jump = false;
    state.stick = true;
    state.pending_below = 0;
    follow = true;
  }

  ImGui::SetCursorScreenPos(min);
  ImGui::BeginChild("log", size, ImGuiChildFlags_None,
                    ImGuiWindowFlags_NoBackground);
  ImDrawList *draw = ImGui::GetWindowDrawList();
  Canvas inner{canvas.face, canvas.p, draw, canvas.frame};

  const ImVec2 origin = ImGui::GetCursorScreenPos();
  const float width = ImGui::GetContentRegionAvail().x;
  if (entries.empty()) {
    // An empty radio says what fills it, rather than nothing at all.
    const std::string first = tr("No transmissions yet");
    const std::string second =
        tr("Hold push-to-talk, or type a transmission below.");
    const float fp = canvas.css(15.0f);
    const float sp = canvas.css(13.0f);
    const float cy = origin.y + size.y * 0.5f - 22.0f;
    const float fw = measure(canvas.face.semibold, fp, first).x;
    const float sw = measure(canvas.face.regular, sp, second).x;
    draw->AddText(canvas.face.semibold, fp,
                  ImVec2(origin.x + (width - fw) * 0.5f, cy), p.text_feed,
                  first.c_str());
    draw->AddText(canvas.face.regular, sp,
                  ImVec2(origin.x + (width - sw) * 0.5f, cy + 24.0f),
                  p.text_dim, second.c_str());
    ImGui::Dummy(ImVec2(width, 1.0f));
  } else {
    const float max_width = std::floor(width * 0.82f);
    float y = origin.y + 2.0f;
    const float left = origin.x + 2.0f;
    const float right = origin.x + width - 2.0f;
    for (const HudEntry &entry : entries) {
      const Bubble b = measure_bubble(inner, entry, session.callsign(), max_width);
      // Only what is on screen is drawn; the rest only takes its height.
      const float top = ImGui::GetWindowPos().y;
      const float bottom = top + ImGui::GetWindowHeight();
      if (y + b.height >= top && y <= bottom) {
        bubble(inner, entry, b, left, right, y);
      }
      y += b.height + 10.0f;
    }
    ImGui::SetCursorScreenPos(origin);
    ImGui::Dummy(ImVec2(width, y - origin.y - 10.0f + 2.0f));
  }

  const float scroll = ImGui::GetScrollY();
  const float max_scroll = ImGui::GetScrollMaxY();
  if (follow) {
    ImGui::SetScrollHereY(1.0f);
  } else if (ImGui::IsWindowHovered() || ImGui::IsWindowFocused()) {
    state.stick = max_scroll - scroll <= kStickSlack;
    if (state.stick) {
      state.pending_below = 0;
    }
  }
  ImGui::EndChild();

  // Reading back through the log must not mean missing the call that just
  // came in.
  if (state.pending_below > 0) {
    const std::string label = state.pending_below == 1
                                  ? tr("1 new transmission")
                                  : std::to_string(state.pending_below) +
                                        tr(" new transmissions");
    const float bw = button_width(canvas, label, 13.0f, 14.0f) + 18.0f;
    const ImVec2 bmin(min.x + size.x - 12.0f - bw, min.y + size.y - 10.0f - 30.0f);
    canvas.draw->AddRectFilled(ImVec2(bmin.x, bmin.y + 2.0f),
                               ImVec2(bmin.x + bw, bmin.y + 32.0f), p.shadow, 15.0f);
    if (button(canvas, "jump", bmin, ImVec2(bw, 30.0f), label + "    ",
               Variant::filled, true, 13.0f)) {
      state.jump = true;
    }
    icon(canvas.draw, Icon::arrow_down,
         ImVec2(bmin.x + bw - 14.0f - 12.0f, bmin.y + 9.0f), 12.0f, p.on_accent);
  }
}

} // namespace zoal_atc::ui::panel
