# ExtendedShops: notes for whoever works on the code

The rules of the code. Releases, the changelog's form, versions in detail, the installer, the converter's version,
README, guide, wiki, the mod's page, pictures, issues and labels, the licence: [docs/maintaining.md](docs/maintaining.md), read it
when the work touches one of them.

## Build, test, format
- `./build.sh` builds `build/ExtendedShops.asi` (MinGW-w64, posix threads), only what changed; `./build.sh clean`
  starts over. No warnings. The version is `kVersion` in `src/plugin/plugin_main.cpp`.
- `tests/run.sh` runs the tests of the units that need no game (Wine on Linux). A unit testable without the game
  gets its test there.
- `tools/format.sh` (clang-format 18) before every commit that touches C++; the CI fails on unformatted code.
- `tools/esconvert` (Rust): `cargo build --release`. Scripts: `pip install -r tools/requirements.txt`.
- New source file or regenerated table: run `tools/licence_headers.py` (the CI checks the notice).

## Finding your way
- `tools/code_map.sh [module|file ...]` prints each unit's first header line and its functions with line numbers.
  Start there, then read the header before the .cpp and `grep -n` for a function instead of reading a whole file.
- `src/<module>/`: `plugin/` entry, ini, menu pages, update; `shop/` what the shops list and sell; `styles/` bought
  styles and their life; `fit/` fitting styles to the body; `ui/` the mod's own window, messages, input; `game/`
  access to the game and shared helpers; `dev/` research and developer tools; `generated/` tables written by
  `tools/` scripts (change the script, never the table; not formatted by hand). A new file goes into its module.
- A module too big for one file: units `<module>_<part>.cpp` and one `<module>_internal.hpp` that declares only what
  more than one part uses (`kept_styles*`, partly in `kept_styles_parts`; `body_fit*` in `body_fit_parts`; `plugin_*`
  in `es_plugin`; `native_hooks*` in `shop_hooks`; `recorder*` in `recorder_parts`; all under `extshops`). What one
  unit alone needs lives in its unnamed namespace.
- What we learned about the game (hashes, offsets, call orders): `docs/notes/<topic>.md`, indexed in
  `docs/modding-notes.md`; read only the topic you need. Logs: `docs/logging.md`;
  `tools/logsum.py` sums up a session's warnings and errors, `tools/logq.py` searches the developer recorder.
- Repository root: only what a tool looks for there; everything else in a folder. A file nothing uses any more is
  deleted in the change that stops using it.

## Names
- Files `snake_case`, a .cpp and its header share the name; a split module's parts start with the module's name.
- Functions and variables `snake_case`; a function is a verb phrase for what it does (`put_back_missing_kept_style`);
  a bool reads as a statement (`is_...`, `has_...`, `..._ready`). Types `PascalCase`, constants and enumerators
  `kPascalCase`, globals `g_snake_case`, macros (rare) `UPPER_CASE`.
- Game addresses `k<What>Rva`, checked bytes `k<What>Code`, detour `detour_<what>`, original `g_orig_<what>`,
  installer `hook_<what>`. No guessable abbreviations, no Hungarian prefixes. English everywhere.
- Includes name the module (`#include "game/game_calls.hpp"`); a unit's own header comes first.

## How code is written here
- Short functions. A long job is a list of named steps (`kept_styles_tick`, `on_tick`, `install_hooks`); a new job is
  a new step (a step that returns true ends the tick). The same lines twice become one function, the same struct
  twice one header. No new global where a parameter or a struct of the unit does.
- Engine hooks are installed by a `hook_*` function beside their detours, called in order by `install_hooks`; every
  hook checks the first bytes of its target first.
- Other mods compare the first bytes of a game function at their start and switch a feature off when a hook changed
  them. So a new engine hook goes in behind the first 16 bytes where the code allows it
  (`game/body_control_stub.cpp`), only once its feature is used and as late as it can. `tools/check_other_mods.py`
  reports a new hook on a function's start; one that has to be there goes under `at_start` in
  `tools/other_mods.json`, and the pull request says why.
