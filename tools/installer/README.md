# ExtendedShops installer

`ExtendedShops-Setup-<version>.exe` is a small Windows program that puts the mod into a GTA VI runner for the
player. It opens with a short logo intro over a blurred in-game shot (a click or key skips it), then one window:
steps on the left, the page in
the middle, and a picture column on the right over the full height, where in-game screenshots change by themselves,
each with a line about a feature (click for the next one, the mouse on it holds it).

1. **Welcome**: what the mod adds, what it needs (a runner on 1.0.2.1 with VISE 0.9.7+), where it was tested and
   that settings are kept.
2. **Folder**: runner folders found on this PC, with a tick box each (more than one can be ticked), plus
   "Add folder" for any other folder and "Search again". Rows are compact (name, Tested/Untested, installed version,
   VISE); **Show details** (top right above the list) adds where the saves are and the whole path (Set or Change save folder is in every row). Each row shows the runner, its path, its VISE version
   (or "No VISE" / "needs 0.9.7"), the installed ExtendedShops version, "Tested" (LarpCity, Vodka: `tested = yes`
   in runners.ini) or "Untested" (other larp forks), "No saves found" and whether the runner is running.
   When a ticked folder lacks VISE 0.9.7+, a tick box (on by default) installs it too. A VISE older than the newest
   on GitHub shows "<newest> is out" next to its version.
