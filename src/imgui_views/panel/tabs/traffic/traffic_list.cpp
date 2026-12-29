#include "panel/tabs/traffic/traffic_list.hpp"
#include "panel/tabs/traffic/tracking_card.hpp"
#include "panel/tabs/traffic/traffic.hpp"

#include <algorithm> // std::max

// The Traffic tab's list: its column headings, every aircraft under them,
// and what to say when there are none.
namespace zoal_atc::ui::panel {
using gui::HudEntry;
using gui::HudTheme;
using gui::HudTone;
using gui::PanelSession;
using zoal_atc::gui::tr;

void traffic_list(const Canvas &canvas, const gui::TrafficPanel *traffic,
                  ImVec2 min, ImVec2 max) {
  const Palette &p = canvas.p;
  const ImVec2 lmin = min;
  const ImVec2 lmax = max;

  canvas.draw->AddRectFilled(lmin, lmax, p.glass_card, kRadiusLg);
  canvas.draw->AddRect(lmin, lmax, p.border, kRadiusLg, 1.0f);
  const float ix = lmin.x + 12.0f;
  const float iw = lmax.x - lmin.x - 24.0f;

  // Columns as fractions of the row: the callsign gets the most.
  struct Column {
    const char *label;
    float at;
  };
  const Column columns[] = {{tr("Callsign"), 0.0f},  {tr("Type"), 0.19f},
                            {tr("Dist"), 0.36f},     {tr("Brg"), 0.46f},
                            {tr("Alt"), 0.55f},      {tr("Rel"), 0.67f},
                            {tr("GS"), 0.77f},       {tr("VS"), 0.87f}};
  float hy = lmin.y + 8.0f;
  for (const Column &c : columns) {
    label_text(canvas, ImVec2(ix + 18.0f * (c.at == 0.0f ? 1.0f : 0.0f) + c.at * iw,
                          centred(hy, kTrafficHead, canvas.css(10.0f))),
               c.label, p.text_dim, 10.0f);
  }
  hy += kTrafficHead;
  canvas.draw->AddLine(ImVec2(ix, hy), ImVec2(ix + iw, hy), p.border, 1.0f);
  hy += 2.0f;

  if (traffic->rows.empty()) {
    const std::string title =
        traffic->total == 0 ? tr("No traffic nearby") : tr("Nothing matches this filter");
    const float px = canvas.css(15.0f);
    const float tw = measure(canvas.face.semibold, px, title).x;
    const float cy = hy + std::max(20.0f, (lmax.y - hy) * 0.35f);
    canvas.draw->AddText(canvas.face.semibold, px, ImVec2(ix + (iw - tw) * 0.5f, cy), p.text, title.c_str());
    const std::string hint = tr("Aircraft the console sends appear here, nearest first.");
    const float hw = measure(canvas.face.regular, canvas.css(13.0f), hint).x;
    canvas.draw->AddText(canvas.face.regular, canvas.css(13.0f),
                         ImVec2(ix + (iw - hw) * 0.5f, cy + 24.0f), p.text_dim, hint.c_str());
    return;
  }

  ImGui::SetCursorScreenPos(ImVec2(ix, hy));
  ImGui::BeginChild("traffic_rows", ImVec2(iw, std::max(20.0f, lmax.y - 8.0f - hy)),
                    ImGuiChildFlags_None, ImGuiWindowFlags_NoBackground);
  ImDrawList *draw = ImGui::GetWindowDrawList();
  const ImVec2 origin = ImGui::GetCursorScreenPos();
  const float rw = ImGui::GetContentRegionAvail().x;
  const float px = canvas.css(14.0f);
  float ry = origin.y;
  for (const gui::TrafficPanelRow &row : traffic->rows) {
    const ImVec2 rmin(origin.x, ry);
    const ImVec2 rmax(origin.x + rw, ry + kTrafficRow);
    ImGui::SetCursorScreenPos(rmin);
    ImGui::PushID(row.id.c_str());
    const bool pressed = ImGui::InvisibleButton("row", ImVec2(rw, kTrafficRow));
    const bool hovered = ImGui::IsItemHovered();
    const bool twice = hovered && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left);
    ImGui::PopID();
    if (hovered) {
      ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
    }
    // A tap tracks (again: untracks); a double tap follows.
    if (twice) {
      run_track(canvas, row.id);
      run_follow(canvas, row.id);
    } else if (pressed) {
      run_track(canvas, row.tracked ? std::string() : row.id);
    }
    if (row.tracked) {
      draw->AddRectFilled(rmin, rmax, p.accent_container, 8.0f);
    } else if (hovered) {
      draw->AddRectFilled(rmin, rmax, faded(p.accent, 0.08f), 8.0f);
    }
    if (row.followed) {
      draw->AddRect(rmin, rmax, p.accent, 8.0f, 1.5f);
    }
    const ImU32 fg = row.tracked ? p.on_accent_container : p.text;
    const ImU32 dim = row.tracked ? faded(p.on_accent_container, 0.75f) : p.text_dim;
    const float ty = centred(ry, kTrafficRow, px);
    draw->AddCircleFilled(ImVec2(origin.x + 8.0f, ry + kTrafficRow * 0.5f), 3.5f,
                          kind_colour(p, row.pilot));
    struct Value {
      const std::string *text;
      float at;
      float next;
      ImU32 colour;
      ImFont *font;
    };
    const Value values[] = {
        {&row.callsign, 0.0f, 0.19f, fg, canvas.face.semibold},
        {&row.type, 0.19f, 0.36f, dim, canvas.face.regular},
        {&row.distance, 0.36f, 0.46f, fg, canvas.face.regular},
        {&row.bearing, 0.46f, 0.55f, fg, canvas.face.regular},
        {&row.altitude, 0.55f, 0.67f, fg, canvas.face.regular},
        {&row.relative, 0.67f, 0.77f, dim, canvas.face.regular},
        {&row.speed, 0.77f, 0.87f, fg, canvas.face.regular},
        {&row.vertical, 0.87f, 1.0f, row.tracked ? fg : trend_colour(p, row.trend),
         canvas.face.regular},
    };
    for (const Value &v : values) {
      const float lead = v.at == 0.0f ? 18.0f : 0.0f;
      const float vx = origin.x + lead + v.at * rw;
      const float room = (v.next - v.at) * rw - lead - 8.0f;
      draw->AddText(v.font, px, ImVec2(vx, ty), v.colour,
                    fit(v.font, px, *v.text, room).c_str());
    }
    ry += kTrafficRow + 2.0f;
  }
  ImGui::SetCursorScreenPos(origin);
  ImGui::Dummy(ImVec2(1.0f, ry - origin.y));
  ImGui::EndChild();
}

} // namespace zoal_atc::ui::panel
