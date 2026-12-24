# Maintaining ExtendedShops

What a docs, release, page or wiki change needs to know. The rules of the code are in `CLAUDE.md` (read by every
coding session); this page is read when the work touches releases, the changelog, the installer, the converter's
version, the README, the guide, the wiki, the mod's page, the pictures, issues and labels or the licence.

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
- Branches: `dev` is where work lands, `main` holds only tested states and is what releases are built from. Pull
  requests target `dev`; they are merged once the local build, tests and format check pass, without waiting for the
  CI, which runs on pull requests to `main` only (and on pushes to `main` and tags). A pull request into `dev` does not
  touch `kVersion`: the build that bundles `dev` for a test round raises N by one, in one commit on `dev`. When a
  state of `dev` is tested, `tools/promote_dev.sh` opens one pull request `dev` -> `main` (merged with a merge commit,
  not squashed, so `dev` and `main` keep one history); after it merges, `tools/promote_dev.sh sync` merges `main`
  back into `dev` (needed after a release PR or a direct fix on `main`). A pull request from outside may target
  `main`; it is merged into `dev` first like any other.
- Several branches run at once: merge the newest `dev` first, numbers only go up, and a build is never put over one
  with a higher number (compare by that order, not as text). On a `kVersion` merge conflict keep one line with the
  higher build number and change nothing else in that file.
- What a player notices goes under `## [Unreleased]` in `docs/CHANGELOG.md`, written like game patch notes
  (2026-12-15, the 1.1.0 section is the model): groups by area, `### General`, `### Shops`, `### Mod Menu`,
  `### Updates and Setup` (a new area only when none fits), then `### Bug Fixes` with bold area bullets and the fixes
  indented under them ("Fixed ..."). Each entry is a few factual words, no catchy names or slogans; where it needs
  more, the explanation is folded under it, smaller and in italics (2026-12-19):
  `- <details><summary>Short</summary>`, then `  <sub><i>Explanation.</i></sub>` and `  </details>` on their own
  indented lines (plain text inside, no Markdown links). GitHub folds it, the game's changelog window shows the
  explanation small under the entry (`ui/markdown.cpp`), the page folds it (`tools/build_site.py`), the update
  notice shows only the short text. Related entries go under one heading as one entry, duplicates are merged: a player
  skims the notes; details belong in the guide. A fix of a bug that only a test build ever had is not listed. Each
  section opens with
  `### Highlights`, three to six short lines of what matters most; keep it current with each entry. No emojis.
  Under the Highlights stands `Restart needed: yes` or `no`: whether the update can be swapped in by hot reload
  (no: only code that hot reload hands over; yes: new shop tabs or menu entries, game data, the converter, anything
  read once per game). The mod's auto-update reads that line (`plugin/release_info.cpp`); when unsure, say yes.
  At a release the section becomes `## [X.Y.Z] - YYYY-MM-DD` and gets its compare link at the bottom of the file;
  the release notes are that section.
- A release is made only when the maintainer says so, from `main` after `dev` was promoted: a PR into `main` sets `kVersion` to the release number (`1.1.0-dev.N` ->
  `1.1.0`, or a higher MINOR/MAJOR the maintainer picks) and turns `[Unreleased]` into its section, then `release.yml` (manual, a
  draft by default), the maintainer publishes it, `virustotal.yml` adds the scan results to the notes on the tag. The
  next shipped change sets `kVersion` to `X.Y.(Z+1)-dev.N+1`.
- Before a release one unchanged build passes a last round in the game; nothing is merged after it but docs and
  pictures. It holds, besides buying, removing, saving and loading with both leads: a look through a barber's tabs with
  one lead, then a load of a save that plays the other, and a purchase there within 40 s (both ways). The mod took looks
  of before the load for the new ones (2026-12-23), a sequence no round had held.
- Before a promotion `tools/check_other_mods.py` compares every hook with the public sources of the mods in
  `tools/other_mods.json` (`tools/promote_dev.sh` runs it and stops at something new). A mod that compares a function's
  first bytes at its start switches a feature off when a hook of ours has changed them, as Kerosene's Body Shape did
  with 1.3.0. Read each new place in their source; then move the hook or enter the place under `known` with the reason,
  `"open": true` when it does break something. Only sources that are public are seen: nothing is copied from them, and
  "nothing new" does not replace a round beside the mod. A mod a player reports trouble with is added to the list.

