#include "hud/plan_notice.hpp"

#include "zoal_atc/gui/i18n.hpp"

#include <algorithm>
#include <string>
#include <vector>

namespace zoal_atc::ui::hud {

using gui::HudSession;
using gui::tr;

namespace {

constexpr float kNoticePad = 10.0f;
constexpr float kNoticeRoutePx = 15.0f;
constexpr float kNoticeLine = 17.0f;

} // namespace

float plan_notice(const Canvas &c, HudSession &session, float right, float y, float *widest) {
  ImDrawList *draw = c.draw;
  const Palette &p = c.p;
  const gui::HudPlanNotice *notice = session.plan_notice();
  if (notice == nullptr) {
    return y;
  }
  using Kind = gui::HudPlanNotice::Kind;
  const bool failed = notice->kind == Kind::failed;
  const unsigned ink = failed ? p.danger : p.active;
  const std::string heading = failed                             ? tr("No flight plan loaded")
                              : notice->kind == Kind::new_flight ? tr("New flight: plan received")
                                                                 : tr("Flight plan received");
  const float room = kErrorMaxWidth - kNoticePad * 2.0f;
  ImFont *semibold = c.face.semibold;
  ImFont *bold = c.face.bold;
  ImFont *regular = c.face.regular;

  std::vector<std::string> lines;
  if (failed) {
    lines.push_back(fit(regular, c.css(kActionPx), notice->error, room));
  } else {
    if (!notice->detail.empty()) {
      lines.push_back(fit(regular, c.css(kActionPx), notice->detail, room));
    }
    if (!notice->route.empty()) {
      lines.push_back(fit(regular, c.css(kActionPx), tr("via ") + notice->route, room));
    }
  }
  const std::string origin = notice->origin.empty() ? "?" : notice->origin;
  const float arrow = 18.0f;
  float width = kIcon + 6.0f + measure(semibold, c.css(kActionPx), heading).x;
  if (!failed) {
    width = std::max(width, measure(bold, c.css(kNoticeRoutePx), origin).x + arrow +
                                measure(bold, c.css(kNoticeRoutePx), notice->destination).x);
  }
  for (const std::string &line : lines) {
    width = std::max(width, measure(regular, c.css(kActionPx), line).x);
  }
  width = std::min(width, room) + kNoticePad * 2.0f;
  const float height = kNoticePad * 2.0f + kNoticeLine * (failed ? 1.0f : 2.0f) +
                       kNoticeLine * static_cast<float>(lines.size());

  y += kGap;
  const ImVec2 min(right - width, y);
  const ImVec2 max(right, y + height);
  bool hovered = false;
  if (hit("plan_notice", min, ImVec2(width, height), &hovered)) {
    session.dismiss_plan_notice();
  }
  glass_panel(c, min, max, kBarRadius, hovered ? rgba(ink, 0.9f) : rgba(ink, 0.5f));
  draw->AddRectFilled(min, ImVec2(min.x + 3.0f, max.y), rgba(ink), kBarRadius,
                      ImDrawFlags_RoundCornersLeft);

  float ty = min.y + kNoticePad;
  float tx = min.x + kNoticePad;
  icon(draw, failed ? Icon::warn : Icon::check, ImVec2(tx, ty + (kNoticeLine - kIcon) * 0.5f),
       kIcon, rgba(ink));
  text(c, semibold, c.css(kActionPx),
       ImVec2(tx + kIcon + 6.0f, ty + (kNoticeLine - c.css(kActionPx)) * 0.5f), rgba(ink), heading);
  ty += kNoticeLine;
  if (!failed) {
    const float ry = ty + (kNoticeLine - c.css(kNoticeRoutePx)) * 0.5f + 2.0f;
    text(c, bold, c.css(kNoticeRoutePx), ImVec2(tx, ry), rgba(p.text), origin);
    const float ax = tx + measure(bold, c.css(kNoticeRoutePx), origin).x + 4.0f;
    const float am = ty + kNoticeLine * 0.5f + 2.0f;
    draw->AddLine(ImVec2(ax, am), ImVec2(ax + arrow - 8.0f, am), rgba(p.text_dim), 1.5f);
    draw->AddTriangleFilled(ImVec2(ax + arrow - 8.0f, am - 3.5f),
                            ImVec2(ax + arrow - 8.0f, am + 3.5f), ImVec2(ax + arrow - 3.0f, am),
                            rgba(p.text_dim));
    text(c, bold, c.css(kNoticeRoutePx), ImVec2(ax + arrow, ry), rgba(p.text), notice->destination);
    ty += kNoticeLine;
  }
  for (const std::string &line : lines) {
    text(c, regular, c.css(kActionPx), ImVec2(tx, ty + (kNoticeLine - c.css(kActionPx)) * 0.5f),
         rgba(p.text_dim), line);
    ty += kNoticeLine;
  }
  *widest = std::max(*widest, width);
  return max.y;
}

} // namespace zoal_atc::ui::hud