- A detour made once per entry of a table (a template over the site number) only passes its number and its caller
  on to one shared function; the work is never in the template (190 copies of one body were 2.3 MB and a minute
  of every build).
- Shop items follow the game's own flow (buy, mark, save, remove), no separate paths of the mod's own.
- The mod puts its styles on only at its own events (load, character switch, a swap mod giving the lead another look
  (the head kit changes on the same ped), purchase, its own dressing and the one check a moment after it). Nothing
  checks on a timer whether they are still on; a look the game or a shop sets afterwards stays (2026-12-15). Another mod's look keeps what it put in, but bought styles whose slot it left
  empty go into it before it is applied, else back on right after (issue 309, 2026-12-17). A slot it filled with
  its own style is that mod's from then on (`g_other_mod_slots`, unequipped in the inventory so the save keeps it)
  until the player puts a style there in a shop (2026-12-17). The game keeps them on only through the
  inventory. A kit that must be put on anew stays on until the look holding it is applied again (`g_renew_on_apply`): never take styles off first
  and wait for a load.
- All shops of the game share one menu. What changes its layout or keys goes only to the shops named in
  `shop/shop_menu_kind.cpp` (`menu_kind_of`); every other shop, known or not, stays the game's (issue 903).
- Never drop a feature or content to get around a bug.
- Test triggers (`*.request`), `dev/` tools and Debug/Trace logs only with `developer=1` (`dev/dev_triggers.hpp`);
  the `developer` default in `shop/style_rules.hpp` stays `false`. A developer tool beside a feature is off in
  `plugin/config.cpp` unless `developer=1` and has its own page in `docs/`, never in the guide or changelog.
- A game function is tried in the running game first (call it, read the result from the ped or the log), only then
  wired into a menu or step. New shop tabs or menu entries need a fresh game start.
- Every text a player sees goes through `game/language.hpp` (`tr`, `tr_wide`, `tr_later`; values as `{name}`, whole
  sentences, one `tr` per text); logs and `dev/` stay English. After changing one run `tools/update_languages.py` and
  fill in `languages/de.po` ([docs/translating.md](docs/translating.md)).
- Messages to the player: `ui/notify.hpp`, never a full-screen box. A new setting goes into `ui/mod_gui.cpp` and the
  ini table "Switches" in `docs/guide.md`. The mod's windows take colours and shapes from `ui/ui_look.hpp` and
  pictures from `tools/gen_gui_art.py`; they redraw only on a change.
- Files the mod writes get their place through `game/mod_files.hpp`; a file an earlier version wrote elsewhere gets a
  line in `plugin/folder_migration.cpp` (moved, never deleted). State files go through `game/state_file.hpp`,
  those a player would miss through `game/saved_state.hpp` (warns when a read or write fails).
- Hot reload (auto-update, every test build, also in the middle of a shop visit): hooks come back, memory does not.
  State a shop visit needs, and whatever holds something taken off a body or owed back to a look, goes into the
  hand-over (`shop_visit_state` / `take_shop_visit_state` in `styles/kept_styles_handover.cpp`, its count into the
  reload line) in the same change that adds it. Game data the old copy changed stays changed: find the mod's own
  nodes there (`made_by_mod`), never copy them. An open shop menu is redrawn by one tile hop.
- Sorting players send in becomes the default through `tools/gen_default_category_fixes.py`. A look is offered once
  (`shop/style_copies.hpp`, `tools/gen_identical_styles.py`): code that offers or rolls NPC styles skips
  `is_left_out_copy`; the tables keep the copies. A kit category's kind comes from the game's items in it as the
  appearance table files them, not from the shops' kind names (`by_shop_name_only`).
