#include "panel/tabs/logbook/flight_table.hpp"
#include "panel/canvas.hpp"
#include "panel/components/bubble.hpp"
#include "panel/components/logbook_words.hpp"
#include "panel/components/tile.hpp"
#include "panel/tabs/logbook/figures.hpp"
#include "panel/tabs/logbook/logbook.hpp"
#include "panel/widgets.hpp"

#include <algorithm>
#include <cmath>

// Every flight of the range, newest first, and one flight opened: its
// figures, its plan and all that was said to and by it.
namespace zoal_atc::ui::panel {
using gui::HudEntry;
using zoal_atc::gui::tr;

constexpr float kFlightRow = 30.0f;

// One flight: its figures, its plan, and all that was said to and by it.
void flight_log(const Canvas &canvas, PanelViewState &state, bool in_lb, ImVec2 min, ImVec2 max) {
  const Palette &p = canvas.p;
  const OpenFlight &open = *state.open_flight;
  const gui::LoggedFlight &f = open.flight;
  float y = min.y;

  const std::string back = std::string("\xE2\x86\x90  ") + tr("All flights");
  const float bw = button_width(canvas, back, 12.0f, 12.0f);
  const bool leave = button(canvas, "flight_back", ImVec2(min.x, y), ImVec2(bw, 28.0f), back,
                            Variant::outlined, true, 12.0f);
  float x = min.x + bw + 14.0f;
  const float tp = canvas.css(16.0f);
  const std::string title = f.callsign.empty() ? route_name(f) : f.callsign + "  " + route_name(f);
  canvas.draw->AddText(canvas.face.semibold, tp, ImVec2(x, centred(y, 28.0f, tp)), p.text,
                       title.c_str());
  x += measure(canvas.face.semibold, tp, title).x + 12.0f;
  const float dp = canvas.css(13.0f);
  canvas.draw->AddText(canvas.face.regular, dp, ImVec2(x, centred(y, 28.0f, dp)), p.text_dim,
                       date_name(f.date).c_str());
  y += 28.0f + kGap;

  const float width = max.x - min.x;
  y += figure_card(canvas, flight_figures(f, in_lb), ImVec2(min.x, y), width) + kTileGap;

  if (open.log && !open.log->plan.empty()) {
    const float height = 36.0f;
    card(canvas, ImVec2(min.x, y), ImVec2(max.x, y + height));
    const std::string label = tr("Filed plan");
    label_text(canvas, ImVec2(min.x + 12.0f, centred(y, height, canvas.css(11.0f))), label,
               p.text_dim);
    const float px = min.x + 12.0f + label_width(canvas, label) + 14.0f;
    canvas.draw->AddText(canvas.face.regular, dp, ImVec2(px, centred(y, height, dp)), p.text,
                         fit(canvas.face.regular, dp, open.log->plan, max.x - 12.0f - px).c_str());
    y += height + kTileGap;
  }

  const ImVec2 lmin(min.x, y);
  card(canvas, lmin, max);
  if (!open.log) {
    nothing_here(canvas, lmin, max, tr("This flight's radio log is no longer kept"),
                 tr("Settings has how many logs are kept."));
  } else if (open.log->lines.empty()) {
    nothing_here(canvas, lmin, max, tr("No radio calls"), tr("Nothing was said on this flight."));
  } else {
    ImGui::SetCursorScreenPos(ImVec2(lmin.x + 12.0f, lmin.y + 10.0f));
    // Its own scroll for each flight.
    ImGui::PushID((f.date + f.out + f.log).c_str());
    ImGui::BeginChild("flight_log", ImVec2(width - 24.0f, max.y - lmin.y - 20.0f),
                      ImGuiChildFlags_None, ImGuiWindowFlags_NoBackground);
    const Canvas inner{canvas.face, canvas.p, ImGui::GetWindowDrawList(), canvas.frame};
    const ImVec2 origin = ImGui::GetCursorScreenPos();
    const float avail = ImGui::GetContentRegionAvail().x;
    const float top = ImGui::GetWindowPos().y;
    const float bottom = top + ImGui::GetWindowHeight();
    float ly = origin.y + 2.0f;
    for (const gui::FlightLogLine &line : open.log->lines) {
      HudEntry entry;
      entry.kind = line.pilot ? "pilot" : "atc";
      entry.text = line.text;
      entry.spoken_by = line.position;
      Bubble b = measure_bubble(inner, entry, line.speaker, std::floor(avail * 0.82f));
      b.speaker = upper(line.speaker);
      b.tag = line.time;
      if (ly + b.height >= top && ly <= bottom) {
        bubble(inner, entry, b, origin.x + 2.0f, origin.x + avail - 8.0f, ly);
      }
      ly += b.height + 10.0f;
    }
    ImGui::SetCursorScreenPos(origin);
    ImGui::Dummy(ImVec2(1.0f, ly - origin.y));
    ImGui::EndChild();
    ImGui::PopID();
  }
  if (leave) {
    state.open_flight.reset();
  }
}

// Every flight of the range, newest first; one whose radio log is kept opens it.
// Returns its height.
float flight_table(const Canvas &canvas, PanelViewState &state, const gui::LogbookStats &stats,
                   ImVec2 min, float width, float at_least) {
  const Palette &p = canvas.p;
  const float height =
      std::max(at_least, 8.0f + kTrafficHead + 4.0f +
                             kFlightRow * static_cast<float>(stats.flights.size()) + 8.0f);
  card(canvas, min, ImVec2(min.x + width, min.y + height));
  const float ix = min.x + 12.0f;
  const float chevron = 18.0f; // at the end of a row that opens
  const float iw = width - 24.0f - chevron;
  struct Column {
    std::string label;
    float at;
    float next;
    bool right; // numbers stand under each other from the right
  };
  // A narrow window leaves out when it left and arrived.
  const bool wide = width >= kHomeOneRow;
  const std::vector<Column> columns =
      wide ? std::vector<Column>{{tr("Date"), 0.0f, 0.115f, false},
                                 {tr("Flight"), 0.115f, 0.21f, false},
                                 {tr("Aircraft"), 0.21f, 0.365f, false},
                                 {tr("Route"), 0.365f, 0.52f, false},
                                 {tr("Block"), 0.65f, 0.715f, true},
                                 {tr("Air"), 0.715f, 0.78f, true},
                                 {tr("Night"), 0.78f, 0.845f, true},
                                 {tr("Ldg"), 0.845f, 0.90f, true},
                                 {tr("Distance"), 0.90f, 1.0f, true},
                                 {tr("Out"), 0.52f, 0.585f, false},
                                 {tr("In"), 0.585f, 0.65f, false}}
           : std::vector<Column>{
                 {tr("Date"), 0.0f, 0.145f, false},      {tr("Flight"), 0.145f, 0.26f, false},
                 {tr("Aircraft"), 0.26f, 0.455f, false}, {tr("Route"), 0.455f, 0.635f, false},
                 {tr("Block"), 0.635f, 0.705f, true},    {tr("Air"), 0.705f, 0.765f, true},
                 {tr("Night"), 0.765f, 0.835f, true},    {tr("Ldg"), 0.835f, 0.885f, true},
                 {tr("Distance"), 0.885f, 1.0f, true}};
  float y = min.y + 8.0f;
  for (const Column &c : columns) {
    const float w = label_width(canvas, c.label, 10.0f);
    const float x = c.right ? ix + c.next * iw - w : ix + c.at * iw;
    label_text(canvas, ImVec2(x, centred(y, kTrafficHead, canvas.css(10.0f))), c.label, p.text_dim,
               10.0f);
  }
  y += kTrafficHead;
  canvas.draw->AddLine(ImVec2(ix, y), ImVec2(ix + iw + chevron, y), p.border, 1.0f);
  y += 4.0f;

  int row_id = 0;
  const float px = canvas.css(13.0f);
  const float top = ImGui::GetWindowPos().y;
  const float bottom = top + ImGui::GetWindowHeight();
  for (const gui::LoggedFlight &f : stats.flights) {
    ++row_id;
    // Only what is on screen is drawn; the rest only takes its height.
    if (y + kFlightRow >= top && y <= bottom) {
      if (f.log_kept && canvas.frame.read_log != nullptr) {
        const ImVec2 rmin(ix - 6.0f, y);
        const ImVec2 size(iw + chevron + 12.0f, kFlightRow);
        ImGui::SetCursorScreenPos(rmin);
        ImGui::PushID(row_id);
        if (ImGui::InvisibleButton("open", size)) {
          canvas.later([&state, flight = f, read = canvas.frame.read_log] {
            state.open_flight = OpenFlight{flight, read(flight)};
          });
        }
        ImGui::PopID();
        const bool hovered = ImGui::IsItemHovered();
        if (hovered) {
          ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
          canvas.draw->AddRectFilled(rmin, ImVec2(rmin.x + size.x, rmin.y + size.y),
                                     faded(p.accent, 0.08f), 8.0f);
        }
        const ImVec2 tip(ix + iw + chevron - 2.0f, y + kFlightRow * 0.5f);
        const ImVec2 points[] = {{tip.x - 4.0f, tip.y - 4.0f}, tip, {tip.x - 4.0f, tip.y + 4.0f}};
        canvas.draw->AddPolyline(points, 3, hovered ? p.accent : p.text_dim, 1.5f);
      }
      std::string aircraft = f.aircraft_type;
      if (!f.registration.empty()) {
        aircraft += (aircraft.empty() ? "" : " \xC2\xB7 ") + f.registration;
      }
      const std::string values[] = {date_name(f.date),
                                    f.callsign,
                                    aircraft,
                                    route_name(f),
                                    gui::format_hours(f.block_minutes),
                                    gui::format_hours(f.air_minutes),
                                    gui::format_hours(f.night_minutes),
                                    std::to_string(f.day_landings + f.night_landings),
                                    gui::format_thousands(f.distance_nm) + " nm",
                                    f.out,
                                    f.in};
      for (std::size_t i = 0; i < columns.size(); ++i) {
        const Column &c = columns[i];
        const bool strong = i == 1 || i == 4;
        // No night flown is said quietly.
        const bool quiet = i == 0 || i == 2 || (i == 6 && f.night_minutes == 0);
        ImFont *font = strong ? canvas.face.semibold : canvas.face.regular;
        const std::string said = fit(font, px, values[i], (c.next - c.at) * iw - 8.0f);
        const float x = c.right ? ix + c.next * iw - measure(font, px, said).x : ix + c.at * iw;
        canvas.draw->AddText(font, px, ImVec2(x, centred(y, kFlightRow, px)),
                             quiet ? p.text_dim : p.text, said.c_str());
      }
    }
    y += kFlightRow;
  }
  return height;
}

} // namespace zoal_atc::ui::panel
