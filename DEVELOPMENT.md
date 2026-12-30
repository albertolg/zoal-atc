# Developing zoal-atc

## Prerequisites

- **CMake ≥ 3.24** and a **C++17 toolchain** (Clang/Xcode on macOS, GCC on
  Linux, MinGW on Windows — the release toolchain; MSVC is not what ships).
- `make`, `bash`, `curl`. On Windows: `choco install make mingw`.
- For `make plugin` on Linux and Windows, whisper's Vulkan backend: the Vulkan
  headers and loader, `glslc` and SPIRV-Headers. On Ubuntu or Debian:
  `apt-get install libvulkan-dev glslc spirv-headers`. On Windows: the
  [LunarG Vulkan SDK](https://vulkan.lunarg.com/sdk/home#windows), with
  `VULKAN_SDK` set and its `Bin` on `PATH`. Nothing from it ships: the GPU
  driver X-Plane needs installs the loader. `-DZOAL_ATC_WHISPER_VULKAN=OFF`
  builds without it, hearing on the CPU only, which is what
  `scripts/build-windows-on-mac.sh` does.
- For `make release-all` on macOS: Docker and `brew install mingw-w64`.
- For `make lint` (and so `make gate`): `clang-format`, `clang-tidy`,
  `shellcheck` and Go. On macOS `brew install llvm shellcheck go`; on Ubuntu
  `clang-format-23` and `clang-tidy-23` from [apt.llvm.org](https://apt.llvm.org)
  and `shellcheck` from apt. Use LLVM 23, the `LLVM_VERSION` in the `Makefile`
  and what CI installs: clang-format's output changes between major versions.

No Node and no browser runtime — the panel and HUD are native Dear ImGui.

## Common tasks

```sh
make                 # list targets
make gate            # the pre-done gate: lint, then build and run the core tests
make format          # reformat the C++ with clang-format
make preview         # render the panel in every theme to build-preview/*.png
make install-plugin  # build and install into ~/X-Plane 12/Resources/plugins/zoal-atc
```

| Target | What it does |
| --- | --- |
| `make test` | Builds and runs the SDK-free C++ core tests in `build/` (no X-Plane SDK, no ImGui). |
| `make test-sanitize` | The same tests under AddressSanitizer and UndefinedBehaviorSanitizer, in `build-sanitize/`. |
| `make lint` | `clang-format --dry-run`, `clang-tidy` over the core, tests, tools and `src/imgui_views`, `shellcheck`, `actionlint` on the workflows, and `gofmt`/`go vet` on `tools/mockconsole`. |
| `make format` | Rewrites the C++ in place to `.clang-format`. |
| `make tidy` | The clang-tidy part of `make lint` alone; it is the slow one. |
| `make gate` | `make lint` and `make test`; the check to pass before calling work done. |
| `make preview` | Builds `tools/panel_preview` and renders every tab in Graphite, Daylight and Night to `build-preview/` — the same `PanelSession` and drawing code the plugin runs, fed a scripted console. |
| `make plugin` | Builds `build-plugin/zoal_atc.xpl`, fetching its dependencies first (below). |
| `make models` | Fetches the whisper model and the Kokoro voices into `.cache/models`. |
| `make install-plugin` | `plugin` + `models`, then assembles and verifies the install with the release scripts. Override the destination with `LOCAL_XPLANE_PLUGIN_DIR=/path/to/plugins/zoal-atc`. |
| `make release-plugin` | Assembles the release tree in `dist/zoal-atc`. |
| `make archive-plugin` | Zips it to `dist/zoal-atc-<platform>-<arch>.zip`. |
| `make release-all` | macOS + Windows (MinGW) + Linux (Docker) merged into one tree; macOS host only. |
| `make clean` | Removes build outputs and `dist/`, keeping `.cache/`. |

`make install-plugin` uses the same `scripts/package-release.sh` and
`scripts/verify-release-tree.sh` that guard the shipped archive, so what you fly
locally is what a release contains.

## Dependencies

Everything is fetched by the build and pinned with a checksum; nothing third-party
is committed. Downloads land in git-ignored directories and survive `make clean`.

| Dependency | Used for | Pin | Location |
| --- | --- | --- | --- |
| X-Plane SDK 4.4.0 | Plugin API, panel-graphics ImGui helpers | `SDK_VERSION` in `Makefile` | `sdk/` |
| miniaudio | Microphone capture | `cmake/SetupMiniaudio.cmake` | `vendor/` |
| whisper.cpp | Speech-to-text | `scripts/whisper-version.txt` | `.cache/whisper.cpp-*` |
| sherpa-onnx | Kokoro TTS runtime | `scripts/sherpa-onnx-version.txt` | `.cache/sherpa-onnx-*` |
| Dear ImGui | Panel, HUD, preview | `scripts/imgui-version.txt` | `.cache/imgui-*` |
| FreeType | Hinted text rasterisation | `scripts/freetype-version.txt` | `.cache/freetype-*` |
| Inter | Typeface | `scripts/inter-version.txt` | `.cache/inter-*` |
| Models | whisper `small.en` q5_1, Kokoro multi-lang v1.0 (~560 MB) | `scripts/ensure-models.sh` | `.cache/models` |

To use a preinstalled X-Plane SDK, pass `ATC_XPLANE_SDK=/path/to/XPSDK`. The SDK
root may be the official layout (`CHeaders/XPLM`, `Libraries`) or a flattened
folder containing `XPLM` and `Libraries`. Each `ensure-*.sh` script re-checks its
pin on every build, so bumping a version file is enough to move a dependency.

macOS builds are Apple Silicon only (the sherpa-onnx flavour is
`osx-arm64-static-lib`). On Windows and Linux sherpa-onnx is shared, and its
libraries are shipped beside the `.xpl`.

## Source layout

The code is split so that almost everything builds and tests without X-Plane:

| Path | What lives there |
| --- | --- |
| `include/zoal_atc/`, `src/` (except `imgui_views/`, `xplane/`) | **`zoal_atc_core`** — SDK-free, ImGui-free static library. Built for tests on all three platforms. |
| `src/ptt/` | `PushToTalkController` state machine (`idle` / `recording` / `faulted`, with explicit outcomes for duplicate press, stray release, short transmission, max-duration cutoff, recorder failure) and the miniaudio recorder. |
| `src/stt/` | whisper.cpp transcriber, run on its own thread, and the `transcript` frame. |
| `src/tts/` | Kokoro synthesiser, VHF shaping, the voice catalogue and the aviation lexicon. |
| `src/telemetry/` | Telemetry frame builder and TCAS traffic filtering. |
| `src/weather/` | METAR extraction from X-Plane's real-weather files. |
| `src/transport/` | WebSocket client, endpoint/config parsing, reconnect pacing, bounded queues, JSON helpers. |
| `src/models/` | The model manifest, the store that proves a model's bytes, the provisioner that fetches what is missing, and the `curl` fetcher both it and the updater download with. |
| `src/update/` | The plugin's own updates: the version as a release tag (`version`), the release branch's file list and its CRC-32 (`release_files`), and the `Updater` that checks GitHub and installs a newer release. |
| `src/gui/` | Panel and HUD *models*: `PanelSession`, `HudSession`, `GuiBridge` (the `console.request` / `console.event` bridge), frame codecs, themes, layout, font metrics. |
| `src/imgui_views/` | ImGui drawing for the panel and the HUD, and a small widget kit — shared by the plugin and `panel_preview`. |
| `src/imgui_views/panel/` | The panel, one file per thing it draws: its own layer (`theme`, `canvas`, `widgets`, `header`), `components/` for what two or more tabs share, and `tabs/<name>/` per tab. |
| `src/imgui_views/hud/` | The HUD, laid out the same way: `view` is the frame, `canvas` the drawing context and shared sizes, and `bar`, `menu_panel`, `plan_notice`, `typing_line`, `call_strip` and `transcript` are the parts stacked under one another. |
| `src/xplane/` | The only code that touches the SDK: plugin entry points, commands, menus, datarefs, the ImGui window host, panel and HUD windows. |
| `tools/panel_preview.cpp` | Off-screen panel renderer used by `make preview`. |
| `tests/` | One test executable per area, registered in `CMakeLists.txt` with `zoal_atc_add_test`. `test_support.hpp` holds the assertions they share and `console_frames.hpp` the console frames the GUI tests feed in. |
| `scripts/` | Dependency fetchers, packaging, release verification, cross-builds, `voice-catalogue.py`. |

Keep logic in `zoal_atc_core` and out of `src/xplane/` wherever possible: that is
what lets CI test it in seconds on macOS, Linux and Windows, and lets `make
preview` show UI changes without starting the sim. Keyboard handling, window
drag/resize and anything else that depends on X-Plane's window system can only
be verified in the sim.

`tests/live_console_probe.cpp` drives the real `WebSocketClient` and `GuiBridge`
against a running console over a real socket (`live_console_probe <host> <port>
[token]`). It is built with the tests so it keeps compiling, but is not run by
them: it needs a console. Use it when debugging plugin↔console conversations.

## Runtime behaviour worth knowing

- **Threads.** X-Plane command and flight-loop callbacks only enqueue work.
  Transcription, synthesis and the socket each run on their own thread; a dead
  or absent console must never stall the sim.
- **Connection.** The hello declares capabilities: `local_stt` once the whisper
  model has loaded, `voice_catalogue_2` and `voice_catalogue_3` once the voice
  catalogue is built. A console only sends voices past 28 to a client that
  declared the former, and voices past 72 to one that declared the latter.
  `heard_ack_v1` is always declared: an overheard `atc_reply` carrying a
  `heard_id` is answered with a `speak_ack` of generation zero and the same
  `heard_id` once it has played, failed, been cut off by a retune or dropped
  from a full queue, so the console's AI aircraft wait for this pilot to hear
  it before acting on it (x-z7a/atc#1135).
  Each connection carries the installation's `client_id` and, if set,
  `simbrief_id`.
- **Push-to-talk turn.** `audio_start` (session, sequence, format, and the
  `transmit_com` / `frequency_hz` read when the button went down), then either
  `transcript` (words, timing, confidence, model) or `audio_cancel`. The console
  sends an `stt_context` with the prompt to transcribe with and, additively, the
  `language` to transcribe in (ISO 639-1, `"en"` today). Whisper is always told
  the language rather than left to detect it; a missing or unknown one is
  English. Audio never leaves the aircraft — the console does not transcribe.
- **Replies.** Each `atc_reply` names a `voice`, stable per station. Synthesis
  starts on arrival, a sentence at a time, is band-passed to 300–3,000 Hz with
  light compression, and plays on the bus of the COM radio tuned to the reply's
  `frequency_hz` (the selected radio if both or neither are). A `speak_ack` with
  `ok:true` is sent once the audio has played; a reply that could not be voiced,
  failed, took more than twelve seconds to start, or could not be played is
  acknowledged `ok:false`.
- **Logbook.** `logbook/` in the plugin folder holds the pilot's own exchanges
  with ATC, a file per flight named for its first line, under the plan from the console's
  `flight_plan` event. `FlightTimer` times the flight in the plugin: out at first
  movement, in at rest after landing with the engines off (or when another
  aircraft or airport is loaded, or the sim closes). Its times end the log and
  add a row to `logbook/flights.csv`, which is never pruned. Pauses and replays
  are not counted; night is the sun more than 6° below the horizon.
- **Updates.** A thread asks GitHub's API for the latest release when the
  plugin starts and every six hours, and the panel's mast says when its tag is
  newer than this build. With `auto_update = true` in `zoal_atc.cfg` (Settings
  › Updates; off by default) that release is then installed: the `release`
  branch's `skunkcrafts_updater.cfg` must name the same tag, the files of this
  platform whose CRC-32 differs from the whitelist's are downloaded to
  `update/staging/` in the plugin folder, each is checked, and only then are
  they moved into place. A file that is there is renamed to `<name>.old`
  first, never written into, so the loaded `.xpl` and its libraries are not
  disturbed and the session goes on with the version it started; a failure
  part-way moves everything back. X-Plane loads the new version at its next
  start, where `update/installed.txt` is read once to say so and to clear the
  `.old` files Windows would not delete while they were loaded. A build that
  is not exactly a tag (anything `git describe` added to) is told about a
  release but never replaced by one. The models are not part of it: the new
  plugin fetches whichever it pins, as any install does.
- **Telemetry rate** is console-controlled through `telemetry_control`; the
  plugin falls back to a local policy before the first command and after a
  disconnect. Non-finite or out-of-range traffic positions are dropped before
  serialisation. Own-ship callsign, ICAO type and Mode S come from TCAS slot 0.

## Wire contracts

The console is in another language and another repo, so these contracts are
mirrored by hand and checked on both sides. Change one and change the other in
the same breath:

- the telemetry frame built in `src/telemetry/telemetry_frame.cpp`
  (`tests/telemetry_frame_test.cpp`);
- the GUI frame codec in `src/gui/gui_frames.cpp` (`tests/gui_frames_test.cpp`);
- the action and event names the panel and HUD use, in
  `src/gui/panel_session.cpp` and `src/gui/hud_session.cpp`.

## Voices

Voice *n* is entry *n*−1 of `src/tts/voice_catalogue_table.inc`. Voices 1–54 are
Kokoro's own speakers in model order (American, British, and Spanish, French,
Hindi, Italian, Japanese, Portuguese and Mandarin speakers speaking accented
English); 55 onward are blends of two speakers, for accents Kokoro has few voices
for. The console picks from the accent of the field's country; British and
Indian English use the British lexicon, loaded the first time it is needed.

The blended table is built on the pilot's machine on first start and written
beside the stock one as `voices-zoal.bin`; `model.onnx` is given the catalogue's
speaker count by appending one metadata entry, because sherpa-onnx refuses a
table larger than the model declares. Each voice has its own speed so all keep a
controller's pace (~205 wpm). Words missing from Kokoro's lexicons — "niner",
"ILS", "RNAV", "VOR" — are added in `lexicon-aviation-*.txt`, since a word in no
lexicon is silently dropped.

`scripts/voice-catalogue.py` regenerates the table, the speeds and the aviation
lexicon.

## CI and releases

- **CI** (`.github/workflows/ci.yml`) runs on every PR and push to `main`:
  `make lint` and `make test-sanitize` on Ubuntu, and `make test` and
  `make plugin` on Ubuntu, macOS and Windows, with warnings in our own code as
  errors (`WERROR=ON`). It uses `make` rather than raw CMake on purpose, so CI
  exercises the exact path a release does.
- **Releases** (`.github/workflows/release.yml`) run on a `v*` tag (or a manual
  dispatch for an existing tag): a draft release is created or reused, each
  platform runs `make archive-plugin`, and the `zoal-atc-*.zip` archives are
  uploaded. A published release that already has packages is never overwritten.
- **A release that half-built is meant to be finished, not restarted.** When one
  platform's leg fails - a macOS runner queued out is the usual cause - the draft
  and the packages that did upload are left alone, and `Report staged release`
  names what is missing. Click **Re-run failed jobs**: the successful legs keep
  their results, the failed one rebuilds and uploads into the same draft, and
  `Publish GitHub release` then runs on its own. Only a dispatch rebuilds all
  three platforms.
- **The version is the release tag**, and is written nowhere in the tree. The
  release workflow exports the tag as `ZOAL_ATC_VERSION`; `make plugin` passes
  that to CMake, or, when it is unset, what `git describe --tags` says of the
  checkout (`v1.9.0-3-gf48a42f` between tags, `dev` where git has no tag to
  describe). The leading `v` is dropped, and the result is what the mast and
  X-Plane's plugin list show. To build as a particular version, say so:
  `make install-plugin ZOAL_ATC_VERSION=v1.8.0`.
- **The plugin updates itself from the `release` branch**, the one the
  `updater` job publishes for Skunkcrafts: the same files, the same CRC-32
  whitelist, no second artifact. So that job is part of a release now, not an
  extra — a release whose `updater` job failed is announced in the panel but
  cannot be installed from it.

## Conventions

- Run `make gate` before considering a change done.
- Formatting is clang-format's (`.clang-format`: LLVM style, 100 columns); run
  `make format` rather than arguing with it. Generated tables (`*.inc`) are left
  as their scripts wrote them.
- `.clang-tidy` lists checks that find bugs or needless cost, and a finding is
  an error. Silence one only where it is wrong, with `// NOLINT(check): why`.
- Comments explain *why*; the reasoning behind non-obvious choices (Windows
  generator flags, `wss://` refusal, why the token is settable in-sim) lives next
  to the code it guards.
- Any new third-party component needs a pin with a checksum, an `ensure-*.sh`
  fetcher, and an entry in `licenses-third-party/THIRD-PARTY.txt`.
