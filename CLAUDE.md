# ExtendedShops: notes for whoever works on the code

## Build, test, format
- `./build.sh` builds `build/ExtendedShops.asi` (MinGW-w64, posix threads). It compiles only what changed, several
  files at a time: a few seconds after a small change, about two minutes from nothing. `./build.sh clean` starts over.
- The build must stay free of warnings. The version is `kVersion` in `src/plugin/plugin_main.cpp`.
- `tests/run.sh` builds and runs the tests of the units that need no game (needs Wine on Linux; the CI runs them on
  Windows). A unit that can be tested without the game gets its test there.
- `tools/format.sh` formats the hand-written C++ with clang-format 18 (`.clang-format`); the CI fails on unformatted
  code. Run it before every commit that touches C++.
- `CMakeLists.txt` builds the same thing for editors (`compile_commands.json`); `build.sh` is the build that counts.
- `tools/esconvert` (Rust): `cargo build --release`. Scripts in `tools/`: `pip install -r tools/requirements.txt`.
- The CI (`.github/workflows/build.yml`) has four jobs: build, tests, format, reports (cppcheck and clippy findings
  in the run summary). Actions are pinned to a commit, not to a tag.

## Where things go
- `src/<module>/`, one folder per module. A new file goes into the module it belongs to; a new folder only for a new
  module.
  - `plugin/` entry point, ini, the mod's menu pages, update check and auto-update (`auto_update`, `release_info`,
    `web_get`)
  - `shop/` what the shops list and sell: hooks on the shop natives, tabs, item tables, texts, marks
  - `styles/` bought styles and their life: kept styles, random look, hair variants, tattoo camera, NPC outfits
  - `fit/` fitting styles to the body, the converter's side in the mod
  - `ui/` the mod's own window, messages, input, sounds
  - `game/` access to the game and small helpers everything uses (game calls, memory checks, locks, text, state files)
  - `dev/` research and developer tools (traces, dumps, probes, hook timing, test triggers, the recorder `recorder*`)
  - `generated/` tables written by the scripts in `tools/`: change the script, never the table; not formatted by hand
    Some scripts read the game's own files (for example `tools/gen_identical_styles.py` reads
    `character_kits_streamed.zmt`); a readable list of what such a script found goes to `docs/styles/`.