## Converter and installer
- `tools/esconvert`: raise `RULES_M` / `RULES_H` / `RULES_A` when a change affects every unit of that kind, add a
  `FIXES` line when it affects some, raise `kBodyFitHeader` (`src/fit/copies_body.cpp`) when clothes are fitted to
  another body in another way (the copies are then made anew), and raise `CONVERTER_BUILD` whenever the converter changes, or players keep
  their old converted files (the comment above `RULES_M` in `src/main.rs`).
- `tools/installer`: the payload is the release folder (`build.yml` / `release.yml` "Assemble release folder"); a new
  file shipped beside the .asi is added there and to the uninstaller's fixed list for builds copied in by hand
  (installed files are removed from `installed.txt`). `runners.ini` (runners, save folders) is read from `main` at
  install time, so a change there reaches players at once; `conflicts.ini` lists mods known to get in the way and
  `mods.ini` mods known to work with ExtendedShops (both shown on the Overview page; add a mod to `mods.ini` only once
  it was tried together with ExtendedShops). The
  mod has `conflicts.ini` built in for its Install page (`.incbin` in `plugin/install_check_lists.cpp`; `build.sh`
  compiles a file again when a file it `.incbin`s changed): one list for both, never a copy.
- The Setup and the converter window compile a few of the mod's units (`shared` in `tools/installer/build.sh`). After a
  change to one of them run `tools/installer/build.sh` too: nothing on `dev` builds the Setup, so a broken one shows
  only at the release.
- The Setup and the uninstaller start no hidden shell to do a job Windows' API does (no `cmd ... del`, no
  `powershell -Command`; VISE's own installer runs in a minimized window, not a hidden one), carry no second .exe
  inside (the uninstaller is a copy of the Setup), stay unpacked and unobfuscated and keep their version info
  complete: virus scanners count those patterns (`docs/false-positives.md`, with the texts for false-positive reports).
## Keeping the rest in step
- Players' texts (README, guide, page, changelog) are written like a support page or official patch notes: whole
  sentences that say what happens and under which condition ("Play as is disabled while Modmee is loaded."), steps in
  the imperative, one word per thing. No asides, slogans, rhetorical questions or features that "rest" or "look after"
  something.
- `README.md` / `docs/README.de.md` and `docs/guide.md` / `docs/guide.de.md` say what the mod does; the module table in
  `docs/guide.md` follows the files; `docs/CHANGELOG.md` gets a line for anything a player notices;
  `.github/CONTRIBUTING.md` points people to `CLAUDE.md` and this page (it repeats no rules).
- Known issues are listed in the README and in the guide (both languages): change all four together. Only confirmed
  faults of this mod that are still there; faults of other mods and single unproven reports stay out.
- Planned features stand in the README's "Upcoming features" (`README.md` / `docs/README.de.md`, both together), marked
  as planned, without dates; the mod's page takes the English list. A feature that ships leaves the list.
- The wiki is made from `docs/guide.md` / `docs/guide.de.md` on every push to `main` (`tools/sync_wiki.py`): never edit
  the wiki itself; a new chapter goes into `PAGES` there, in both languages, in the same order.
- The guide's tables of NPC clothing racks (between the `npc-racks` marks, both languages) are written by
  `tools/gen_npc_garments.py` when it gets the `docs` folder as its last argument: run it so, never edit them by hand.
  The stores' English names there are in `tools/store_names.tsv`.
- New NPC styles go into the tables with `tools/add_store_styles.py` (it only adds; `gen_npc_styles.py` drops what other
  tools put in), then `gen_item_names.py`. A tattoo kit category no studio sells gets its name in
  `tools/tattoo_category_names.txt` first, and `gen_npc_tattoo_rows.py` picks the studio row.
- After every change of `src/generated/npc_garments.hpp` run the tools that read it: `gen_garment_groups.py` (one tile
  per cut), `gen_garment_copies.py` (copies and empty pieces left out; needs all the per-model kit files and the runtime
  hashes data) and
  `gen_jacket_rack_places.py` (what hangs on the jacket racks without being a jacket),
  `gen_item_names.py` (a garment type without a name goes into `tools/item_names/type_names.tsv`), and last
  `gen_garment_prices.py` (what each piece costs, after who wears it; it also reads the cuts).
