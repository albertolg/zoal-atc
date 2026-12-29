#include "panel/canvas.hpp"
#include "panel/tabs/settings/calls.hpp"
#include "zoal_atc/tts/voice_catalogue.hpp"

#include <algorithm>
#include <cctype>
#include <cstdint>

// The calls made by button: the language a pilot is answered in, the voice
// their own calls are spoken in, and what the HUD shows of them.
namespace zoal_atc::ui::panel {
using gui::HudEntry;
using gui::HudTheme;
using gui::HudTone;
using gui::PanelSession;
using zoal_atc::gui::tr;

// A catalogue name as a pilot reads it: "am_adam" is "Adam · American male".
// A blend's own name, which follows no such pattern, is shown as it is.
std::string voice_label(const std::string &name) {
  if (name.size() < 4 || name[2] != '_') {
    return name;
  }
  const char *accent = nullptr;
  switch (name[0]) {
  case 'a': accent = tr("American"); break;
  case 'b': accent = tr("British"); break;
  case 'e': accent = tr("Spanish"); break;
  case 'f': accent = tr("French"); break;
  case 'h': accent = tr("Hindi"); break;
  case 'i': accent = tr("Italian"); break;
  case 'j': accent = tr("Japanese"); break;
  case 'p': accent = tr("Portuguese"); break;
  case 'z': accent = tr("Mandarin"); break;
  default: return name;
  }
  const char *voice = name[1] == 'f' ? tr(" female") : (name[1] == 'm' ? tr(" male") : "");
  std::string given = name.substr(3);
  given[0] = static_cast<char>(std::toupper(static_cast<unsigned char>(given[0])));
  return given + " \xC2\xB7 " + accent + voice;
}

// The voice a pressed call is spoken in, and whether a transmission is read
// back the moment it has played (atc docs/architecture/pilot-menu.md).
// The languages a pilot can be answered in, in the words of each.
struct ReplyLanguage {
  const char *code;
  const char *name;
};
constexpr ReplyLanguage kReplyLanguages[] = {
    {"en", "English"}, {"es", "Espa\xC3\xB1ol"}, {"fr", "Fran\xC3\xA7" "ais"},
    {"it", "Italiano"}};

// The voices a pilot may pick for their own calls: the speakers of the
// language they are answered in, so a pilot flying in French sounds like one.
// The whole catalogue for a language with nobody in it.
std::vector<std::uint64_t> pilot_voices(const std::string &language) {
  std::vector<std::uint64_t> voices = tts::voices_in(language);
  if (voices.empty()) {
    for (std::uint64_t n = 1; n <= tts::voice_catalogue().size(); ++n) {
      voices.push_back(n);
    }
  }
  return voices;
}

// The voice shown for a language: the one picked when it speaks it, else
// that language's first, and English's default am_adam (12).
std::uint64_t pilot_voice_in(const std::string &language, std::uint64_t picked) {
  const std::vector<std::uint64_t> voices = pilot_voices(language);
  if (picked == 0 && language == "en") {
    picked = 12;
  }
  if (std::find(voices.begin(), voices.end(), picked) != voices.end()) {
    return picked;
  }
  return voices.front();
}
void calls_settings(Flow &flow, PanelSession &session, const Canvas &inner,
                    std::uint64_t steady) {
  const auto &voices = tts::voice_catalogue();
  const std::uint64_t count = voices.size();
  const bool ready = session.settings_loaded() && count > 0;

  flow.label(tr("Reply language"));
  flow.gap();
  float x = flow.x + 2.0f;
  for (const ReplyLanguage &language : kReplyLanguages) {
    const float width = button_width(inner, language.name) + 12.0f;
    const bool chosen = session.language() == language.code;
    const std::string id = std::string("language_") + language.code;
    if (button(inner, id.c_str(), ImVec2(x, flow.y),
               ImVec2(width, kButtonHeight), language.name,
               chosen ? Variant::filled : Variant::outlined, ready && !chosen)) {
      const std::string code = language.code;
      const std::uint64_t voice = pilot_voice_in(code, session.my_voice());
      flow.canvas.later([&session, code, voice, steady] { session.pick_language(code, voice, steady); });
    }
    x += width + 8.0f;
  }
  flow.y += kButtonHeight;
  flow.gap();
  flow.help(tr("Controllers answer you in this language. Push-to-talk and typed "
            "calls are still English only: speak and type to them in English. "
            "Changing it reconnects to the console."));
  flow.end_setting();

  flow.begin_setting();
  const std::vector<std::uint64_t> offered = pilot_voices(session.language());
  const std::uint64_t shown = pilot_voice_in(session.language(), session.my_voice());
  const std::string name =
      shown >= 1 && shown <= count ? voice_label(voices[shown - 1].name) : std::string("default");
  flow.label(tr("My voice"));
  flow.strong(name);
  flow.gap();
  const float pw = button_width(inner, tr("Previous"));
  const float nw = button_width(inner, tr("Next"));
  const auto at = std::find(offered.begin(), offered.end(), shown);
  const std::size_t index = at == offered.end() ? 0 : static_cast<std::size_t>(at - offered.begin());
  if (button(inner, "voice_previous", ImVec2(flow.x + 2.0f, flow.y), ImVec2(pw, kButtonHeight),
             tr("Previous"), Variant::outlined, ready)) {
    const std::uint64_t voice = offered[index == 0 ? offered.size() - 1 : index - 1];
    flow.canvas.later([&session, voice, steady] { session.pick_voice(voice, steady); });
  }
  if (button(inner, "voice_next", ImVec2(flow.x + 2.0f + pw + 8.0f, flow.y),
             ImVec2(nw, kButtonHeight), tr("Next"), Variant::outlined, ready)) {
    const std::uint64_t voice = offered[(index + 1) % offered.size()];
    flow.canvas.later([&session, voice, steady] { session.pick_voice(voice, steady); });
  }
  flow.y += kButtonHeight;
  flow.gap();
  flow.help(tr("A call you make with the HUD's buttons is spoken in this voice on "
            "your radio, so you hear yourself call. It is never the voice the "
            "controller on that frequency speaks in."));
  flow.end_setting();

  flow.begin_setting();
  flow.label(tr("Auto readback"));
  flow.gap();
  const bool on = session.auto_readback();
  const std::string toggle = on ? tr("On") : tr("Off");
  if (button(inner, "auto_readback", ImVec2(flow.x + 2.0f, flow.y),
             ImVec2(button_width(inner, tr("Off")) + 12.0f, kButtonHeight), toggle,
             on ? Variant::filled : Variant::outlined, session.settings_loaded())) {
    flow.canvas.later([&session, on, steady] { session.set_auto_readback(!on, steady); });
  }
  flow.y += kButtonHeight;
  flow.gap();
  flow.help(tr("Reads back a clearance or instruction for you, with the readback "
            "button, once the transmission has finished playing on your radio. "
            "Off, you press the readback yourself."));
  flow.end_setting();

  flow.begin_setting();
  flow.label(tr("Typing line on the HUD"));
  flow.gap();
  const bool typing = session.hud_typing();
  if (button(inner, "hud_typing", ImVec2(flow.x + 2.0f, flow.y),
             ImVec2(button_width(inner, tr("Off")) + 12.0f, kButtonHeight), typing ? tr("On") : tr("Off"),
             typing ? Variant::filled : Variant::outlined, session.settings_loaded())) {
    flow.canvas.later([&session, typing, steady] { session.set_hud_typing(!typing, steady); });
  }
  flow.y += kButtonHeight;
  flow.gap();
  flow.help(tr("A line under the HUD's bar to type a call in and send with Enter, "
            "without opening this panel. Off, the HUD shows only its buttons."));
  flow.end_setting();

  flow.begin_setting();
  flow.label(tr("Transcript on the HUD"));
  flow.gap();
  const bool transcript = session.hud_transcript();
  if (button(inner, "hud_transcript", ImVec2(flow.x + 2.0f, flow.y),
             ImVec2(button_width(inner, tr("Off")) + 12.0f, kButtonHeight),
             transcript ? tr("On") : tr("Off"), transcript ? Variant::filled : Variant::outlined,
             session.settings_loaded())) {
    flow.canvas.later(
        [&session, transcript, steady] { session.set_hud_transcript(!transcript, steady); });
  }
  flow.y += kButtonHeight;
  flow.gap();
  flow.help(tr("The last few transmissions under the HUD's buttons. Off, you hear "
            "them on the radio and read them in this panel's radio log."));
  flow.end_setting();

  flow.begin_setting();
  flow.label(tr("Other aircraft on the HUD"));
  flow.gap();
  const bool overheard = session.hud_overheard();
  if (button(inner, "hud_overheard", ImVec2(flow.x + 2.0f, flow.y),
             ImVec2(button_width(inner, tr("Off")) + 12.0f, kButtonHeight),
             overheard ? tr("On") : tr("Off"), overheard ? Variant::filled : Variant::outlined,
             session.settings_loaded())) {
    flow.canvas.later(
        [&session, overheard, steady] { session.set_hud_overheard(!overheard, steady); });
  }
  flow.y += kButtonHeight;
  flow.gap();
  flow.help(tr("What other aircraft and their controllers say, in the HUD's transcript. "
            "Off, the HUD shows only your own exchanges; you still hear everyone on the "
            "radio and read them in this panel's radio log."));
  flow.end_setting();

  flow.begin_setting();
  flow.label(tr("Only me and ATC in the radio log"));
  flow.gap();
  const bool own_only = session.radio_own_only();
  if (button(inner, "own_only", ImVec2(flow.x + 2.0f, flow.y),
             ImVec2(button_width(inner, tr("Off")) + 12.0f, kButtonHeight),
             own_only ? tr("On") : tr("Off"), own_only ? Variant::filled : Variant::outlined,
             session.settings_loaded())) {
    flow.canvas.later([&session, own_only, steady] { session.set_radio_own_only(!own_only, steady); });
  }
  flow.y += kButtonHeight;
  flow.gap();
  flow.help(tr("The radio log on Home shows only your conversation with the "
            "controller. Off, it also shows what other aircraft and their "
            "controllers say."));
  flow.end_setting();
  flow.error(session.local().error);
}

} // namespace zoal_atc::ui::panel
