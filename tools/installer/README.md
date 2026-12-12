# ExtendedShops installer

`ExtendedShops-Setup-<version>.exe` is a small Windows program that puts the mod into a GTA VI runner for the
player. One window, four steps:

1. **Welcome**: what gets installed and what is needed (a runner on 1.0.2.1 with VISE 0.4.0+).
2. **Features**: a short overview of the mod.
3. **Folder**: runner folders found on this PC, with a tick box each (more than one can be ticked), plus
   "Add a folder..." for any other folder. Each row shows the runner, its VISE version (or "VISE missing" /
   "too old"), an installed ExtendedShops version and whether the runner is running.
   Rows say "tested" (LarpCity, Vodka: `tested` lines in runners.txt) or "should work, untested" (other larp forks).
   When a ticked folder lacks VISE 0.4.0+, a tick box (on by default) installs it too.
4. **Install**: copies the files and shows a line per file. Red lines say what went wrong.

## Uninstall

"Uninstall..." on the first page switches the window to removal. The runner list then ticks the folders that
have the mod. Options:

- **Keep my settings, kept styles and fitted styles** (on by default): removes `plugins\ExtendedShops.asi`, the
  payload files, `installed.txt` and the logs. `ExtendedShops.ini`, the lists and `mods\stream\ExtendedShops` stay.
  Off: `plugins\ExtendedShops\` and `mods\stream\ExtendedShops\` go completely.
- **Also remove VISE** (off by default): runs VISE's own `Install-VISE.cmd /uninstall` from the newest release.

Everything removed goes to the Recycle Bin.

## VISE

VISE is MIT-licensed (github.com/letilav0/VISE). The installer does not bundle it. When a ticked runner has no VISE
or one older than 0.4.0, it asks the GitHub API for the newest release, downloads the
`VISE-Runner-Bundle-<ver>-windows-x64.zip`, unpacks it (Windows' `tar.exe`, PowerShell as fallback), checks every
file against the bundle's `SHA256SUMS.txt`, and runs VISE's own `Install-VISE.cmd /install "<runner folder>"`.
That installer keeps `vise.ini`, user scripts and plugins and writes its own install manifest. A VISE switched off
with `xinput1_4.dll.off` is left alone.

The mod's files are built into the .exe, so it is a single download.

## What it does to a runner folder

- Writes every payload file next to the runner .exe: `plugins\ExtendedShops.asi`,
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
