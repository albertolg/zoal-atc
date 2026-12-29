#include "panel/canvas.hpp"
#include "panel/tabs/traffic/csl_picker.hpp"
#include "panel/widgets.hpp"

#include <algorithm>

namespace zoal_atc::ui::panel {
using gui::HudEntry;
using gui::HudTheme;
using gui::HudTone;
using gui::PanelSession;
using zoal_atc::gui::tr;

// The CSL folder: where the models come from, and the pilot's way to choose
// one when none was found (or to change it). One press on a folder found on
// this computer, the system's folder dialog, or a typed path.
void csl_picker(const Canvas &canvas, PanelViewState &state, const gui::TrafficPanel &traffic,
                ImVec2 min, ImVec2 max) {
  const Palette &p = canvas.p;
  const gui::CslStatus &csl = traffic.csl;
  const TrafficActions *actions = canvas.frame.traffic_actions;
  const bool can = actions != nullptr;
  canvas.draw->AddRectFilled(min, max, p.glass_card, kRadiusLg);
  canvas.draw->AddRect(min, max, p.border, kRadiusLg, 1.0f);

  ImGui::SetCursorScreenPos(ImVec2(min.x + 16.0f, min.y + 12.0f));
  ImGui::BeginChild("csl_picker", ImVec2(max.x - min.x - 28.0f, max.y - min.y - 24.0f),
                    ImGuiChildFlags_None, ImGuiWindowFlags_NoBackground);
  Canvas inner{canvas.face, canvas.p, ImGui::GetWindowDrawList(), canvas.frame};
  const ImVec2 origin = ImGui::GetCursorScreenPos();
  const float width = ImGui::GetContentRegionAvail().x - 10.0f;
  float y = origin.y;
  const float x = origin.x;

  // ---- what this is ----
  const std::string title = csl.missing ? tr("No CSL models found") : tr("CSL models");
  const float title_px = inner.css(17.0f);
  inner.draw->AddText(inner.face.semibold, title_px, ImVec2(x + 2.0f, y), p.text, title.c_str());
  if (!csl.missing) {
    const std::string done = tr("Done");
    const float dw = button_width(inner, done, 13.0f, 14.0f);
    if (button(inner, "csl_done", ImVec2(x + width - dw, y - 4.0f), ImVec2(dw, 30.0f), done,
               Variant::outlined, true, 13.0f)) {
      state.csl_picking = false;
    }
  }
  y += 30.0f;
  const std::string about =
      csl.missing
          ? tr("Other pilots and the console's traffic are drawn with CSL aircraft models, and "
               "none were found where the plugin looks. Choose the folder that holds yours: a "
               "folder with aircraft packages in it, each with an xsb_aircraft.txt file.")
          : tr("Other pilots and the console's traffic are drawn with these models. A new "
               "folder is used at once and remembered for the next flight.");
  y += paragraph(inner, ImVec2(x + 2.0f, y), std::min(width - 4.0f, 720.0f), about, p.text_dim);
  if (!csl.missing && !csl.folder.empty()) {
    y += 8.0f;
    label_text(inner, ImVec2(x + 2.0f, centred(y, 16.0f, inner.css(11.0f))), tr("In use"),
               p.text_dim);
    y += 18.0f;
    const std::string models =
        csl.folder + "  \xC2\xB7  " + gui::format_thousands(static_cast<double>(csl.models)) +
        tr(" models");
    inner.draw->AddText(inner.face.regular, inner.css(14.0f), ImVec2(x + 2.0f, y), p.text,
                        fit(inner.face.regular, inner.css(14.0f), models, width - 4.0f).c_str());
    y += 22.0f;
  }

  // ---- what was found on this computer ----
  y += 12.0f;
  label_text(inner, ImVec2(x + 2.0f, centred(y, 16.0f, inner.css(11.0f))),
             tr("Found on this computer"), p.text_dim);
  y += 20.0f;
  if (csl.found.empty()) {
    inner.draw->AddText(inner.face.regular, inner.css(14.0f), ImVec2(x + 2.0f, y), p.text_dim,
                        tr("None under X-Plane's plugins folder."));
    y += 24.0f;
  }
  const std::string use = tr("Use");
  const float uw = button_width(inner, use, 13.0f, 14.0f);
  int index = 0;
  for (const gui::CslOffer &offer : csl.found) {
    const ImVec2 rmin(x, y);
    const ImVec2 rmax(x + width, y + 38.0f);
    const bool current = !csl.missing && offer.path == csl.folder;
    inner.draw->AddRectFilled(rmin, rmax, current ? p.accent_container : p.glass_well, 10.0f);
    inner.draw->AddText(inner.face.semibold, inner.css(14.0f),
                        ImVec2(x + 12.0f, centred(y, 38.0f, inner.css(14.0f))),
                        current ? p.on_accent_container : p.text,
                        fit(inner.face.semibold, inner.css(14.0f), offer.label,
                            width - uw - 36.0f).c_str());
    ImGui::PushID(index++);
    if (button(inner, "csl_use", ImVec2(x + width - uw - 6.0f, y + 4.0f), ImVec2(uw, 30.0f),
               current ? tr("In use") : use, Variant::tonal, can && !current, 13.0f)) {
      const std::string path = offer.path;
      canvas.later([actions, path] { actions->use_csl(path); });
    }
    ImGui::PopID();
    y += 38.0f + 6.0f;
  }

  // ---- anywhere else ----
  y += 12.0f;
  label_text(inner, ImVec2(x + 2.0f, centred(y, 16.0f, inner.css(11.0f))),
             tr("Another folder"), p.text_dim);
  y += 20.0f;
  const std::string browse = csl.browsing ? tr("Choosing\xE2\x80\xA6") : tr("Browse\xE2\x80\xA6");
  const float bw = button_width(inner, browse);
  const float sw = button_width(inner, use);
  const float field_w = std::max(160.0f, width - bw - sw - 16.0f);
  const bool entered =
      field(inner, "csl_path", ImVec2(x, y), ImVec2(field_w, kInputHeight), state.csl_path,
            sizeof(state.csl_path), {tr("Path to a CSL folder"), false, false, can});
  const float by = y + (kInputHeight - kButtonHeight) * 0.5f;
  if (button(inner, "csl_browse", ImVec2(x + field_w + 8.0f, by), ImVec2(bw, kButtonHeight),
             browse, Variant::outlined, can && !csl.browsing)) {
    canvas.later([actions] { actions->browse_csl(); });
  }
  const bool pressed = button(inner, "csl_use_typed", ImVec2(x + field_w + 8.0f + bw + 8.0f, by),
                              ImVec2(sw, kButtonHeight), use, Variant::filled, can);
  if ((entered || pressed) && can) {
    const std::string path = trimmed(state.csl_path);
    canvas.later([actions, path] { actions->use_csl(path); });
  }
  y += kInputHeight + 8.0f;
  if (!csl.error.empty()) {
    y += paragraph(inner, ImVec2(x + 2.0f, y), width - 4.0f, tr(csl.error), p.danger);
  } else if (!csl.notice.empty()) {
    y += paragraph(inner, ImVec2(x + 2.0f, y), width - 4.0f, tr(csl.notice), p.text_dim);
  }

  ImGui::SetCursorScreenPos(origin);
  ImGui::Dummy(ImVec2(1.0f, y - origin.y + 4.0f));
  ImGui::EndChild();
}

} // namespace zoal_atc::ui::panel