3. **Overview**: before anything changes, per ticked runner:
   - what stops the install, in a red box above the list (apart from the yellow notes): the runner or the converter (`esconvert.exe`) running from the
     folder, no write access (with the fix: Program Files needs "Run as administrator", Windows' Controlled folder
     access needs the Setup allowed), too little space for the mod and the save backup. **Install** stays off until
     **Check again** finds nothing in the way, and Install looks once more itself;
   - VISE: installed when missing or too old, and right under its line an **Update VISE to <newest>** tick (on by default) when GitHub has
     a newer one;
   - every other mod in the folder, the way its loader sees it: `.asi` in `plugins\` (VISE), `.luau` in `scripts\`
     (VISE's Luau), `.dll`/`.asi` in `mods\` (larp's own loader), `.asi` next to the runner, and an Ultimate ASI
     Loader (`dinput8.dll`, `version.dll`, ... that would load the mod a second time). Each is shown as works
     ([`mods.ini`](mods.ini)), clashes ([`conflicts.ini`](conflicts.ini), stray copies of the mod, an ASI loader) or
     not tested.
4. **Install**: backs up the runner's saves first (see below), then copies the files and shows a line per file.
   Failed lines say what went wrong.
5. **Check**: opens by itself when the install is done. Per runner: VISE there, switched on and 0.9.7+; every file of
   the installer in place with the right SHA-256; the installed version; other mods known to get in the way
   ([`conflicts.ini`](conflicts.ini)); the save backup; "untested" for runners other than LarpCity and Vodka.
   Red crosses keep the mod from working, yellow "!" lines are notes. "Install log" goes back to step 4,
   "Save backups" opens the backup folder. **Fit NPC styles** goes on to step 6.
6. **Fit NPC styles**: the mod's two fitting settings, the same as on its page Fit NPC styles, written into every
   listed runner's ini: **Fit NPC styles** On/Off (`[Convert] fitting=on|off`) and **When to fit** On
   demand (recommended) / All in advance (`[Convert] fit_mode=as_needed|all`). An ini of an earlier version is moved
   over to the switch once (on when any of its kinds `convert_hair`, ... was on). With All in advance, **Fit all now**
   fits every style here, without the game (on a slow PC this takes a long while, and done in the game it costs
   frames), faces another mod gave a lead included. Per installed runner: the state (not fitted, cut off at N of M,
   fitted, fitted by an older version), the game folder (the mod's `[Convert] game_folder=`, its `game_folder.txt`,
   the usual install places; "Game folder" picks it) and, while it runs, the progress and the time left (from the
   speed of the last five minutes). It runs `converter\esconvert.exe` with every kind, in a job that ends it with the
   window. Closing or Stop keeps what was fitted; the next start, here or in the game, goes on from there. The game
   never fits at the same time: the mod holds `Local\ExtendedShopsGame` (the page then waits), and
   when the game starts during a run it sets `Local\ExtendedShopsConvertHandOver`; the page ends its run and the game
   goes on where it stopped. A finished run tidies up as one in the game does (`convert_tidy.request`).
   Below each runner come the faces another mod gave a lead that the game has seen (`converter\faces\face_<head>.txt`,
   src/fit/face_sets.cpp): the same command as the game's (`--rig`, `--face`, `--face-own faces\own_<rig>.txt`, out
   `faces\<head>\`), after the runner's normal set; a finished set gets `set_done.txt`. A face whose lead's own face
   the game has not written yet can't be fitted.

The same page is a program of its own, `ExtendedShops Converter.exe` (built from `installer.cpp` with
`-DES_CONVERTER_APP`, no mod files inside), in the payload's `plugins\ExtendedShops\converter\` folder, so the
fitting can be started later without the Setup; `esconvert.exe` started without arguments opens it too.

## Newer setup

At the start the installer asks GitHub for the newest release (`releases/latest`: no pre-releases, no drafts). When
that is a higher version than its own (SemVer order, `src/game/semver.hpp`) and lists an
`ExtendedShops-Setup-X.Y.Z.exe`, a popup in the middle of the window offers it, once per run:
"Setup X.Y.Z is available", the release's Highlights, "Release notes" (the release page), **Cancel** and **Update**.
Update downloads the new setup next to this one (or to `%LOCALAPPDATA%\ExtendedShops\Setup` when that folder can't be
written), checks its size and SHA-256 against GitHub's `digest` for the file (only from
`github.com/iMex6K/ExtendedShops/releases/download/`, as the mod's auto-update), starts it with
`--updated-from <old version>` and closes. A failed download or a wrong checksum deletes the file and says so; the
player can try again or go on with this setup. Without internet nothing is shown. Install pressed before GitHub has
answered waits for it up to 5 seconds. No check in the uninstaller, in the command line modes, after an update
(`--updated-from`), with `--no-update-check` or `/skipupdate`, or with this in a `runners.ini` next to the setup:

```ini
[Setup]
update_check = no
```

## Save backup

Before anything is written into a runner folder, the installer copies that runner's saves to
`%LOCALAPPDATA%\ExtendedShops\Save backups\<save folder> <hash>\<date time>\` (with a `from.txt` that says where
they came from). Only the newest three backups of each save folder stay; older ones go to the Recycle Bin. Where a
runner keeps its saves comes from `saves` and `[Save folders]` in [`runners.ini`](runners.ini): larp and its forks use
`<data>\<title id>\saves` and `<data>\<title id>\storage` (both are copied), with `<data>` next to the runner
(LarpCity, CNF-Larp: the folder above `bin`) or `%LOCALAPPDATA%\larp\data` (Vodka). Two runners that share one save
folder get one backup per install run. If a backup fails (a save is in use), nothing is installed into that runner.
If no saves are found, the runner list shows "No saves found" and a **Set save folder** link, and Install asks for
the folder first (once per runner and run): a text field (type or paste, `%ENV%` works), **Browse**, or **Install
without backup**. The data folder, the title id folder in it or `saves` / `storage` itself are all taken; a folder
without saves is refused with a note. The folder is remembered per runner folder in
`%LOCALAPPDATA%\ExtendedShops\Setup\save folders.ini` (`[Runner]` with `runner =` and `saves =`), so the next Setup,
the auto-update and `--install` back it up too, before the `runners.ini` places. When saves are found, the row shows
"Saves in <folder>" and **Change save folder**: the field starts with that folder, keeping it remembers nothing (a moved
runner is still found the usual way), another folder is remembered, and an empty field forgets one set before. A runner installed without a backup gets the orange line in the install log.

## Look

The window has the look of the mod's page ([`docs/site`](../../docs/site)) and its menu window: the frame navy of the
game's loading screens as the ground, the logo with the sun at the top of the sidebar, page titles in marker letters
(Permanent Marker, white with the logo's ink outline, on a pink brush stroke), labels in Anton caps, text in Roboto,
HUD panels with cut corners and a pink mark, slanted plates for buttons and tags, and the current step as a white bar
fading to grey (GTA VI's pause menu). The update popup is a lit panel with the ES icon.

[`make_look.py`](make_look.py) makes what this needs from the page's own files: `fonts/` (Roboto, Anton and
Permanent Marker cut to Latin letters, with their licences), `images/logo.png`, `images/es_icon.png` and
`images/hero.jpg` (the page's hero street with its person, on the welcome page) and `images/app_icon.png` (the .exe's icon). The fonts are read by GDI+ from the .exe
itself; nothing is installed on the PC. The screenshots are made by [`make_images.py`](make_images.py) from the 1.3.0 screenshot set: 8 portrait
crops (600x1104) for the picture column, in the order of `kSlides` in installer.cpp (title + text per picture), and 18
shop shots for the welcome page (`kShopShots`). They are scaled once per size (object-fit: cover for the column, whole
for the shop shots, never stretched) and fade into each other.

## Uninstall

Like other Windows programs, the mod comes with its own uninstaller. The installer writes
`plugins\ExtendedShops\Uninstall ExtendedShops.exe` into each runner folder and lists it in Windows'
**Apps & features** as "ExtendedShops (<runner>)" (per user, under `HKCU\...\Uninstall\ExtendedShops_<hash>`, no admin
rights). The uninstaller is a copy of the Setup itself: a file name with "Uninstall" in it makes it remove instead of
install (no second .exe built into the Setup, which virus scanners count as a dropper).
Started from Apps & features or from the mod folder, it ticks that runner; it can also remove from any other runner
it finds. It runs from a copy in `%TEMP%` (a running .exe can't delete itself); the next start of the Setup or the
uninstaller removes such copies (no hidden `cmd ... del` after the exit: virus scanners count that as malware).
Options:

- **Keep settings and kept styles** (on by default): removes `plugins\ExtendedShops.asi`, the files listed in
  `installed.txt` (and the usual set for builds copied in by hand), the uninstaller, `installed.txt`, the logs and the
  folders the mod fills by itself (`logs\`, `cache\`, `reports\`, `dev\`, `update\`). `ExtendedShops.ini`, `data\`
  and a `logo.png` or `symbol.png` of the player's own stay. Off: `plugins\ExtendedShops\` and
  `mods\stream\ExtendedShops\` go completely.
- **Keep fitted NPC styles** (on by default, only together with the settings): off removes `converter\` and
  `mods\stream\ExtendedShops\`, which can hold several hundred MB.
- **Remove VISE too** (off by default): runs VISE's own `Install-VISE.cmd /uninstall` from the newest release.

Nothing is removed while a program runs from the folder (the game, `esconvert.exe`, the converter window). The saves are
backed up first, as before an install; a failed backup is reported but does not stop the removal, since the uninstaller
does not touch the saves. Everything removed goes to the Recycle Bin. The Apps & features entry and the
uninstaller stay when something could not be removed, for another try.

## VISE

VISE is MIT-licensed (github.com/letilav0/VISE). The installer does not bundle it. When a ticked runner has no VISE
or one older than 0.9.7, it asks the GitHub API for the newest release, downloads the
`VISE-Runner-Bundle-<ver>-windows-x64.zip`, unpacks it (Windows' `tar.exe`, in Windows 10 1803 and later; no PowerShell), checks every
file against the bundle's `SHA256SUMS.txt`, and runs VISE's own `Install-VISE.cmd /install "<runner folder>"` in a
minimized window (not a hidden one). The Overview's **Update VISE** tick does the same for a VISE that works but is
older than the newest; ExtendedShops needs VISE 0.9.7 or newer.
That installer keeps `vise.ini`, user scripts and plugins and writes its own install manifest. A VISE switched off
with `xinput1_4.dll.off` is left alone.

The mod's files are built into the .exe, so it is a single download. `pack_payload.py` stores each with its SHA-256;
the Setup checks them all at start (a damaged download installs nothing) and the Check page compares the written
files by hash. Only one Setup window runs at a time; a second start brings it to the front.

## What it does to a runner folder

- Writes every payload file next to the runner .exe (the `.asi` last, so a plugin watch never loads it before
  its files are in place): `plugins\ExtendedShops.asi`,
  `plugins\ExtendedShops\logo.png`, `symbol.png`, ... (whatever the release folder holds).
- Leaves a `logo.png` or `symbol.png` the player replaced: one that is none of the pictures shipped so far (the hashes
  up to 1.2.1 are in `is_players_own_picture`, later ones in the `picture` lines of `installed.txt`).
- When a file can't be written, puts every file it had replaced back and stops.
- Writes `plugins\ExtendedShops\installed.txt` (`ExtendedShops <version>`) so the next installer knows the version.
- After the game has closed (`--update-after <pid> <folder> <log>`, the mod's auto-update): waits again when the game
  was started anew, also right before the files change, and shows a small sign while it works.
- Never touches files the mod writes itself (`ExtendedShops.ini`, logs, lists): they are not in the payload.
- Moves an old `plugins\AllStyles.asi` (the mod's old name) to `plugins\.disabled\`.
- A plugin the running game holds is renamed to `.old` and replaced, so with VISE's plugin watch the game picks
  up the new build by itself.
- Warns before it replaces a **newer** ExtendedShops with an older one, and leaves those folders unticked.

## Finding runners: `runners.ini`

[`runners.ini`](runners.ini) is the list of runners, where to look for them and where their saves are. It reads
like any game's ini file, one `[section]` per runner:

```ini
[Vodka]
program = vodka.exe                     ; the runner's program, * and ? allowed (larp*.exe)
tested  = yes                           ; "Tested" in the setup; no or left out: "Untested"
saves   = %LOCALAPPDATA%\larp\data      ; its save folder, backed up before each install
```

A key may appear more than once (two programs, two save folders). Three sections are special: `[Search]`
(`folder =` places to look, `subfolder =` looked at below each of them), `[Save folders]` (`folder =` save places
for every runner) and `[Ignore]` (`program =` launchers and tools that are never the runner). Folders may use
`%LOCALAPPDATA%` and other Windows variables, `?:\` (every drive), `*` (any folder name), `<runner>` (the runner's
own folder), `<exe>` (its program name without .exe) and, for a runner a launcher built in
`<launcher>\target\<target>\...` (VILauncher), `<launcher>` and `<target>`.

Before those lines the installer asks the launchers, because a launcher starts the runner with `LARP_DATA_DIR` and
that wins: AmericasLauncher's `config.json` (`VodkaRoot`\data for Vodka from its runners folder, the CNF folders'
`data`) and Vodka's own `launcher-config.json` (`paths.dataDir`). The top of the file explains it again for people.

The installer reads, in this order:

1. the copy built into the .exe,
2. the newest `runners.ini` on the `main` branch of this repository (fetched with a short timeout),
3. a `runners.ini` next to the installer .exe, if there is one.

A section with the name of one read before changes that runner: `tested` is replaced, programs and save folders
are added. So `[Whiskey]` + `tested = yes` in the third file is enough to mark Whiskey as tested.

### Changing runners without a new build

On your own PC: click **Runner settings (runners.ini)** at the bottom left of the Runner folders page. It writes a
starter `runners.ini` with commented examples next to the setup .exe (if there is none yet) and opens it in Notepad.
Save it and press **Search again**. For every player: edit `tools/installer/runners.ini` on `main` (the GitHub web
editor is enough); installers that are already out there read it at their next start.

Besides exact names, the list holds name patterns (`program = larp*.exe`, the same ones VISE's own installer uses).
A pattern match only counts when the program loads `xinput1_4.dll` (so ASUS Aura's service is no "aura*" runner).
A folder with no known name still counts when VISE is in it (`xinput1_4.dll` + `vise_core.dll`), or when a program
of 1 MB or more there loads `xinput1_4.dll` and `d3d12.dll`, as every larp fork does. Runners that are running right
now are always found. "Add folder" stays for everything else.

## Conflicting mods: `conflicts.ini`

[`conflicts.ini`](conflicts.ini) lists files known to get in the way, one `[section]` per problem with `file =`
(relative to the runner folder, `*` and `?` allowed in the file name) and `why =` (what the player reads on the
Check page). It is read the same three ways as `runners.ini`. Only add what is known to clash.

The mod has the same file built in (`src/plugin/install_check_lists.cpp`, `.incbin`): its **Install** page and
`logs\install_check.txt` list the same clashes in the game, and a clash found for the first time is told in a message
to click away. A change here reaches the setup at once (from `main`) and the mod with its next build.

## Mods known to work: `mods.ini`

[`mods.ini`](mods.ini) has the same form as `conflicts.ini`, with `works = yes` in each section; `why =` is optional.
The Overview shows these mods as working with ExtendedShops. It is read the same three ways (built in, `main`, a
copy next to the Setup). Add a mod only once it was tried together with ExtendedShops. The mod itself does not read
this file.

A section with `loader_file =` names another mod loader (ViceHook, Kerosene, ...). The Overview shows a yellow note that
the mod is only tested with VISE; it never stops the install. `loader_mark =` is a text by which a loader is told that
sits beside the runner under a system DLL's name.

## Building

```sh
tools/installer/build.sh            # builds the mod too if needed, payload from build/ + assets/
tools/installer/build.sh dist/bin   # payload = the CI release folder
```

Needs MinGW-w64 (`g++-mingw-w64-x86-64-posix`) and python3 with Pillow (for the icon). Output:
`build/ExtendedShops-Setup-<version>.exe`. The version comes from `kVersion` in `src/plugin/plugin_main.cpp`.
The CI build (`.github/workflows/build.yml`) puts the installer into the build artifact next to the plain files.

## Command line

```
ExtendedShops-Setup.exe --scan out.txt [--offline]   # list the runner folders it finds
ExtendedShops-Setup.exe --install <folder> log.txt [--with-vise]   # back up saves, install, check (no window)
ExtendedShops-Setup.exe --uninstall <folder> log.txt [--remove-settings] [--remove-fitted] [--remove-vise]
```
