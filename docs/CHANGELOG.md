# Changelog

All notable changes for players are documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/), and this project adheres to
[Semantic Versioning](https://semver.org/spec/v2.0.0.html). Every released version has a matching entry under
[Releases](https://github.com/iMex6K/ExtendedShops/releases). Test builds between releases (`1.1.0-dev.N`) get no
entry of their own: what they change waits under [Unreleased] for the next release.

## [Unreleased]

### Highlights

- Update popup in game: Start update installs while you play (hot reload), checked against GitHub's SHA-256.
- A tidier mod menu in two columns, new Status, Logs and Sort & check pages; logs split per part, with codes and
  a summary.
- The setup backs up your saves, checks the install and finds more larp forks.
- About 860 more NPC styles in the shops, in tabs by kind (hair length and style, beards, moustaches, hair
  colour families, make-up, nails, piercings); NPC make-ups of different kinds can be worn together; NPC beards no longer reach into Lucia's neck, no hair plates float
  over heads, 447 NPC moustache colours are back.
- Hot reload keeps ticks, Remove Makeup and badges and redraws an open shop menu; no stutter or bald moments after
  a start, and other look mods (Modmee) are no longer fought.

Restart needed: yes

### Added

- **Sort & check in the mod's menu.** A new page lets you put NPC styles into the right tab yourself (hairstyles,
  hair colours, beards, piercings, moustache and beard colours) and find styles that look the same: your character
  wears each one in turn, you answer, your own look comes back when you are done. **Export my sorting** puts both
  lists into one file you can send in, so your sorting can become the default for everyone. About 100 hairstyles and
  hair colours that sat in the wrong tab are already sorted.
- **About 860 more NPC styles.** The game keeps more styles in its own kit store than the mod knew, and some more
  come with NPC models the mod already loads: 163 beards, 11 moustaches, 62 beard colours, 77 hair colours, 129
  make-ups, 5 nails and 194 tattoos are now in the shops next to the other NPC styles of their kind (223 brows too,
  with `npc_brows=1`). Every NPC style keeps the number in its name it had before; the new ones count on after them.
- **Updates in game.** When a newer release is out, at game start a popup in the mod's window asks: **Start update**,
  **Later** (asks again next start) or **Open changelog** (the release notes full screen, laid out as on GitHub; X / square or Tab opens the release page). **Start update**
  downloads the setup, checks it against the SHA-256 GitHub lists for it (a mismatch deletes it), copies your present
  files to `plugins\ExtendedShops\update\backup-<version>` and installs right away: the mod reloads by itself, no
  restart. If the install fails, your old files are put back. Without VISE's plugin watch, or when the release says
  "Restart needed: yes", it installs when you close the game instead. About > Updates has the same buttons (also
  "Install when the game closes"). While you play the mod checks again every 30 minutes (`update_check_minutes`) and
  only shows a small message that points to the menu. **Download new versions at game start** (off at first, also in the
  first-start setup) fetches it on its own; installing always waits for your pick.
- For developers only (`developer=1`; players never see or run it): a recorder of what the game does while you play
  (native calls with what triggered them, scenes marked with Ctrl+F9, the data of every shop tile highlighted),
  searched with `tools/logq.py`. See `docs/logging.md`.
- The setup program backs up your saves before it installs or updates the mod (into
  `%LOCALAPPDATA%\ExtendedShops\Save backups`, the newest three stay). When it finds no saves, it says so plainly.
- After the install the setup checks each runner folder: VISE there and new enough, all of the mod's files in place,
  and other mods known to get in the way (a second copy of the mod, the old AllStyles, ViceHook).
- The setup finds more larp forks: by name patterns (larp*, victory*, vodka* ...), by VISE's files in a folder, and by
  the program itself (one that loads xinput1_4.dll and d3d12.dll like every fork). Runners other than LarpCity and
  Vodka show as untested.
- "Runner settings (runners.ini)" on the setup's Runner folders page opens your own runner list in Notepad, an
  ini file with one [section] per runner: mark a runner as tested, tell the setup where its saves are, add a runner
  or a folder to search, without a new setup.
- Two new pages in the mod's menu. **Status** shows what runs right now (shops, NPC style loader, kept styles,
  random look, conversion, messages ...), the errors and warnings of this session and the newest log lines.
  **Logs** lists the log files with their sizes and can open the log folder, remove old logs or clear them all.
