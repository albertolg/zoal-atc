#include "panel/canvas.hpp"
#include "panel/tabs/traffic/tracking_card.hpp"
#include "panel/tabs/traffic/traffic.hpp"
#include "panel/widgets.hpp"

#include <algorithm>
#include <cmath>

// The tracked aircraft, live: its readouts, the camera's controls, and the
// dot that says whether it is a person or the console's AI.
namespace zoal_atc::ui::panel {
using gui::HudEntry;
using gui::HudTheme;
using gui::HudTone;
using gui::PanelSession;
using zoal_atc::gui::tr;

ImU32 trend_colour(const Palette &p, int trend) {
  return trend > 0 ? p.active : (trend < 0 ? p.warn : p.text_dim);
}

// A person or the console's AI: the dot before every callsign.
ImU32 kind_colour(const Palette &p, bool pilot) { return pilot ? p.active : p.accent; }

// The tracked aircraft, live, with the camera's controls.
float tracking_card(const Canvas &canvas, const gui::TrafficPanel &traffic,
                    const gui::TrafficPanelRow &row, ImVec2 min, float width) {
  const Palette &p = canvas.p;
  const float height = 104.0f;
  const ImVec2 max(min.x + width, min.y + height);
  canvas.draw->AddRectFilled(min, max, p.glass_card, kRadiusLg);
  canvas.draw->AddRect(min, max, row.followed ? p.accent : p.border_strong, kRadiusLg,
                       row.followed ? 2.0f : 1.0f);

  const float x = min.x + 14.0f;
  float y = min.y + 10.0f;
  const std::string eyebrow = row.followed ? tr("Following") : tr("Tracking");
  label_text(canvas, ImVec2(x, centred(y, 16.0f, canvas.css(11.0f))), eyebrow,
             row.followed ? p.accent : p.text_dim);
  const std::string kind = row.pilot ? tr("Pilot") : tr("AI");
  const float ew = label_width(canvas, eyebrow);
  canvas.draw->AddCircleFilled(ImVec2(x + ew + 12.0f, y + 8.0f), 3.5f, kind_colour(p, row.pilot));
  label_text(canvas, ImVec2(x + ew + 20.0f, centred(y, 16.0f, canvas.css(11.0f))), kind,
             kind_colour(p, row.pilot));
  y += 18.0f;

  const float name_px = canvas.css(22.0f);
  canvas.draw->AddText(canvas.face.bold, name_px, ImVec2(x, centred(y, 28.0f, name_px)), p.text,
                       row.callsign.c_str());
  const float name_w = measure(canvas.face.bold, name_px, row.callsign).x;
  const float type_px = canvas.css(14.0f);
  canvas.draw->AddText(canvas.face.regular, type_px,
                       ImVec2(x + name_w + 10.0f, centred(y, 28.0f, type_px)), p.text_dim,
                   row.type.c_str());
  y += 32.0f;

  // The readouts, label over value, as the Home tiles have them.
  struct Cell {
    const char *label;
    std::string value;
    ImU32 colour;
  };
  const Cell cells[] = {
      {tr("Distance"), row.distance, p.text},
      {tr("Bearing"), row.bearing, p.text},
      {tr("Altitude"), row.altitude, p.text},
      {tr("Relative"), row.relative.empty() ? std::string(gui::kUnknown) : row.relative, p.text},
      {tr("Speed"), row.speed, p.text},
      {tr("Vertical"), row.vertical.empty() ? std::string(gui::kUnknown) : row.vertical,
       trend_colour(p, row.trend)},
  };
  // Buttons on the right; the readouts get what is left.
  const std::string follow_label = row.followed ? tr("Stop following") : tr("Follow");
  const float fw = button_width(canvas, follow_label, 13.0f, 14.0f);
  const float uw = button_width(canvas, tr("Untrack"), 13.0f, 14.0f);
  const float bh = 30.0f;
  const float right = max.x - 12.0f;
  if (button(canvas, "traffic_follow", ImVec2(right - fw, min.y + 12.0f), ImVec2(fw, bh),
             follow_label, row.followed ? Variant::outlined : Variant::filled,
             canvas.frame.traffic_actions != nullptr, 13.0f)) {
    run_follow(canvas, row.followed ? std::string() : row.id);
  }
  if (button(canvas, "traffic_untrack", ImVec2(right - fw - 8.0f - uw, min.y + 12.0f),
             ImVec2(uw, bh), tr("Untrack"), Variant::text,
             canvas.frame.traffic_actions != nullptr, 13.0f)) {
    run_track(canvas, "");
    if (row.followed) {
      run_follow(canvas, "");
    }
  }
  float cells_right = right;
  if (row.followed) {
    // The camera: nearer, farther, and round the aircraft.
    const char *labels[] = {"\xE2\x88\x92", "+", "\xE2\x97\x80", "\xE2\x96\xB6"};
    const char *ids[] = {"chase_closer", "chase_farther", "orbit_left", "orbit_right"};
    const float sw = bh;
    float bx = right - 4.0f * sw - 3.0f * 6.0f;
    cells_right = bx - 12.0f;
    const float by = max.y - 12.0f - bh;
    const std::string chase =
        std::to_string(static_cast<long long>(std::lround(traffic.chase_distance_m))) + " m";
    const float cw = measure(canvas.face.semibold, canvas.css(12.0f), chase).x;
    canvas.draw->AddText(canvas.face.semibold, canvas.css(12.0f),
                         ImVec2(bx - 8.0f - cw, centred(by, bh, canvas.css(12.0f))), p.text_dim,
                     chase.c_str());
    cells_right -= cw + 8.0f;
    for (int i = 0; i < 4; ++i) {
      if (button(canvas, ids[i], ImVec2(bx, by), ImVec2(sw, bh), labels[i], Variant::outlined,
                 true, 13.0f)) {
        const TrafficActions *actions = canvas.frame.traffic_actions;
        if (actions != nullptr) {
          if (i < 2 && actions->zoom) {
            const double factor = i == 0 ? 1.0 / 1.25 : 1.25;
            canvas.later([actions, factor] { actions->zoom(factor); });
          } else if (i >= 2 && actions->orbit) {
            const double degrees = i == 2 ? -30.0 : 30.0;
            canvas.later([actions, degrees] { actions->orbit(degrees); });
          }
        }
      }
      bx += sw + 6.0f;
    }
  }
  const float cell_w = (cells_right - x) / 6.0f;
  for (int i = 0; i < 6; ++i) {
    const float cx = x + static_cast<float>(i) * cell_w;
    label_text(canvas, ImVec2(cx, centred(y, 14.0f, canvas.css(10.0f))), cells[i].label, p.text_dim,
               10.0f);
    const float vpx = canvas.css(15.0f);
    canvas.draw->AddText(canvas.face.semibold, vpx, ImVec2(cx, centred(y + 15.0f, 20.0f, vpx)),
                         cells[i].colour,
                     fit(canvas.face.semibold, vpx, cells[i].value, cell_w - 8.0f).c_str());
  }
  return height;
}

} // namespace zoal_atc::ui::panel
