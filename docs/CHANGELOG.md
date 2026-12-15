# Changelog

All notable changes for players are documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/), and this project adheres to
[Semantic Versioning](https://semver.org/spec/v2.0.0.html). Every released version has a matching entry under
[Releases](https://github.com/iMex6K/ExtendedShops/releases). Test builds between releases (`1.1.0-dev.N`) get no
entry of their own: what they change waits under [Unreleased] for the next release.

## [Unreleased]

## [1.1.0] - 2026-12-15

### Highlights

- Updates in game: a popup offers new versions, they install while you play.
- About 860 more NPC styles, sorted into tabs by kind.
- A tidier mod menu with new Status, Logs and Sort & check pages.
- Many fixes for beards, hair and grillz on the other character, and less stutter.
- A tidy mod folder: your files move into subfolders at the first start, nothing is lost.

Restart needed: yes

### Added

- **Updates in game:** popup at game start (Start update, Later, Open changelog), checked against GitHub's SHA-256.
- **About 860 more NPC styles:** beards, moustaches, beard and hair colours, make-ups, nails and tattoos.
- **Sort & check page:** sort NPC styles into the right tab and find look-alikes, then export your sorting.
- **Status and Logs pages:** what runs right now, this session's errors, the log files.
- **Install page:** says whether the mod is installed so that it runs, or why not.
- **Setup:** backs up your saves, checks every runner folder, finds more larp forks.
- **Logs:** one file per part of the mod, a code for every warning and error, a summary per session.
- **Crash reports** name what the mod was doing at the time.
- **Open the mod folder** on the About page.

### Changed

- **Mod folder:** only the settings and the main log stay at the top; the rest moves into `data`, `converter`, `cache` and `reports` at the first start.
- **Report a problem** packs all logs into one zip and opens the GitHub bug form.
- **Tabs by kind:** NPC hair by length and style, make-up, nails, piercings, beards and colours each in their own tab.
- **Barber hair tabs:** NPC hairstyles are sorted by their main hair and the game's own length, so far fewer land in the wrong tab.
- **Several NPC make-ups at once:** lipstick, eyeshadow, eyeliner, blush and more can be worn together.
- **One of each look:** 336 NPC styles that were exact copies of another style are gone, checked in game.
- **Mod menu:** fewer tabs, two columns, buttons at the top.
- **Remove Mod Styles** at the barber has one tile per kind (hair, beards, make-up).
- Version numbers follow [Semantic Versioning](https://semver.org).
- Old log files of earlier versions are removed, and the logs are quieter while nothing happens.

### Fixed

- **NPCs near the barber** keep their clothes when the mod gives them another hairstyle.
- Browsing hairstyles in a shop no longer freezes the picture for a moment when a style needs its fitted shape, and an NPC style that was not loaded yet shows within a fraction of a second instead of several seconds of the game's own hair.
- **Beards on Lucia** no longer sit too high, reach into her neck or show as a bar in front of the lip.
- **Floating hair plates** and strands in the face on the other character are gone.
- **Hair of the other character** lies on the scalp, also right after buying it at the barber.
- **NPC Hairstyle 245 on Jason:** its short braids no longer hang in his face.
- **Grillz** sit over the teeth again; three invisible NPC grillz show up.
- **Same style on Jason and Lucia:** each wears the version fitted to their own head.
- **No more bald moments** after a game start, a save load or a long look at an NPC hairstyle.
- **Shops no longer buy a tile by themselves.**
- **Removing a style** takes it out of the save you play only, not out of every save.
- **Remove Mod Styles** previews show and take off only their own kind.
- **Brow and lash make-ups** no longer draw a stroke across Jason's cheek.
- **Tattoo studio:** tied-back hair and beard no longer flash between tiles.
- **447 NPC moustache colours** are back in the barber.
- **Other look mods** (for example Modmee) are no longer fought.
- **Less stutter:** after a start or save load, in shop tabs and between tiles.
- **Hot reload** keeps ticks, badges and the open shop menu, and no longer waits on stuck background jobs.
- **No crash** when a converted file is missing or after a game update.
- The controller hold button of the mod's combos (R3, L3, View / Share) is no longer swallowed.

## [1.0.31] - 2026-12-14

### Changed

- When the fitted (converted) styles are off, because their folder is missing or the last session ended while
  they were on, the mod says so in its own dark window in the middle of the screen once the world is up. It stays
  until you press Enter or A; other keys do nothing while it is up.
- Fewer messages on screen: styles put back after loading, after a character switch or after a cutscene, booking a
  random look for the save, and make-ups/nails that could not be cleared now only go into `ExtendedShops.log`.

### Fixed

- No crash after the start when the folder `converted` is missing while the last conversion was cut off: the mod
  no longer uses that run's files, it converts everything anew.
- Bought styles go on again after loading a save, also when another mod (a VISE script or plugin) put a look on
  the player earlier in the session. Before, one such look stopped the mod from putting them back until a restart.
- Picked-up cash, jewelry and other loot are booked again, and valuables can be sold to fences, also after a visit to
  a style shop (issue 150). The mod's own purchase lock is gone (ini `purchase_guard` no longer exists).
- A converted style file the game cannot open no longer crashes the game: the style keeps the game's own model and
  `body_fit_files.log` names the file. If a game session still ends while converted styles are on, the next start
  leaves them off (with a message) instead of crashing again; switching "Use the game's own model for this body
  first" on in the mod's window tries again.
- If the folder with the fitted styles' files goes missing while `converted.txt` still lists them, the game's own
  models are used and the styles are fitted again in the background, instead of a crash at load.

## [1.0.22] - 2026-12-14

### Fixed

- The game no longer crashes while loading a save on the first start after the conversion of the shop styles has
  finished. The mod used to point every converted style of the character at its converted file at once in the
  loading screen; now only the styles the character actually wears switch, once the character is in the game.
- The style conversion finds a game installed straight on a drive (such as `D:\Grand Theft Auto VI`) without
  setting `game_folder` in the ini.

## [1.0.21] - 2026-12-14

### Fixed

- A hairstyle of the game bought at the barber stays on after leaving the shop; the hairstyle worn before no
  longer comes back a few seconds later (issue #146).

## [1.0.20] - 2026-12-14

### Changed

- Tattoo studio, Head & Neck: tying the hair back also takes the beard off for the previews; it comes back with the
  own hairstyle.
- Tattoo studio: no message any more when the camera of an NPC tattoo is changed, and the panel no longer names the
  camera.
- **Fewer messages:** no "Version loaded" message on the first start (the setup window opens then), no message after
  closing the setup, no hint about the style conversion 90 seconds after the start, no "fitting started" message (the
  progress window says it), no message for each style that got fitted and none when a style goes back on after
  fitting. The setup's last page names the pause menu row instead of the VISE menu.
- Random look: the style is **Random** by default (every new look takes another preset).
- Random look: no bald head and no wrong hairstyle after a rolled hairstyle had to wait for its fitted files.
- A hairstyle bought at the barber that first had to be fitted to the body no longer turns back into the own
  hairstyle once the fitted files are in.

### Fixed

- A bought NPC beard (or other style) no longer goes off and on again every few seconds while NPCs are around or a
  conversion runs.
- Tattoo studio, Head & Neck: the hair switch (T / L3) acts at once, also when the visit began with the own
  hairstyle; before, it only showed after moving to another tile.
- A kept random look keeps its hairstyle after saving and loading, also when no barber was visited yet (both
  characters were bald after a fresh install).
- NPC hairstyles know their place in the inventory from the first start, not only after a barber visit.
- A character is never left bald: when no hairstyle is worn outside shops and the random look, the own hairstyle
  goes on.
- A random look kept right after a roll keeps the hairstyle that is on, also when the rolled one was not on yet.
- A bought NPC make-up no longer lies over every other make-up looked at in the barber's preview.
- The notice "New underwear set found" no longer comes again and again for pieces that are in a set already.
- The tattoo studio no longer leaves the character bald when the tied-back hairstyle is the only hair they have.
- A character switched to right after a tattoo studio visit keeps their own hairstyle.
- Lucia's (and Jason's) own eyebrows come back after a random look or make-up with brows of its own, also while
  an NPC brow colour is worn. Before, many make-ups showed her without eyebrows.
- **NPC styles cost money again with prices on** (preset Complete or Immersive): most NPC hairstyles stand on a style
  the game gives away with the Ultimate Edition and were free. Such a style now costs what one of the game's priced
  styles of its kind costs.
- A style looked at in a shop before the game had loaded it is fitted to the body right away, not only after buying.

## [1.0.0] - 2026-12-14

The first public release.

- **Every style in every shop:** barbers, tattoo studios and nail salons sell all hairstyles, beards, hair colours,
  make-up, tattoos, piercings, grillz and nails of the game, not only the few each shop had.
- **Jason and Lucia:** each of them can buy the other one's styles.
- **Over 5,000 NPC styles**, unlocked and converted to fit Jason and Lucia, in their own tabs in the normal shop menus.
- **Fitted to your body:** a converter fits the styles to your character's head and body once, in the background.
- **Random look:** a new look at the push of a button, or in a loop, with your own rules for what may change.
- **Your rules:** a setup on the first start (presets such as Immersive) and the mod's own menu, also from the pause
  menu, for every setting.
- **Feels like the original:** bought styles follow the game's own flow (buy, tick, save, remove) and stay in your save.
- **Off again any time:** "Remove Mod Styles" tiles in the shops, and a setup program with an uninstaller.

[Unreleased]: https://github.com/iMex6K/ExtendedShops/compare/v1.1.0...HEAD
[1.1.0]: https://github.com/iMex6K/ExtendedShops/compare/v1.0.31...v1.1.0
[1.0.31]: https://github.com/iMex6K/ExtendedShops/compare/v1.0.22...v1.0.31
[1.0.22]: https://github.com/iMex6K/ExtendedShops/compare/v1.0.21...v1.0.22
[1.0.21]: https://github.com/iMex6K/ExtendedShops/compare/v1.0.20...v1.0.21
[1.0.20]: https://github.com/iMex6K/ExtendedShops/compare/v1.0.0...v1.0.20
[1.0.0]: https://github.com/iMex6K/ExtendedShops/releases/tag/v1.0.0
