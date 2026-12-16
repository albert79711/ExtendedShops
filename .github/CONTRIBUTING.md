# Contributing to ExtendedShops

Thanks for helping. This page is the short version; how the mod works is in [docs/guide.md](../docs/guide.md) and what
we learned about the game in [docs/modding-notes.md](../docs/modding-notes.md).

## Build

- **The mod:** `./build.sh` (Linux, WSL or MSYS2 with MinGW-w64, posix threads) writes `build/ExtendedShops.asi`.
  It compiles only what changed; `./build.sh clean` starts over. The build must stay free of warnings.
- **With CMake** (for editors, writes `compile_commands.json`):
  `cmake -B build/cmake -DCMAKE_TOOLCHAIN_FILE=tools/cmake/mingw-w64.cmake -DCMAKE_BUILD_TYPE=Release`, then
  `cmake --build build/cmake -j`. `build.sh` stays the build the CI and the releases use.
- **The style converter:** `cargo build --release` in `tools/esconvert`.
- **The scripts in `tools/`:** `pip install -r tools/requirements.txt`.

## Tests

`tests/run.sh` builds and runs the tests of the units that need no game (text, state files, the ini). On Linux it
needs Wine; the CI runs them on Windows for every pull request. What touches the game can only be tested in the game:
say in the pull request what you tried there.

## Style

- `tools/format.sh` formats the C++ with clang-format 18 (`.clang-format`); the CI checks it.
- Sources live in `src/<module>/` (`plugin`, `shop`, `styles`, `fit`, `ui`, `game`, `dev`, `generated`); includes name
  the module: `#include "game/game_calls.hpp"`.
- Names: files, functions and variables `snake_case`, types `PascalCase`, constants `kPascalCase`, globals
  `g_snake_case`. A function is named for what it does.
- One unit per job; every header starts with a comment that says what its unit is for. A function or variable only
  one file needs lives in that file's unnamed namespace.
- Short functions; a long job is a list of named steps. Comments say why, in plain words.
- Tables in `src/generated/` come from the scripts in `tools/`: change the script, not the table.

## Rules of the code

- Shop items follow the game's own flow (buy, mark, save, remove). No separate paths of the mod's own.
- The mod puts its styles on only at its own events (a load, a character switch, a purchase, the mod's own dressing
  and the one check a moment after it). Nothing checks on a timer whether the mod's styles are still on a body, and
  when the game, a shop or another mod changes the look afterwards, that look stays: the mod does not put its
  styles back. The game keeps them on only through the inventory, as with its own items. A kit that must be put on anew stays
  on until the look holding it again is applied: never take styles off first and wait for a load.
- Never drop a feature or content to get around a bug.
- Game memory is only read after `readable()`; state files are written to `<name>.tmp` and then moved over the old
  file; shared state is guarded by `SafeMutex`.
- No try/catch or SEH around game calls. Calls into the game go through the marking wrappers (`game_calls`,
  `invoke_marked`), and a hook's detour starts with a `GameCallMark`, so a crash names the last game call.
- Every thread of the mod can be told to stop and is waited for at the unload with a time limit
  (`join_thread_within`); no detached threads.