- Logs are split by part of the mod: `ExtendedShops.log` keeps the header (version, runner, game, character,
  settings), the core and every warning and error; each part writes its own file in the new folder `logs`. Every
  warning and error has a fixed code (listed in `docs/logging.md`), the same line many times in a row is written
  once with a count, and `logs\summary.txt` counts each session's lines and codes. It is written when the game
  closes and also at a crash (with where it crashed); a crash it could not see is named at the next start.
- Logs look after themselves: full files and older sessions go to `logs\archive`, which is emptied after 14 days.
  Ini section `[Log]` sets the level and, with `developer=1`, debug and trace lines per part.
- **Report a problem** adds the summary and every part's log to the report file.
- A crash report now says what the mod was doing: the crash line in `ExtendedShops.log` and `logs\summary.txt` name
  the last game function the mod called (or the hook of the mod the game was in) and whether it had come back. The
  same is named when the mod's work hangs, when it is unloaded, and at the next start after a crash the log could
  not see. It costs no measurable time.
- A new **Install** page in the mod's menu says whether the mod is installed so that it runs, or why not: VISE there
  and new enough, the mod's files in place, the fitted styles' files all there, mods known to get in the way (the
  same list the setup uses), and the other mods VISE and the runner loaded. The same goes to `logs\install_check.txt`
  for bug reports. A mod known to get in the way is also told once in a message you click away.

### Changed

- **Report a problem opens a GitHub issue.** About → **Report a problem on GitHub** now packs a report and every
  log of this and the last session into one zip (your Windows user name in paths and the computer name are
  replaced), opens the bug report form in your browser with version and runner filled in, and opens the folder
  with the zip marked; the zip is also on the clipboard. Drag or paste it into the form and submit. The mod itself
  sends nothing.
- **Old log files are cleaned up.** The first start after an update removes log files of earlier versions that
  nothing writes any more (`copy_check.log`, `hot_reload.log`, the old AllStyles logs).
- **Quiet logs while nothing happens.** The switch wheel portrait of the other character is no longer asked for
  twice a second when the game refuses it, the NPC guard writes its minute summary only for the first minute and
  minutes with a clash, and the developer timing lines appear only for a slow second. Shop visits write far fewer
  repeated research lines.
- **One of each look.** 336 NPC styles whose game data is the very same as another style are gone from the
  shops (239 beard and moustache colours, 93 hair colours, 4 hairstyles; the list is in `docs/styles/proven_copies.md`).
  Where the game sells the same look, the game's style stays. A copy you bought or kept before counts as the style it
  copies, so nothing disappears from your character. Groups you call "the same" in Sort & check are cut down to one
  style the same way, in every tab, from the next game start. 15 more hairstyles moved to the tab of their siblings
  (same 3D model), and 138 NPC beard and moustache colours are sorted by the game colour they use.
- **The mod's menu is tidier.** Fewer tabs and nothing hidden at the bottom: most pages now have two columns, with
  the buttons at the top (X / square or Tab changes the column, the other one is drawn faded). Messages moved to Settings, the install
  check to Status; Help is now **Remove styles**, NPC style conversion is now **Conversion**.