- Includes name the module: `#include "game/game_calls.hpp"`. A unit's own header comes first.
- The player's folder `plugins\ExtendedShops\` (1.1.0): at the top only the ini, `ExtendedShops.log`, the Setup's
  files and the developer's `*.request` files; every other file the mod writes gets its place through
  `game/mod_files.hpp` (`data\` what the player made, `converter\` the converter and everything beside its list,
  `cache\` what the mod learned and can learn again, `reports\` what is written to be read or sent, `dev\`
  developer output; `logs\`, `update\` as before). A file an earlier version wrote elsewhere gets its line in
  `plugin/folder_migration.cpp`, which moves it at the start (never deletes the player's files).
- `tests/` tests, `tools/` generators, the installer and the search of recordings (`logq.py`), `docs/` the guide
  (source of the wiki), pictures and the mod's page (`docs/site/`), `assets/` what ships beside the .asi, `third_party/` other people's code with
  its licence.
- The repository's first page stays short: only what a tool looks for there lies beside `README.md` (`build.sh`,
  `CMakeLists.txt`, `LICENSE`, the dot files). Anything else goes into a folder.
- A picture, script or file nothing uses any more is deleted in the same change that stops using it.

## Finding your way
- One unit per job. Every header starts with a comment that says what its unit is for:
  `grep -m1 '^//' src/*/*.hpp` prints the whole map. The table "How it works" in `docs/guide.md` groups them.
- Read the header before the .cpp, and search (`grep -n`) for a function instead of reading a whole file.
- A module too big for one file is split into units named `<module>_<part>.cpp` with one `<module>_internal.hpp`
  that declares only what more than one of them uses: `kept_styles*` (twenty-two units), `plugin_*` (namespace
  `es_plugin`), `native_hooks*` (namespace `extshops::shop_hooks`), `recorder*` (namespace
  `extshops::recorder_parts`). A function or variable only one unit needs lives in that unit's
  unnamed namespace and is not declared in the header.
- What we learned about the game (hashes, offsets, call orders) is in `docs/modding-notes.md`.

## Names
- Files and folders: `snake_case`, a .cpp and its header share the name; a split module's parts start with the
  module's name.
- Functions and variables: `snake_case`. A function is named for what it does, as a verb phrase a reader understands
  without the body (`keep_hair_of_preferred_kind`, `put_back_missing_kept_style`); a bool reads as a statement
  (`is_...`, `has_...`, `..._ready`).
- Types (struct, class, enum): `PascalCase`. Constants and enumerators: `kPascalCase`. Globals: `g_snake_case`.
  Macros (rare): `UPPER_CASE`.
- Game addresses: `k<What>Rva`, the bytes checked before hooking `k<What>Code`, a detour `detour_<what>`, the
  original it calls `g_orig_<what>`, the function that installs it `hook_<what>`.
- No abbreviations a newcomer has to guess, no Hungarian prefixes; Windows' own field names stay as Windows has them.
- English everywhere in code, comments and commit messages.

## How code is written here
- Short functions. A long job is a list of named steps: `kept_styles_tick`, `on_tick` and `install_hooks` read as
  such lists, and a new job becomes a new step (a step that returns true ends the tick), not more lines in the list.
- The same lines twice become one function; the same struct twice becomes one header.
- Engine hooks are put in place by a `hook_*` function beside their detours; `install_hooks` calls them in order.
  Every hook checks the first bytes of its target before it is installed.
- No new global where a parameter or a struct of the unit does; no new thread without a way to stop and join it.
- Shop items follow the game's own flow (buy, mark, save, remove). No separate paths of the mod's own.
- The mod puts its styles on only at its own events (a load, a character switch, a purchase, the mod's own dressing
  and the one check a moment after it). Nothing checks on a timer whether the mod's styles are still on a body, and
  when the game, a shop or another mod changes the look afterwards, that look stays: the mod does not put its
  styles back (Nico 2026-12-15). The game keeps them on only through the inventory, as with its own items. A kit that must be
  put on anew stays on until the look holding it again is applied (`g_renew_on_apply`): never take styles off first
  and wait for a load.
- Never drop a feature or content to get around a bug.
- Test triggers (`*.request` files), `dev/` tools and Debug/Trace logs only work with `developer=1`
  (`dev/dev_triggers.hpp`). The `developer` default in `shop/style_rules.hpp` stays `false`: `release.yml` checks it.
- A developer tool that lives beside the feature it checks is switched off in `plugin/config.cpp` unless
  `developer=1`, is described in its own page under `docs/` and never in the player's guide or the changelog: it is
  not part of a release. (The copy check started as one; since dev.150 it is the players' Sort & check page.)
- Sorting players send in (Sort & check -> Export) becomes the default through `tools/gen_default_category_fixes.py`
  (`generated/default_category_fixes.hpp`), never by editing the table.
- A style that looks exactly like another is offered once (`shop/style_copies.hpp`): proven copies leave the mod
  through `tools/gen_identical_styles.py` (`generated/proven_copies.hpp`, only where the data proves the look), groups
  marked "same" in `copy_check.txt` are cut to their first style, a game item always stays. Code that offers or rolls
  NPC styles skips `is_left_out_copy`; the style tables keep the copies so every style keeps its number.
- A game function is tried in the running game first (call it, read the result from the ped or the log); only then
  does it go into a menu or a step. New shop tabs or menu entries need a fresh game start (the tree is read once).
- Messages to the player go through `ui/notify.hpp` (the mod's own small window), never a full-screen box. A new
  setting goes into the mod's menu (`ui/mod_gui.cpp`) and the ini table "Switches" in `docs/guide.md`.
- The mod's own windows share one look, the mod page's (dev.422): colours and shapes (HUD panels with cut corners,
  slanted plates and chips, switches, key caps, marker titles) come from `ui/ui_look.hpp`, never drawn again in a unit;
  their pictures (icon, logo, step numbers, shop tile `assets/logo/tile_256.png`, pause icon) are made by
  `tools/gen_gui_art.py` (`generated/gui_art.hpp`; `PAUSE_ICON` picks the pause icon). The mod window's drawing is
  `ui/mod_gui_draw.cpp`; it redraws only on a change (no animation, no timer redraw).
- Hot reload: VISE shuts the old copy down, then loads the new one. Hooks come back by themselves, memory does not:
  state a shop visit needs goes into the hand-over (`plugin/hot_reload.hpp`, `styles/kept_styles_handover.cpp`).
  The game's data the old copy changed stays changed (the shop trees): a step that edits it must find its own nodes
  there and never copy them (`made_by_mod` in `shop/shop_tabs.cpp`). An open shop menu is redrawn by one tile hop.
  Whatever holds something taken off a body or owed back to a look (the own hair under the tied-back hair, what a
  remove tile's preview took off, own hair a removal still owes, NPCs given other styles for the shop) is handed over
  in the same change that adds it: its list goes into `shop_visit_state` / `take_shop_visit_state` and its count into
  the reload line. A reload in the middle of a visit is a normal case (auto-update, every test build).
- The kind of a kit category comes from the game's items in it as the appearance table files them; an item only the
  shops' kind names ("creative hair styles", `by_shop_name_only`) says nothing about its category.
- Network: only HTTPS through `plugin/web_get.hpp`. A download is checked against the SHA-256 GitHub lists for the
  release asset (`game/sha256.hpp`) and nothing runs without the player's pick in the mod window. The Setup's
  `--update-after <pid> <folder> <log>` is what the auto-update starts: keep it working in `tools/installer`.
  The update is tested without a public release through a local folder in place of GitHub (developer=1,
  `[Developer] update_test_folder`, `plugin/update_test_source.hpp`, `tools/make_update_test.py`,
  `docs/update-test.md`); the same flow and checks, only the source differs.
- The developer recorder (`dev/recorder.hpp`, developer=1 only) records the game's native calls with their triggers,
  scenes (Ctrl+F9 or `scene.request`) and shop tile data (`dev\*.tsv`); `tools/logq.py` searches it
  (`docs/logging.md`). A new hook that sees something worth keeping reports it there (`recorder_trigger`, ...)
  instead of a log of its own.
- State files go through `game/state_file.hpp` (written to `<name>.tmp`, then moved over the old file).
- A search through the game's memory never runs whole in one tick: it walks a little per tick under a time budget
  (`search_add_record_type_step`: ~1 ms while nothing waits on it), and a place known from earlier logs is tried
  first, checked by a hash, before the full walk. Such a walk asks `VirtualQuery` once per region and remembers where
  the region ends (inside a large region one query costs milliseconds: a query per step made the game stutter for
  minutes, dev.53); single places in it are read with `ReadProcessMemory`. A research probe for such things lives in
  `dev/`, runs only with `developer=1`, costs nothing once its answer is known, and is removed when it has given it;
  what it proved goes into `docs/modding-notes.md`.
- How the session ended is told by `game/process_end.hpp` (hook on NtTerminateProcess: runners end the game without
  the DLL detach) and the log's exception filter. A guard that must survive a crash (the body fit marker) is taken
  away at a close and kept at a crash; never treat "no clean unload" alone as a crash.
- A line that can come for every item of a list (kits, tiles, styles) is written once per item or as one summary,
  never once per call; research lines like that are Debug (`dev:`), so the Status page shows what matters.
- Game memory is only read after `readable()` (`game/game_image.hpp`); text goes through `narrow()` / `wide()`
  (`game/text.hpp`); shared state is guarded by `SafeMutex` (`game/safe_lock.hpp`).
- No try/catch or SEH around game calls: it only hides a crash. A call into the game goes through a wrapper that
  marks it (`game_calls`, VISE natives through `invoke_marked`, never `host.invoke_native` itself) and a new hook's
  detour starts with a `GameCallMark` (`game/game_call_mark.hpp`): crash, hang and unload lines name the last mark.
  Names are string literals; the mark costs a few stores, nothing more.
- Every thread the mod starts has a stop signal (an event or a flag of its unit) and is waited for at the unload with
  `join_thread_within` (`game/thread_stop.hpp`), which names a thread that does not end in time (CORE-W06) and goes
  on. No `detach()`, no wait without a limit.
- Comments say why, in plain words; a version number only where it helps to find the log of that change.
- Everything logs through `game/log.hpp`: a level (Error, Warn, Info; Debug and Trace only with `developer=1`), an area
  (core, shop, styles, random, convert, fit, ui, update, dev, reload, record) and, for every warning and error, a fixed
  code from `game/log_codes.hpp` (add a new number there and in `docs/logging.md`; never reuse one). Each area has its
  own file in `plugins\ExtendedShops\logs\`; `ExtendedShops.log` holds the header, the core and every warning and error.
  A unit takes its area's sink (`log_text<LogArea::...>` or `log_shop`, `log_styles` ... in `plugin_internal.hpp`).
- A new system or feature gets an area of its own when none fits (a new `LogArea`, its name in `log.cpp`), so a fault
  is found by reading one small file. Rotation, the archive and the mod window's Logs tab pick a new area up by
  themselves; a log file written outside the logger goes beside the ini as `<name>.log` and the Logs tab lists it.

## Versions and releases
- Versions follow [Semantic Versioning 2.0.0](https://semver.org). A release is `MAJOR.MINOR.PATCH` and is only set
  when the maintainer releases: MAJOR when something players relied on stops working (old saves, ini keys, files),
  MINOR for new features, PATCH for fixes only. Between releases `kVersion` is a test build: the coming release with
  `-dev.N` behind it (`1.1.0-dev.51`). N is one counter for all builds, never reset: every change that ships raises it
  by one (`1.1.0-dev.51` -> `1.1.0-dev.52`); a change to docs, CI or tools only does not. After release X.Y.Z the next
  build is `X.Y.(Z+1)-dev.N+1` (MINOR or MAJOR is raised at the release, when the maintainer picks the number). Test
  builds get no changelog section of their own.
- Order is SemVer's (`game/semver.hpp`, shared by the mod and the Setup, tested in `tests/tests.cpp`): 1.0.50 <
  1.1.0-dev.51 < 1.1.0 < 1.1.1-dev.52 < 1.1.1. The update check and the auto-update never offer a test build; the
  release workflow only takes `X.Y.Z` that equals `kVersion` and is higher than every earlier release tag.
- Several branches run at once: merge the newest `main` first, numbers only go up, and a build is never put over one
  with a higher number (compare by that order, not as text). On a `kVersion` merge conflict keep one line with the
  new, higher build number.
- What a player notices goes under `## [Unreleased]` in `docs/CHANGELOG.md`, written like game patch notes
  (Nico 2026-12-15, the 1.1.0 section is the model): groups by area, `### General`, `### Shops`, `### Mod Menu`,
  `### Updates and Setup` (a new area only when none fits), then `### Bug Fixes` with bold area bullets and the fixes
  indented under them ("Fixed ..."). One short, factual line per change, no catchy names or slogans, no causes,
  numbers only where they matter: the game shows the notes full screen and a player skims them; details belong in the
  guide. A fix of a bug that only a test build ever had is not listed. Each section opens with
  `### Highlights`, three to six short lines of what matters most; keep it current with each entry. No emojis.
  Under the Highlights stands `Restart needed: yes` or `no`: whether the update can be swapped in by hot reload
  (no: only code that hot reload hands over; yes: new shop tabs or menu entries, game data, the converter, anything
  read once per game). The mod's auto-update reads that line (`plugin/release_info.cpp`); when unsure, say yes.
  At a release the section becomes `## [X.Y.Z] - YYYY-MM-DD` and gets its compare link at the bottom of the file;
  the release notes are that section.
- A release is made only when the maintainer says so: a PR sets `kVersion` to the release number (`1.1.0-dev.N` ->
  `1.1.0`, or a higher MINOR/MAJOR the maintainer picks) and turns `[Unreleased]` into its section, then `release.yml` (manual, a
  draft by default), the maintainer publishes it, `virustotal.yml` adds the scan results to the notes on the tag. The
  next shipped change sets `kVersion` to `X.Y.(Z+1)-dev.N+1`.

## Converter and installer
- `tools/esconvert`: raise `RULES_M` / `RULES_H` / `RULES_A` when a change affects every unit of that kind, add a
  `FIXES` line when it affects some, and raise `CONVERTER_BUILD` whenever the converter changes, or players keep
  their old converted files (the comment above `RULES_M` in `src/main.rs`).
- `tools/installer`: the payload is the release folder (`build.yml` / `release.yml` "Assemble release folder"); a new
  file shipped beside the .asi is added there and to the uninstaller's fixed list for builds copied in by hand
  (installed files are removed from `installed.txt`). `runners.ini` (runners, save folders) is read from `main` at
  install time, so a change there reaches players at once; `conflicts.ini` lists mods known to get in the way. The
  mod has `conflicts.ini` built in for its Install page (`.incbin` in `plugin/install_check_lists.cpp`; `build.sh`
  compiles a file again when a file it `.incbin`s changed): one list for both, never a copy.
- The Setup and the uninstaller start no hidden shell to do a job Windows' API does (no `cmd ... del`, no
  `powershell -Command`), stay unpacked and unobfuscated and keep their version info complete: virus scanners count
  those patterns (`docs/false-positives.md`, with the texts for false-positive reports).

## Changing a lot at once
- Moving code is its own commit, with no other change in it. After a move, compare the lines of old and new (as a
  multiset): only the lines rewritten on purpose may differ. That check has caught dropped lines that still compiled.
- A commit that only changes layout is listed in `.git-blame-ignore-revs`.
- Whatever changes behaviour is said plainly in the pull request, with what was tested in the game and what was not.

## Keeping the rest in step
- `README.md` / `docs/README.de.md` and `docs/guide.md` / `docs/guide.de.md` say what the mod does; the module table in
  `docs/guide.md` follows the files; `docs/CHANGELOG.md` gets a line for anything a player notices;
  `.github/CONTRIBUTING.md` repeats the rules above for people.
- Known issues are listed in the README and in the guide (both languages): change all four together.
- Planned features stand in the README's "Upcoming features" (`README.md` / `docs/README.de.md`, both together), marked
  as planned, without dates; the mod's page takes the English list. A feature that ships leaves the list.
- The wiki is made from `docs/guide.md` / `docs/guide.de.md` on every push to `main` (`tools/sync_wiki.py`): never edit
  the wiki itself; a new chapter goes into `PAGES` there, in both languages, in the same order.
- The mod's page on GitHub Pages (`docs/site/index.html`, Tailwind in `docs/site/site.css`, the mod's menu elements)
  in the look of GTA VI's loading screens (pictures: `tools/gen_site_art.py` -> `docs/images/site/`, the screenshot
  toned in sunset colours over the whole width, its person cut out in front of it; the logo parts are the maintainer's
  own in `docs/images/site/logo/`, the numbers in their look come from `tools/gen_site_numbers.py`) is built by `pages.yml` with
  `tools/build_site.py` on every push to `main`: version, highlights, known issues
  and upcoming features come from `docs/CHANGELOG.md` and the README by themselves (which releases' notes it shows is set in
  `docs/site/settings.json`, the page's settings the maintainer edits on GitHub); its other texts (features, presets, install) change
  together with the README's.
- The README's and guide's pictures (banner, chapter banners, feature cards, download and page buttons) and the social preview
  come from `tools/gen_github_art.py` (what goes where: `tools/github_art.json`) in the page's look: people and
  backgrounds are the page's scenes, so a new screenshot reaches page, README and wiki the same way. Change the json
  or the script, never a picture by hand; the social preview is uploaded in the repository's settings.
- A new log code, area, ini key or file the mod writes gets its line in `docs/logging.md` or the guide's tables.
- No names of outside contributors in code, commits, the changelog or the docs.
- This file and `.github/CONTRIBUTING.md` change in the same pull request as the layout or rule they describe.

## Licence
- ExtendedShops is under the PolyForm Strict License 1.0.0 (`LICENSE`, plain words in `docs/TERMS.md` /
  `docs/TERMS.de.md`) since 1.2.0; up to 1.1.2 it was GPL-3.0. The maintainer owns all of the mod's own code and data.
- Every source file (C++, Rust, Python, shell, JavaScript, .rc) starts with the licence notice, written by
  `tools/licence_headers.py` (run it after adding a file or regenerating a table; the CI's format job checks it). As a
  /* */ block, so the map `grep -m1 '^//'` still shows each unit's own first line. The .asi
  (`plugin/licence_text.cpp`), the Setup and the uninstaller carry LICENSE and the terms built in; keep them in.
- Never add code or data under GPL, LGPL, AGPL or another licence that makes the whole mod take that licence, and no
  code or data whose licence forbids reuse. Permissive parts (MIT, BSD, Apache, OFL ...) go into `third_party/` or
  are named in `docs/THIRD_PARTY_NOTICES.md` with their licence. Ideas, hashes and offsets learnt from others are
  credited there; their code is not copied.
- A contribution from outside is taken only when its author agrees that the maintainer may publish it under the
  mod's licence (`.github/CONTRIBUTING.md`).
- Style kits and their pages come from the game's own kit categories (`tools/gen_appearance_items.py`,
  `tools/style_categories.tsv`), not from other mods' tables.
