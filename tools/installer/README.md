# ExtendedShops installer

`ExtendedShops-Setup-<version>.exe` is a small Windows program that puts the mod into a GTA VI runner for the
player. It opens with a short logo intro, then (when `intro/intro.bin` exists) a soft fade into a short in-game
clip, then a soft fade into the window, which keeps the clip's last frame blurred and dark as its backdrop. A click
or key skips the part that is playing. Make the clip with `python3 make_intro.py <video> [--start S --length S]`
(ffmpeg; 1200x700 JPEG frames, 30 fps) and commit `intro/intro.bin`. Then one window: steps on the left, the page in
the middle, and a picture column on the right over the full height, where in-game screenshots change by themselves,
each with a line about a feature (click for the next one, the mouse on it holds it).

1. **Overview**: what the mod adds, what it needs (a runner on 1.0.2.1 with VISE 0.4.0+), where it was tested and
   that settings are kept.
2. **Runner folders**: runner folders found on this PC, with a tick box each (more than one can be ticked), plus
   "Add folder" for any other folder and "Search again". Each row shows the runner, its path, its VISE version
   (or "No VISE" / "needs 0.4.0"), the installed ExtendedShops version, "Tested" (LarpCity, Vodka: `tested`
   lines in runners.txt) or "Untested fork" (other larp forks) and whether the runner is running.
   When a ticked folder lacks VISE 0.4.0+, a tick box (on by default) installs it too.
3. **Install**: copies the files and shows a line per file. Failed lines say what went wrong.

## Look

The window follows the [unslop](https://github.com/heydamir/unslop) rules (CC BY 4.0) with Tailwind colour
tokens: a dark graphite ramp (zinc), one accent (pink-600, the colour of the game's shop menus), 4 px grid,
radius 8 for controls and 12 for cards, sentence case, no gradients, glows, pills or uppercase labels. The
pictures are real in-game screenshots in [`images/`](images): 11 portrait crops (600x1104, about 800 KB), built in as
resources 110..120 in the order of `kSlides` in installer.cpp (title + text per picture). They are scaled once per
size (object-fit: cover, never stretched) and fade into each other.

## Uninstall

Like other Windows programs, the mod comes with its own uninstaller. The installer writes
`plugins\ExtendedShops\Uninstall ExtendedShops.exe` into each runner folder and lists it in Windows'
**Apps & features** as "ExtendedShops (<runner>)" (per user, under `HKCU\...\Uninstall\ExtendedShops_<hash>`, no admin
rights). The uninstaller is the same program built with `-DES_UNINSTALLER`: no mod files, no pictures, about 600 KB.
Started from Apps & features or from the mod folder, it ticks that runner; it can also remove from any other runner
it finds. It runs from a copy in `%TEMP%` (a running .exe can't delete itself) and that copy removes itself at the end.
Options:

- **Keep settings and kept styles** (on by default): removes `plugins\ExtendedShops.asi`, the files listed in
  `installed.txt` (and the usual set for builds copied in by hand), the uninstaller, `installed.txt` and the logs.
  `ExtendedShops.ini`, the lists and `mods\stream\ExtendedShops` stay. Off: `plugins\ExtendedShops\` and
  `mods\stream\ExtendedShops\` go completely.
- **Remove VISE too** (off by default): runs VISE's own `Install-VISE.cmd /uninstall` from the newest release.

Everything removed goes to the Recycle Bin, and the Apps & features entry is removed.

## VISE

VISE is MIT-licensed (github.com/letilav0/VISE). The installer does not bundle it. When a ticked runner has no VISE
or one older than 0.4.0, it asks the GitHub API for the newest release, downloads the
`VISE-Runner-Bundle-<ver>-windows-x64.zip`, unpacks it (Windows' `tar.exe`, PowerShell as fallback), checks every
file against the bundle's `SHA256SUMS.txt`, and runs VISE's own `Install-VISE.cmd /install "<runner folder>"`.
That installer keeps `vise.ini`, user scripts and plugins and writes its own install manifest. A VISE switched off
with `xinput1_4.dll.off` is left alone.

The mod's files are built into the .exe, so it is a single download.

## What it does to a runner folder

- Writes every payload file next to the runner .exe (the `.asi` last, so a plugin watch never loads it before
  its files are in place): `plugins\ExtendedShops.asi`,
  `plugins\ExtendedShops\logo.png`, `symbol.png`, ... (whatever the release folder holds).
- Writes `plugins\ExtendedShops\installed.txt` (`ExtendedShops <version>`) so the next installer knows the version.
- Never touches files the mod writes itself (`ExtendedShops.ini`, logs, lists): they are not in the payload.
- Moves an old `plugins\AllStyles.asi` (the mod's old name) to `plugins\.disabled\`.
- A plugin the running game holds is renamed to `.old` and replaced, so with VISE's plugin watch the game picks
  up the new build by itself.
- Warns before it replaces a **newer** ExtendedShops with an older one, and leaves those folders unticked.

## Finding runners: `runners.txt`

[`runners.txt`](runners.txt) is the list of runner programs and folders to look in. Edit it to add a runner or a
path; the format is explained at the top of the file. The installer uses, all together:

1. the copy built into the .exe,
2. a `runners.txt` next to the installer .exe, if there is one,
3. the newest `runners.txt` on the `main` branch of this repository (fetched with a short timeout).

So a path added here on `main` reaches installers that are already downloaded. Runners that are running right
now are always found.

## Building

```sh
tools/installer/build.sh            # builds the mod too if needed, payload from build/ + assets/
tools/installer/build.sh dist/bin   # payload = the CI release folder
```

Needs MinGW-w64 (`g++-mingw-w64-x86-64-posix`) and python3 with Pillow (for the icon). Output:
`build/ExtendedShops-Setup-<version>.exe`. The version comes from `kVersion` in `src/plugin_main.cpp`.
The CI build (`.github/workflows/build.yml`) puts the installer into the build artifact next to the plain files.

## Command line

```
ExtendedShops-Setup.exe --scan out.txt [--offline]   # list the runner folders it finds
ExtendedShops-Setup.exe --install <folder> log.txt [--with-vise]   # install without a window
ExtendedShops-Setup.exe --uninstall <folder> log.txt [--remove-settings] [--remove-vise]
```