- **Tabs by kind.** The NPC hairstyles are no longer in one NPCs tab: **Short**, **Medium** and **Long** (by the
  measured hair length), **Braids**, **Buns**, **Ponytails**, **Dreads**, **Afro** and **Mohawk** stand behind
  Signature. NPC make-up is split into **Lipstick**, **Eyeshadow**, **Eyeliner**, **Blush**, **Brow Makeup**,
  **Lashes** and **Other Makeup**, NPC nails into **Fingernails** and **Toenails**, NPC piercings into **Piercing
  Sets**, **Earrings**, **Nose Piercings**, **Lip Piercings**, **Brow Piercings** and **Other Piercings**. NPC beards and **Moustaches** have a tab each, so do
  NPC beard colours and **Moustache Colors**, and the NPC hair colours are sorted by the game's colour families:
  **Blonde**, **Bleach Blonde**, **Platinum**, **Brown**, **Black**, **Red & Fantasy**, **Other Colors**.
- **NPC make-ups of different kinds at once.** A lipstick, an eyeshadow, an eyeliner, a blush, a brow make-up, lashes
  and one other make-up can be worn together. A new NPC make-up only replaces the one of its own kind; a make-up of
  the game (a whole look) still replaces all of them. In each make-up tab the one worn of that kind has its tick and
  **Remove Makeup** takes off that one; removing brow make-up or lashes gives the character's own brows and lashes
  back.
