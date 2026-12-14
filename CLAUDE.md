# ExtendedShops: notes for whoever works on the code

## Build
- `./build.sh` builds `build/ExtendedShops.asi` (MinGW-w64, posix threads). It compiles only what changed, several
  files at a time: a few seconds after a small change, about two minutes from nothing. `./build.sh clean` starts over.
- The build must stay free of warnings. The version is `kVersion` in `src/plugin_main.cpp`.
- `tools/esconvert` (Rust): `cargo build --release`.
- `tests/run.sh` builds and runs the tests of the units that need no game (needs Wine on Linux; the CI runs them on
  Windows). A unit that can be tested without the game gets its test there.
- `CMakeLists.txt` builds the same thing for editors (`compile_commands.json`); `build.sh` is the build that counts.

## Finding your way
- One unit per job. Every `src/*.hpp` starts with a comment that says what its unit is for:
  `grep -m1 '^//' src/*.hpp` prints the whole map. The table "How it works" in `docs/guide.md` groups them.
- Read the header before the .cpp, and search (`grep -n`) for a function instead of reading a whole file.
- `kept_styles*.cpp` is one module in ten units; `kept_styles_internal.hpp` declares what they share. The same for
  `plugin_*.cpp` (entry point, settings, menu pages) with `plugin_internal.hpp`, and for `native_hooks*.cpp` (shop
  lists, shop tree tabs, UI hooks, logo) with `native_hooks_internal.hpp`; engine hooks are put in place
  by a `hook_*` function beside their detours, and `install_hooks` calls those in order. A function or variable only one
  unit needs lives in that unit's unnamed namespace and is not declared in the header.
- `kept_styles_tick` (kept_styles.cpp) is a list of named steps; a new job there becomes a new step, not more
  lines in the tick.
- Headers named in `docs/guide.md` as generated tables come from the scripts in `tools/`: change the script, not the
  table.
- What we learned about the game (hashes, offsets, call orders) is in `docs/modding-notes.md`.

## Rules of the code
- Shop items follow the game's own flow (buy, mark, save, remove). No separate paths of the mod's own.
- Never drop a feature or content to get around a bug.
- Test triggers (`*.request` files) only work with `developer=1` (`dev_triggers.hpp`).
- State files are written to `<name>.tmp` and then moved over the old file.
- Game memory is only read after `readable()` (`game_image.hpp`); text goes through `narrow()` / `wide()`
  (`text.hpp`); shared state is guarded by `SafeMutex` (`safe_lock.hpp`).
- Comments say why, in plain words; a version number only where it helps to find the log of that change.
- Keep `README.md` / `README.de.md` and `docs/guide.md` / `docs/guide.de.md` in step with what the mod does, and the
  module table in `docs/guide.md` in step with the files.