- Test triggers (`*.request` files) only work with `developer=1`.
- Files the mod writes go into the folders of `game/mod_files.hpp` (`data\`, `converter\`, `cache\`, `reports\`,
  `dev\`); at the top of `plugins\ExtendedShops\` only the ini, the main log, the Setup's files and `*.request`. A
  file that used to live elsewhere gets a line in `plugin/folder_migration.cpp`, which moves it at the start.
- Developer tools beside a feature only run with `developer=1` and are described in their own page under `docs/`,
  not in the guide or the changelog.
- Sorting players send in (Sort & check -> Export) becomes the default through `tools/gen_default_category_fixes.py`.
- A look is offered once: proven copies leave the mod through `tools/gen_identical_styles.py`, groups marked the same
  in the copy check are cut to their first style; code that offers NPC styles skips `is_left_out_copy`.
- The mod's own windows share one look: colours and shapes come from `ui/ui_look.hpp`, pictures from
  `tools/gen_gui_art.py`; a window redraws only when something changes.
- A hot reload keeps the game's data the old copy changed (the shop trees): code that edits it finds the mod's own
  nodes there and never copies them. An open shop menu is redrawn by one tile hop.
- State that holds something taken off a body or owed back to a look goes into the hot-reload hand-over
  (`styles/kept_styles_handover.cpp`) in the same change that adds it: a reload in the middle of a shop visit is normal.
- A kit category's kind comes from the game's items in it as the appearance table files them, not from the shops'
  "creative hair styles" name.
- Network only over HTTPS (`plugin/web_get.hpp`); a download is checked against GitHub's SHA-256 for it, and nothing
  is installed or started without the player's pick in the mod window. Each changelog version says
  `Restart needed: yes` or `no` under its Highlights; the in-game update reads it. Every changelog entry is one short line
  in keywords, short and factual, no slogans: the game shows the notes full screen. To test an update without a
  public release, see `docs/update-test.md` (developer=1 only).
- A search through game memory is spread over ticks under a time budget and tries a known place (checked by a
  hash) first; it asks `VirtualQuery` once per region, not per step (that made the game stutter). Research probes
  live in `src/dev/` and run only with `developer=1`.
- A close of the game is told from a crash by `game/process_end.hpp`; a guard kept for crashes (the body fit marker)
  goes at a close and stays at a crash.
- A log line that can come for every item of a list is written once per item or as a summary, never per call.
- Logging goes through `game/log.hpp`: a level, an area (one file each in `logs\`) and a fixed code from
  `game/log_codes.hpp` for every warning and error (also listed in `docs/logging.md`).
- What the game does while you test (native calls, scenes, shop tile data) is recorded with `developer=1`
  (`src/dev/recorder.hpp`); search it with `tools/logq.py`.

## Licence of contributions

ExtendedShops is under the [PolyForm Strict License 1.0.0](../LICENSE) ([terms of use](../docs/TERMS.md)). By opening
a pull request you agree that the maintainer may use, change and publish your contribution as part of ExtendedShops
under its licence, now and in later versions. Please add no code or data under GPL or another licence that would
make the whole mod take that licence, and nothing copied from a mod whose licence forbids reuse.

Every source file starts with the licence notice. `tools/licence_headers.py` writes it into new files and into
tables a generator wrote again; the CI checks it (`--check`).

## Pull requests

- One topic per pull request, with what changed and how it was checked.
- Keep `README.md` / `docs/README.de.md` and `docs/guide.md` / `docs/guide.de.md` in step with what the mod does, and
  add a line to `docs/CHANGELOG.md` for anything a player notices.
- Versions follow [Semantic Versioning](https://semver.org). The version is `kVersion` in
  `src/plugin/plugin_main.cpp`: between releases it is a test build, the coming release plus `-dev.N`
  (`1.1.0-dev.51`). Raise N by one for a change that ships (not for docs, CI or tools only); merge the newest `main`
  first, numbers only go up (in SemVer order: `1.1.0-dev.51` < `1.1.0`). Only a release sets `MAJOR.MINOR.PATCH`. Player-visible changes go under
  `[Unreleased]` in `docs/CHANGELOG.md` as patch notes: a short Highlights list on top, then groups by area and
  `Bug Fixes` (see the 1.1.0 section).
  Releases are made by the maintainer only.
- Planned features are in the README's "Upcoming features" (both languages), without dates; the mod's page takes
  the English list. A feature that ships leaves the list.
- Known issues are in the README and the guide (both languages): change all four together. The wiki is made from
  `docs/guide*.md`; don't edit it by hand.
- The mod's page (`docs/site/`, published by `.github/workflows/pages.yml`) takes its version, highlights, known
  issues and upcoming features from the changelog and the README (which releases it shows: `docs/site/settings.json`); when the README's features, presets or install steps change, change the
  page too.
- The README's and guide's pictures and the social preview are made by `tools/gen_github_art.py` from
  `tools/github_art.json` and the page's scenes; change those, not the pictures.
- Converter changes raise `CONVERTER_BUILD` (and `RULES_*` / `FIXES`, see `tools/esconvert/src/main.rs`) so players'
  styles are converted again.
- Mods known to clash are listed once, in `tools/installer/conflicts.ini`: the setup reads it, and the mod has it built
  in for its Install page (`src/plugin/install_check_lists.cpp`). Never copy the list.
- The Setup and the uninstaller start no hidden shell for a job the Windows API does (no `cmd ... del`, no
  `powershell -Command`), are never packed or obfuscated and keep complete version info: virus scanners count those
  patterns. `docs/false-positives.md` has the texts for false-positive reports.