- Version numbers follow [Semantic Versioning](https://semver.org): this release is 1.1.0 because it adds features.
  Test builds between releases are named like `1.1.0-dev.51`; the update check and the setup never offer them.
- The barber's **Remove Mod Styles** has one tile per kind now: **Remove Mod Hairstyles** (was "Remove all mod
  styles", now hair only), **Remove Mod Beards** and **Remove Mod Make-up** (make-up and brows). A tile reads "Sold Out"
  while you own no mod style of its kind. The entry stands last in the
  barber's list, and Jason's Makeup follows Creative Styles as at Lucia's barber.

### Fixed

- Barber: the hairstyle or beard you look at comes first. NPCs around, also farther away, that wear the same one get
  another for the time you sit there (or none, when nothing fits), so parts of it no longer sit too high or show as a
  bar in front of the lip. When you leave, they get their own look back.
- **Open the log folder** on the Logs page opens `logs\` instead of the mod's folder.
- Barber: staying on an NPC hairstyle for a while no longer leaves you bald. When its fitted file could not come in,
  the hairstyle stayed off for good; now it comes back after at most 10 seconds and is not taken off again.
- Barber: an NPC hairstyle you moved to another category (Fix categories) is now in that category's tab, also when it
  is a variant of another hairstyle (it shows there as its own tile, with the same number).
- Tattoo studio, hair tied back: the beard no longer flashes in at every tile, the own hair no longer flashes away
  with the switch off, and the own hair and beard come back right after the visit instead of up to two minutes later.
  The hair is tied back from the first tile on, not already while the studio's zones are browsed, stays tied
  between tiles and menus, and no bald moment shows when the hair changes.
- Brow and lash make-ups (the game's and NPC ones) on Jason no longer draw a stroke across his cheek: while Lucia or
  people nearby wear the same brows or lashes, Jason shows his own instead, right in the shop preview.
- A shop no longer buys the tile you are looking at by itself: a purchase the game starts without your button press,
  right after the mod redrew the menu or after a click that only brought the game window back, is refused and costs
  nothing.
- Going from tile to tile at the barber no longer makes the game stutter.
- After removing one kind at the barber (for example the beard), the preview of another remove tile no longer
  shows the removed style again.
- The barber's **Remove Mod Hairstyles**, **Remove Mod Beards** and **Remove Mod Make-up** tiles each go by one list
  of what you own of their kind: a style bought in the same visit makes its tile buyable at once (no more "Sold
  Out"), and each tile's preview takes off only its own kind, including styles bought a moment ago.
- A style bought just before the game closed or the mod was swapped in by hot reload is no longer forgotten.
- When both characters have the same hairstyle (or other style), the one you play no longer wears the version
  fitted to the other character's head: Jason's own French Crop after **Remove Mod Hairstyles** sat on him as if it
  was made for Lucia while she kept the same cut, also after an update swapped in while the game runs.
- The NPC hair colour tabs (by colour family) hold the same colours every time a barber is opened; a colour
  stood in two tabs or none before, depending on what the game had loaded. 36 more colours have a fixed family.
- 26 NPC body tattoos of two kinds no studio sells (Alligator, Cherub) were in no tab; they are under the torso now.
- Only looking at a tile of **Remove Mod Styles** without buying it no longer leaves your hairstyle off: what the
  preview took off goes back on when you leave the shop. The preview of each tile shows only its own kind taken off
  (your own hairstyle in place of the mod's), and removing make-up or brows gives back the character's own brows.
- If the mod ever stops working while its random look panel is open, the controller is handed back to the game
  within two seconds instead of staying blocked.
- Shop tabs and their tiles build up without small stutters: the mod no longer checks the whole kit store at once
  while a tab's styles come in, and a check every few seconds no longer asks the game about every item each time.
- Removing an NPC style in a shop, or buying another one in its place, now takes it out of the save you play, as
  the game does with its own items. Your other saves keep what they hold: before, a style removed or replaced in one
  save was gone from every save.
- No more short bald moments: at a game start the NPC styles are renewed in one step (Jason was bald for about 1.5 s,
  the other character standing by for over 3 s), and when a loaded save does not hold your bought NPC hairstyle, your
  own hairstyle goes on with the rest of the look instead of 4 to 8 seconds later.
- Other mods that change your look (for example the Modmee Character Editor) are no longer fought: ExtendedShops no
  longer checks every few seconds whether its styles are still on and puts them back; it dresses only when a save is
  loaded, the character is switched or you buy a style. A look the game or another mod gives you afterwards stays.
- Three NPC grillz that showed nothing in the tattoo studio are visible now: two of them get the colour of the
  game's own grillz, and one lost its look on Jason when it was moved over from Lucia.
- Grillz no longer sit partly behind the teeth: the style converter lays every grill over the teeth of the character
  who wears it, a little in front of them, also the game's own grillz (Lucia's shop grill, Jason's), which partly
  lay inside the teeth. Converted grillz no longer float a few millimetres in front of the mouth. The grillz are
  fitted again once, in the background.
- The mod's install check no longer reports the mod file as misplaced after a hot reload.
- Some NPC hairstyles on the other character no longer hang strands into the face (for example NPC Hairstyle
  340 and 578 on Jason): parts of a style the converter knows only by their position are now tied to their style,
  so they get the fitted shape too. One refit runs by itself after the update.
- Some hairstyles and beards made for the other body no longer leave hair plates floating over the head (most often
  male NPC hair on Lucia: neck parts, lower edges, dread ends). The converter knows more parts of a style by name
  and places parts it cannot name by the parts of the style they lie on. One short refit runs by itself after the
  update.
- Beards and moustaches on Lucia no longer sit 1-2 cm too high in the barber (moustache in the nose, chin and lip
  beard too high). The shop showed a beard before the game had loaded its data, the game then loaded the unfitted
  shape, and the shop kept it for the whole visit. The mod now remembers which files each beard uses and switches
  them to the fitted shape at the first look; a beard that still shows the old shape is taken off the barber's
  preview and shown again once the fitted shape is in. This repair now also runs when only parts of the beard (its
  far-away detail or its main file) still held the old shape, which the barber showed as a line across the nose or a
  beard that moved apart when Lucia turned her head. It also runs for a beard you scroll to later: the barber loads
  a whole page of beards at once, and the ones you looked at afterwards kept the old shape (a moustache as a thin bar
  in front of the lip, a chin beard too high).

- Heavy stutter for minutes after every game start and save load: the mod's search for the game's add record (used
  to save a kept random look) asked Windows about the same memory again for every step it took. It asks once per
  block of memory now and is done within a few seconds.
- Your hairstyle no longer goes missing for a quarter of a minute after a game start or save load: when the look the
  mod loads drops the hairstyle you wore, it goes on again right away.
- Styles you wear switch to the shape for your character in the same load as the rest of the look, instead of
  being taken off and put on again about ten seconds later.
- A character with no hairstyle in the save (the head stayed bare after every load until the mod put the own
  hairstyle on) keeps that hairstyle now: it is marked worn in the inventory, so the save holds it.
- Less stutter in the first minutes in game: the look-up of the converted files and of hairstyle types takes less
  time per frame, and hairstyles whose type cannot be read are no longer tried again every 15 seconds.
- Less noise in the logs: research lines (native call traces, kit words, shop look probe) are developer lines now.
- Less stutter in the first minute in game: the mod's look-up of hairstyle types now stays within a small time budget
  per frame, and a developer probe that kept running in the background was removed.
- Closing the game normally no longer switches converted styles off for the next start ("Converted styles are off
  for now"). The mod now sees how the game ends; only a real crash leaves them off.
- The log and the Status page are no longer filled with "kit ... is not in the kit store" lines (developer mode): each
  kit is written once, as a developer line.
- 447 NPC moustache colours were missing from the barber's Facial Hair Color list. The mod took their kind from the
  five game items that share their category, which the shops file as "creative hair styles", and kept them out as
  hairstyles. They are listed again; the log now writes one warning per category instead of one line per style.
- A shop menu that is open while the mod is hot reloaded moves one tile right and back once the new copy runs, so
  its tiles show their ticks and badges again without leaving the shop.
- Full beards and chin beards of NPC styles no longer reach into Lucia's neck and chin. The style converter took the
  throat and the underside of the jaw for the inside of the head and pushed beard hair in there instead of out (up
  to a seventh of a full beard, 2.5 cm deep). The fitted styles are converted again once, in the background.
- The controller hold button of the mod's combos (R3, L3 or View / Share) no longer gets swallowed: the mod used to
  keep it from the game whenever it was held, so the game often missed the press. Now the game gets it unless a combo
  button is pressed with it. Focus mode (L3 + R3) works again, in the tattoo studio too.
- Less stutter when an NPC tab opens in a shop: the NPC outfits its styles need load a few at a time, the tile
  you are on first, instead of 13-15 in one frame.
- No crash when a single converted file is missing or empty (a virus scanner, a full disk): that style keeps the
  game's own model and is converted again.
- After a game update the fitted (converted) styles switch themselves off with a message instead of crashing the
  game at the start.
- A hot reload of the mod no longer leaves the outfits it had loaded in memory.
- A hot reload or closing the game no longer waits on a stuck background job of the mod (update check, download,
  messages, the controller, developer tools): each is told to stop and waited for a few seconds at most; one that
  does not stop is named in the log (`CORE-W06`) and left behind.
- After a hot reload of the mod (a new version dropped in while the game runs) the shop you are in keeps its
  state: the make-up you just bought keeps its tick and "Remove Makeup", unbought previews still come off, and the
  other character's styles keep their names and badges.
- Less work in the background every few seconds (price entries, black NPC piercings, the kit store check).
- NPC piercings get their silver only when one can be seen (a shop preview, a bought piercing put back on, a shop
  tab's outfits loading) instead of on a timer.
- Less stutter for about ten seconds after the world comes up and after every save load: the mod's background
  search for the inventory's add record (needed to save a kept random look) now takes at most about a millisecond
  of each frame, more only while styles wait to be booked, and it first looks only where the game usually keeps
  it, so it is found within a second or two instead of ten. Reported by an outside contributor.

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

[Unreleased]: https://github.com/iMex6K/ExtendedShops/compare/v1.0.31...HEAD
[1.0.31]: https://github.com/iMex6K/ExtendedShops/compare/v1.0.22...v1.0.31
[1.0.22]: https://github.com/iMex6K/ExtendedShops/compare/v1.0.21...v1.0.22
[1.0.21]: https://github.com/iMex6K/ExtendedShops/compare/v1.0.20...v1.0.21
[1.0.20]: https://github.com/iMex6K/ExtendedShops/compare/v1.0.0...v1.0.20
[1.0.0]: https://github.com/iMex6K/ExtendedShops/releases/tag/v1.0.0