- The mod API (`sdk/extendedshops_api.h`, `plugin/mod_api*`, docs/mod-api.md) is a stable ABI for other mods: it
  reads, plus `release_slot` (a slot the player emptied in another mod's menu, worked off on the script thread); no
  game calls from the API's threads; never change or remove a field or function, add new ones at the end with a
  higher minor version (check `size` before forwarding a call to another copy's table).
- Network only over HTTPS through `plugin/web_get.hpp`; downloads are checked against GitHub's SHA-256
  (`game/sha256.hpp`); nothing runs without the player's pick. Keep the Setup's `--update-after` working.
- A search through game memory walks a little per tick under a time budget, tries a known place (checked by a hash)
  first, asks `VirtualQuery` once per region (not per step). Research probes live in `dev/`, cost nothing once
  answered and are removed then; what they proved goes into its topic in `docs/notes/`.
- Game memory is read only after `readable()` (`game/game_image.hpp`); text through `narrow()` / `wide()`; shared
  state guarded by `SafeMutex`.
- No try/catch or SEH around game calls. Game calls go through marking wrappers (`game_calls`, `invoke_marked`, never
  `host.invoke_native`), a new detour starts with a `GameCallMark` (string literal names).
- Every thread has a stop signal and is joined at the unload with `join_thread_within` (`game/thread_stop.hpp`). No
  `detach()`, no wait without a limit.
- A close is told from a crash by `game/process_end.hpp`; a guard that must survive a crash (body fit marker) goes
  at a close and stays at a crash. Never treat "no clean unload" alone as a crash.
- A log helper that takes a printf format is a plain variadic function with `[[gnu::format(gnu_printf, ...)]]`
  that builds its line with `format_line` (`game/text.hpp`): the compiler checks every call, and no line is cut.
- Logging through `game/log.hpp`: level, area (one file each in `logs\`; a new system gets its own `LogArea`, named in
  `log.cpp`) and for every warning and error a fixed code from `game/log_codes.hpp` (also in `docs/notes/log-codes.md`,
  never reused). A unit takes its area's sink (`log_text<LogArea::...>`, `log_shop`, ...). A line that can come for every
  item of a list is written once per item or as one summary; research lines are Debug (`dev:`). A hook that sees
  something worth keeping reports it to the recorder (`recorder_trigger`), not to a log of its own.
- Comments say why, in plain words; a version number only where it helps to find the log of that change. History
  belongs in the commit, not in the comment.

## Versions, changelog, docs (short; full rules in docs/maintaining.md)
- Branches: work goes into `dev`, `main` holds only what was tested. Start from `origin/dev`; pull requests target
  `dev` and are merged once `./build.sh`, `tests/run.sh` and `tools/format.sh` pass locally, without waiting for the
  CI (it runs only on pull requests to `main`). `tools/promote_dev.sh` opens the one pull request `dev` -> `main`;
  after it merges, `tools/promote_dev.sh sync` brings `main` back into `dev`. Releases are made from `main` only.
- `kVersion` between releases is `X.Y.Z-dev.N`. A pull request into `dev` leaves it alone; the build that bundles
  `dev` for a test round raises N by one (one number per bundle; docs, CI, tools only: no). Merge the newest `dev`
  first; on a `kVersion` conflict keep the higher number; numbers only go up (SemVer order, `game/semver.hpp`).
  Releases only when the maintainer says so.
- What a player notices: an entry of a few words under `## [Unreleased]` in `docs/CHANGELOG.md`, an explanation
  folded under it where needed; related entries grouped, duplicates merged (patch-notes form, see maintaining.md). A new setting, log code, area or file
  the mod writes: its line in the guide, `docs/logging.md` or
  `docs/notes/log-codes.md`.
  README and guide in both languages change together; never edit the wiki.
- Converter changes raise `CONVERTER_BUILD` (and `RULES_*` / `FIXES`) in `tools/esconvert/src/main.rs`.
- No code or data under GPL/LGPL/AGPL or a licence that forbids reuse; no names of people
  (also not in comments: the date and the reason are enough).

## Changing a lot at once
- Moving code is its own commit with no other change. After a move compare old and new lines as a multiset: only
  lines rewritten on purpose may differ. A layout-only commit is listed in `.git-blame-ignore-revs`.
- Whatever changes behaviour is said plainly in the pull request, with what was tested in the game and what was not.
- This file, `docs/maintaining.md` and `.github/CONTRIBUTING.md` change in the same pull request as the rule they
  describe.