- The mod's page on GitHub Pages (`docs/site/index.html`, Tailwind in `docs/site/site.css`, the mod's menu elements)
  in the look of GTA VI's loading screens (pictures: `tools/gen_site_art.py` -> `docs/images/site/`, a
  screenshot of an empty place toned in sunset colours over the whole width, a person from another screenshot cut out in
  front of it: `place-*.jpg` and `person-*.jpg` in `docs/images/shots/`, never a place with someone painted out of it; the logo parts are the maintainer's
  own in `docs/images/site/logo/`, the numbers in their look come from `tools/gen_site_numbers.py`) is built by `pages.yml` with
  `tools/build_site.py` on every push to `main`: version, highlights, known issues
  and upcoming features come from `docs/CHANGELOG.md` and the README by themselves (which releases' notes it shows is set in
  `docs/site/settings.json`, the page's settings the maintainer edits on GitHub); its other texts (features, presets, install) change
  together with the README's.
- The README's and guide's pictures (banner, chapter banners, feature cards, download and page buttons) and the social preview
  come from `tools/gen_github_art.py` (what goes where: `tools/github_art.json`) in the page's look: people and
  backgrounds are the page's scenes, so a new screenshot reaches page, README and wiki the same way. Change the json
  or the script, never a picture by hand; the social preview is uploaded in the repository's settings.
- Languages: `languages/<code>.po`, one file each, built into the mod by `tools/update_languages.py`; the CI checks that
  they match the code. How to translate and how to mark texts: [translating.md](translating.md).
- A new log code, area, ini key or file the mod writes gets its line in `docs/logging.md`, `docs/notes/log-codes.md` or the guide's tables.
- No names of outside contributors in code, commits, the changelog or the docs.
- `CLAUDE.md`, this file and `.github/CONTRIBUTING.md` change in the same pull request as the layout or rule they describe.
- `.github/workflows/scam-comments.yml` hides comments of strangers that hold a command which loads and starts a program
  (`tools/hide_scam_comment.py`, rules and `--test` in it). A wrongly hidden comment: "..." > Unhide. A new trick gets a
  rule and a made-up example there, never the real command.

## Issues, labels and milestones
- Every issue gets one kind (`bug`, `feature request`, `documentation`, `question`), one or two `area: ...` and, while it
  is open, at most one `status: ...`. The issue forms set the kind and `status: needs triage`.
- `status: needs triage` (new) -> `needs info` (waits for the reporter) or `confirmed` (reproduced or cause found) ->
  `fix in dev` (merged into `dev`, not released). The label comes off when the issue is closed.
- `crash` for crashes and freezes; `priority: high` only for crashes, lost saves and lost styles.
- An issue closed without a change says why: `duplicate` (with the number of the other one), `wontfix` or `invalid`.
- A milestone is the next release and holds the bugs meant for it. A wish gets one only once it is announced under
  "Upcoming features". The milestone is closed with the release; what is left moves to the next one.
- An issue with `fix in dev` is closed when the release with the fix is out, not at the merge: pull requests into
  `dev` name the issue without "Fixes" or "Closes".
- A comment that wants readers to run a command or load a file from a strange site is a scam: never run it or open its
  links, never quote the command, delete the comment and report the account to GitHub.
- Questions belong in the Discussions. Security problems come in privately ([SECURITY.md](../.github/SECURITY.md)).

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

## Build in full
- `./build.sh` builds `build/ExtendedShops.asi` (MinGW-w64, posix threads). It compiles only what changed, several
  files at a time: a few seconds after a small change, about two minutes from nothing. `./build.sh clean` starts over.
- The build must stay free of warnings. The version is `kVersion` in `src/plugin/plugin_main.cpp`.
- `tests/run.sh` builds and runs the tests of the units that need no game (needs Wine on Linux; the CI runs them on
  Windows). Their sources are listed in `tests/sources.txt` (CMake reads it too). A unit that can be tested without the
  game gets its test there.
- `tools/format.sh` formats the hand-written C++ with clang-format 18 (`.clang-format`); the CI fails on unformatted
  code. Run it before every commit that touches C++.
- `CMakeLists.txt` builds the same thing for editors (`compile_commands.json`); `build.sh` is the build that counts.
- `tools/esconvert` (Rust): `cargo build --release`. Scripts in `tools/`: `pip install -r tools/requirements.txt`.
- The CI (`.github/workflows/build.yml`) has four jobs: build, tests, format, reports (cppcheck and clippy findings
  in the run summary). Actions are pinned to a commit, not to a tag. `build` also runs the converter's tests
  (`cargo test`). `release.yml` runs both sets of tests first and publishes nothing when one fails. The Linux runner and
  Rust version of the builds are pinned in both files: raise them on purpose, in both together.

## Repository layout in full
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

## Finding your way in full
- One unit per job. Every header starts with a comment that says what its unit is for:
  `grep -m1 '^//' src/*/*.hpp` prints the whole map. The table "How it works" in `docs/guide.md` groups them.
- Read the header before the .cpp, and search (`grep -n`) for a function instead of reading a whole file.
- A module too big for one file is split into units named `<module>_<part>.cpp` with one `<module>_internal.hpp`
  that declares only what more than one of them uses: `kept_styles*` (twenty-seven units; what the former kept_styles.cpp parts share in `kept_styles_parts`), `body_fit*` (namespace `extshops::body_fit_parts`), `plugin_*` (namespace
  `es_plugin`), `native_hooks*` (namespace `extshops::shop_hooks`), `recorder*` (namespace
  `extshops::recorder_parts`). A function or variable only one unit needs lives in that unit's
  unnamed namespace and is not declared in the header.
- What we learned about the game (hashes, offsets, call orders) is in `docs/notes/`, one file per topic, indexed in
  `docs/modding-notes.md`; a new finding goes into its topic's file (a new file and an index line for a new topic).

## The longer form of some code rules
`CLAUDE.md` says these in short; here they stand in full, with their examples and paths.

- The mod's own windows share one look, the mod page's (dev.422): colours and shapes (HUD panels with cut corners,
  slanted plates and chips, switches, key caps, marker titles) come from `ui/ui_look.hpp`, never drawn again in a unit;
  their pictures (icon, logo, step numbers, shop tile `assets/logo/tile_256.png`, pause icon) are made by
  `tools/gen_gui_art.py` (`generated/gui_art.hpp`; `PAUSE_ICON` picks the pause icon). The mod window's drawing is
  `ui/mod_gui_draw.cpp`; it redraws only on a change (no animation, no timer redraw).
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
- A developer tool that lives beside the feature it checks is switched off in `plugin/config.cpp` unless
  `developer=1`, is described in its own page under `docs/` and never in the player's guide or the changelog: it is
  not part of a release. (The copy check started as one; since dev.150 it is the players' page Styles.)
- A style that looks exactly like another is offered once (`shop/style_copies.hpp`): proven copies leave the mod
  through `tools/gen_identical_styles.py` (`generated/proven_copies.hpp`, only where the data proves the look), groups
  marked "same" in `copy_check.txt` are cut to their first style, a game item always stays. Code that offers or rolls
  NPC styles skips `is_left_out_copy`; the style tables keep the copies so every style keeps its number.
- A search through the game's memory never runs whole in one tick: it walks a little per tick under a time budget
  (`search_add_record_type_step`: ~1 ms while nothing waits on it), and a place known from earlier logs is tried
  first, checked by a hash, before the full walk. Such a walk asks `VirtualQuery` once per region and remembers where
  the region ends (inside a large region one query costs milliseconds: a query per step made the game stutter for
  minutes, dev.53); single places in it are read with `ReadProcessMemory`. A research probe for such things lives in
  `dev/`, runs only with `developer=1`, costs nothing once its answer is known, and is removed when it has given it;
  what it proved goes into its topic in `docs/notes/`.
- Hot reload: VISE shuts the old copy down, then loads the new one. Hooks come back by themselves, memory does not:
  state a shop visit needs goes into the hand-over (`plugin/hot_reload.hpp`, `styles/kept_styles_handover.cpp`).
  The game's data the old copy changed stays changed (the shop trees): a step that edits it must find its own nodes
  there and never copy them (`made_by_mod` in `shop/shop_tabs.cpp`). An open shop menu is redrawn by one tile hop.
  Whatever holds something taken off a body or owed back to a look (the own hair under the tied-back hair, what a
  remove tile's preview took off, own hair a removal still owes, NPCs given other styles for the shop) is handed over
  in the same change that adds it: its list goes into `shop_visit_state` / `take_shop_visit_state` and its count into
  the reload line. A reload in the middle of a visit is a normal case (auto-update, every test build).
