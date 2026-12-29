#include "panel/canvas.hpp"
#include "panel/components/charts.hpp"
#include "panel/components/logbook_words.hpp"
#include "panel/widgets.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>

// The pieces the Logbook's charts are built from, and Home's sparkline: a
// column, the busiest bar, a gridline step, a title and a tooltip.
namespace zoal_atc::ui::panel {
using gui::HudEntry;
using gui::HudTheme;
using gui::HudTone;
using gui::PanelSession;
using zoal_atc::gui::tr;

constexpr int kTopShares = 5;

// A column from the baseline, its top corners eased.
void column(ImDrawList *draw, float x, float width, float base, float height, ImU32 colour) {
  if (height <= 0.0f) {
    return;
  }
  draw->AddRectFilled(ImVec2(x, base - height), ImVec2(x + width, base), colour,
                      std::min({4.0f, width * 0.5f, height}), ImDrawFlags_RoundCornersTop);
}

std::uint64_t most_minutes(const std::vector<gui::FlightBar> &bars) {
  std::uint64_t most = 0;
  for (const gui::FlightBar &bar : bars) {
    most = std::max(most, bar.minutes);
  }
  return most;
}
// A round number of minutes between gridlines, for three of them at most.
std::uint64_t grid_step(std::uint64_t most) {
  for (const std::uint64_t hours : {1, 2, 5, 10, 20, 50, 100, 200, 500, 1000}) {
    if (most <= hours * 60 * 3) {
      return hours * 60;
    }
  }
  return (most / 180 + 1) * 60;
}

std::string bar_name(const gui::FlightBar &bar) {
  if (bar.month == 0) {
    return std::to_string(bar.year);
  }
  return bar.day == 0 ? month_name(bar.month) + " " + std::to_string(bar.year)
                      : std::to_string(bar.day) + " " + month_name(bar.month);
}

std::string bar_tick(const gui::FlightBar &bar) {
  return bar.month == 0 || bar.day != 0 ? bar_name(bar) : month_name(bar.month);
}

void chart_title(const Canvas &canvas, ImVec2 min, const std::string &title) {
  label_text(canvas, ImVec2(min.x + 12.0f, centred(min.y + 9.0f, 16.0f, canvas.css(11.0f))), title,
             canvas.p.text_dim);
}

// What a mark stands for, above it.
void tooltip(const Canvas &canvas, ImVec2 at, float left, float right, const std::string &value,
             const std::string &detail) {
  const float vp = canvas.css(14.0f);
  const float dp = canvas.css(12.0f);
  const float width = std::max(measure(canvas.face.semibold, vp, value).x,
                               measure(canvas.face.regular, dp, detail).x) + 20.0f;
  const float height = 44.0f;
  const float x = std::clamp(at.x - width * 0.5f, left, std::max(left, right - width));
  const ImVec2 min(x, at.y - height - 6.0f);
  const ImVec2 max(x + width, at.y - 6.0f);
  ImDrawList *draw = ImGui::GetForegroundDrawList();
  draw->AddRectFilled(min, max, canvas.p.raised, 8.0f);
  draw->AddRect(min, max, canvas.p.border_strong, 8.0f, 1.0f);
  draw->AddText(canvas.face.semibold, vp, ImVec2(min.x + 10.0f, centred(min.y + 5.0f, 18.0f, vp)),
                canvas.p.text, value.c_str());
  draw->AddText(canvas.face.regular, dp, ImVec2(min.x + 10.0f, centred(min.y + 23.0f, 16.0f, dp)),
                canvas.p.text_dim, detail.c_str());
}

// Block time through the range, a column each day, month or year.
void hours_chart(const Canvas &canvas, const gui::LogbookStats &stats, ImVec2 min, ImVec2 max) {
  const Palette &p = canvas.p;
  card(canvas, min, max);
  const bool by_day = !stats.bars.empty() && stats.bars.front().day != 0;
  const bool by_year = !stats.bars.empty() && stats.bars.front().month == 0;
  chart_title(canvas, min,
              by_day ? tr("Hours by day") : by_year ? tr("Hours by year") : tr("Hours by month"));
  if (stats.bars.empty()) {
    return;
  }
  const std::uint64_t most = most_minutes(stats.bars);
  const std::uint64_t step = grid_step(most);
  const std::uint64_t top_minutes = std::max(step, (most + step - 1) / step * step);
  const float tick = canvas.css(11.0f);
  const float axis = measure(canvas.face.regular, tick, std::to_string(top_minutes / 60) + " h").x + 10.0f;
  const float left = min.x + 12.0f + axis;
  const float right = max.x - 12.0f;
  const float top = min.y + 48.0f;
  const float base = max.y - 28.0f;
  const auto height_of = [&](std::uint64_t minutes) {
    return (base - top) * static_cast<float>(minutes) / static_cast<float>(top_minutes);
  };
  for (std::uint64_t at = 0; at <= top_minutes; at += step) {
    const float y = std::round(base - height_of(at));
    canvas.draw->AddLine(ImVec2(left, y), ImVec2(right, y), at == 0 ? p.border_strong : p.border, 1.0f);
    const std::string label = std::to_string(at / 60) + " h";
    const float w = measure(canvas.face.regular, tick, label).x;
    canvas.draw->AddText(canvas.face.regular, tick, ImVec2(left - 8.0f - w, y - tick * 0.5f), p.text_dim,
                         label.c_str());
  }

  const float slot = (right - left) / static_cast<float>(stats.bars.size());
  const float width = std::min(24.0f, std::max(2.0f, slot - std::max(2.0f, slot * 0.3f)));
  // As many dates along the bottom as fit, always with the latest.
  float widest = 0.0f;
  for (const gui::FlightBar &bar : stats.bars) {
    widest = std::max(widest, measure(canvas.face.regular, tick, bar_tick(bar)).x);
  }
  const std::size_t every =
      static_cast<std::size_t>(std::max(1.0f, std::ceil((widest + 10.0f) / slot)));
  bool most_labelled = false;
  for (std::size_t i = 0; i < stats.bars.size(); ++i) {
    const gui::FlightBar &bar = stats.bars[i];
    const float x = left + slot * static_cast<float>(i);
    const float middle = x + slot * 0.5f;
    const float height =
        bar.minutes > 0 ? std::max(2.0f, height_of(bar.minutes)) : 0.0f;
    ImGui::SetCursorScreenPos(ImVec2(x, top));
    ImGui::PushID(static_cast<int>(i));
    ImGui::InvisibleButton("bar", ImVec2(slot, base - top));
    ImGui::PopID();
    const bool hovered = ImGui::IsItemHovered();
    if (hovered) {
      canvas.draw->AddRectFilled(ImVec2(x, top), ImVec2(x + slot, base), faded(p.accent, 0.10f));
      // Above the plot, where it hides no other bar.
      tooltip(canvas, ImVec2(middle, top), min.x, max.x, gui::format_hours(bar.minutes),
              bar_name(bar) + " \xC2\xB7 " +
                  (bar.flights == 0 ? tr("No flights") : count_flights(bar.flights)));
    }
    column(canvas.draw, middle - width * 0.5f, width, base, height, p.accent);
    // The busiest says how much; the rest are read off the grid or pointed at.
    if (bar.minutes == most && most > 0 && !most_labelled) {
      most_labelled = true;
      const std::string label = gui::format_hours(most);
      const float w = measure(canvas.face.semibold, tick, label).x;
      canvas.draw->AddText(canvas.face.semibold, tick,
                           ImVec2(std::clamp(middle - w * 0.5f, left, right - w),
                              base - height - tick - 2.0f),
                       p.text, label.c_str());
    }
    if ((stats.bars.size() - 1 - i) % every == 0) {
      const std::string label = bar_tick(bar);
      const float w = measure(canvas.face.regular, tick, label).x;
      canvas.draw->AddText(canvas.face.regular, tick,
                           ImVec2(std::clamp(middle - w * 0.5f, left, right - w), base + 7.0f),
                       p.text_dim, label.c_str());
    }
  }
}

// The most of something, a bar each: aircraft by time, airports by flights.
void share_chart(const Canvas &canvas, ImVec2 min, ImVec2 max, const std::string &title,
                 const std::vector<gui::FlightShare> &shares, bool by_time) {
  const Palette &p = canvas.p;
  card(canvas, min, max);
  chart_title(canvas, min, title);
  if (shares.empty()) {
    return;
  }
  const auto amount = [by_time](const gui::FlightShare &s) {
    return static_cast<float>(by_time ? s.minutes : s.flights);
  };
  const auto said = [by_time](const gui::FlightShare &s) {
    return by_time ? gui::format_hours(s.minutes) : std::to_string(s.flights);
  };
  const float px = canvas.css(13.0f);
  const std::size_t n = std::min<std::size_t>(kTopShares, shares.size());
  float names = 0.0f;
  float values = 0.0f;
  for (std::size_t i = 0; i < n; ++i) {
    names = std::max(names, measure(canvas.face.semibold, px, shares[i].name).x);
    values = std::max(values, measure(canvas.face.regular, px, said(shares[i])).x);
  }
  names = std::min(names, (max.x - min.x) * 0.35f);
  const float left = min.x + 12.0f + names + 10.0f;
  const float right = max.x - 12.0f - values - 8.0f;
  const float most = std::max(1.0f, amount(shares.front()));
  const float row = (max.y - 12.0f - (min.y + 34.0f)) / static_cast<float>(kTopShares);
  for (std::size_t i = 0; i < n; ++i) {
    const float y = min.y + 34.0f + row * static_cast<float>(i);
    const float ty = centred(y, row, px);
    canvas.draw->AddText(canvas.face.semibold, px, ImVec2(min.x + 12.0f, ty), p.text,
                         fit(canvas.face.semibold, px, shares[i].name, names + 1.0f).c_str());
    const float length = std::max(3.0f, (right - left) * amount(shares[i]) / most);
    const float by = centred(y, row, 8.0f);
    canvas.draw->AddRectFilled(ImVec2(left, by), ImVec2(left + length, by + 8.0f), p.accent,
                               std::min(4.0f, length * 0.5f), ImDrawFlags_RoundCornersRight);
    canvas.draw->AddText(canvas.face.regular, px, ImVec2(left + length + 8.0f, ty), p.text_feed,
                         said(shares[i]).c_str());
  }
}

} // namespace zoal_atc::ui::panel
