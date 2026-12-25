<a name="top"></a>
# ExtendedShops: the full guide

<p><a href="../README.md">← Back to the short README</a> · <b>English</b> · <a href="guide.de.md">Deutsch</a></p>

ExtendedShops puts the styles and clothes of GTA VI's NPCs into the game's own shops and lets you
[play as](#play-as) more than 200 story characters. Here is everything about it in one place: installing, features, settings, other mods, help with problems and how it
works inside. The [README](../README.md) is the short version. The
[wiki](https://github.com/iMex6K/ExtendedShops/wiki) has the same text, one page per chapter.

<details open>
<summary><b>Contents</b></summary>

- [Installation](#installation): [Requirements](#requirements) · [Install](#install) · [Updating](#updating) · [Uninstalling](#uninstalling)
- [Your choice](#your-choice): the four presets
- [Features](#features): [In the shops](#in-the-shops) · [NPC styles](#npc-styles) · [Fitted to your body](#fitted-to-your-body) · [NPC clothing](#npc-clothing) · [Play as](#play-as) · [Random look](#random-look) · [Removing the mod's styles](#removing-the-mods-styles-again)
- [Where to find NPC clothing](#npc-clothing-racks)
- [Screenshots](#screenshots)
- [Settings](#settings): [The mod's menu](#the-mods-menu) · [Switches](#switches) · [Texts](#texts) · [Logo and symbol](#logo-and-symbol) · [Files](#files) · [Logs](#logs)
- [Help sort the styles](#help-sorting): [Sort styles](#sort-styles-into-the-right-tabs) · [Find copies](#find-styles-that-look-the-same) · [Send in your sorting](#send-in-your-sorting)
- [Translate the mod](#translate): [Make a translation](#make-a-translation) · [What to watch for](#what-to-watch-for) · [Send it in](#send-in-your-translation)
- [Other mods](#other-mods): [Protagonist Swap](#protagonist-swap) · [Modmee](#modmee) · [Kerosene](#kerosene) · [Wardrobe Studio](#wardrobe-studio)
- [Troubleshooting](#troubleshooting): [The mod doesn't start](#the-mod-doesnt-start) · [Shops and styles](#shops-and-styles) · [Your character](#your-character) · [Get a save back](#get-a-save-back)
- [Known issues](#known-issues)
- [Found a bug?](#found-a-bug)
- [For modders](#for-modders): [How it works](#how-it-works) · [Notes for other modders](#notes-for-other-modders) · [All styles at a glance](#all-styles-at-a-glance) · [Building](#building)
- [Mod API](#mod-api)
- [Credits, license and copyright](#credits-and-license)

</details>

<a name="installation"></a>

<img src="images/readme/section-installation.jpg?v=5" alt="Installation" width="100%">

<p align="center">
  <a href="https://github.com/iMex6K/ExtendedShops/releases/latest"><img src="images/readme/download.png" alt="Download" width="310"></a>
</p>

> [!IMPORTANT]
> **Download:** [**latest release**](https://github.com/iMex6K/ExtendedShops/releases/latest). Take `ExtendedShops-Setup-<version>.exe` (recommended, installs
> everything for you). The `ExtendedShops-<version>.zip` is for installing by hand; the
> setup is in it as well.

> [!WARNING]
> **Back up your saves first.** The setup copies your saves before it installs the mod, see [Install](#install). If
> you install the zip by hand, copy your saves to another folder first.

### Requirements

| | |
|---|---|
| **Game** | GTA VI, Xbox Series build **1.0.2.1**. On other builds the mod does not work: it compares the game's code before every change and leaves it unchanged if it does not match. Single player only |
| **Runner** | A larp-based runner: LarpCity (tested with v1.4-rc.1) or [Vodka](https://github.com/Viztay/vodka-Copia) (tested with 0.7.6). The setup also finds other larp forks and marks them as untested |
| **[VISE](https://github.com/letilav0/VISE)** | **0.9.7** or newer. With an older VISE the mod still loads and asks you to update VISE at every game start. The setup program installs or updates VISE for you |
| **Other mod loaders** | The mod is tested only with VISE. Other loaders such as ViceHook (used by Kerosene) are untested. Using them together with ExtendedShops is at your own risk and can cause bugs, for example with the controller |
| **Optional** | `vise-menu.asi` (comes with VISE): its <kbd>F4</kbd> menu has an entry that opens the mod's menu |
| **Disk space** | Fitted copies of NPC styles are saved to disk. With **On demand** (default) these are only the styles you wear or look at. **All in advance** saves every style and needs much more space |

### Install

1. Download `ExtendedShops-Setup-<version>.exe` from the [latest release](https://github.com/iMex6K/ExtendedShops/releases/latest) and start it.
2. Pick your runner. The setup searches the usual folders. To add another folder, press **Add folder**. On Vodka, pick
   the folder with `vodka.exe`.
3. Check the overview. It lists the other mods in the folder, whether they work with ExtendedShops, and anything that
   prevents the installation: the game is still running, write access is missing, there is too little disk space or
   VISE is too old.
4. Press **Install**. The setup backs up your saves, installs or updates VISE if you want, copies the files and adds an
   uninstaller. At the end it checks the folder.

<details>
<summary><b>Where the save backups go, and what to do when no saves are found</b></summary>

- The backups are in `%LOCALAPPDATA%\ExtendedShops\Save backups`; the newest three per save folder stay. **Save
  backups** on the setup's last page opens the folder.
- If the setup finds no saves, it asks for their folder when you press Install. Type it, paste it or pick it with
  **Browse** (the `data` folder, the number folder in it or `saves` itself). You can also install without a backup.
- **Set save folder** or **Change save folder** in a runner's row does the same at any time. The setup remembers the
  folder.

</details>

<details>
<summary><b>Your runner isn't in the list</b></summary>

Use **Add folder** for a single folder. To have the setup find it every time, open **Runner settings (runners.ini)** on
the Runner folders page, add the runner or a folder to search, save, and press **Search again**.
[How runners.ini works](../tools/installer/README.md#finding-runners-runnersini)

</details>

<details>
<summary><b>Install by hand</b></summary>

1. Download the latest [release](https://github.com/iMex6K/ExtendedShops/releases/latest) (or build it yourself,
   see [Building](#building)).
2. Copy the contents of the `bin` folder into your runner's `bin` folder, the folder with `vise.ini` (on Vodka the
   folder with `vodka.exe`, where VISE goes too):

   ```
   bin\plugins\ExtendedShops.asi                 the mod, loaded by VISE
   bin\plugins\ExtendedShops\logo.png            picture for the tiles of NPC styles
   bin\plugins\ExtendedShops\symbol.png          optional small symbol over the logo
   bin\plugins\ExtendedShops\converter\esconvert.exe       the converter that fits styles to your body
   bin\plugins\ExtendedShops\converter\convert_models.txt  the list of models it converts
   bin\plugins\ExtendedShops\converter\ExtendedShops Converter.exe  fits the styles without the game running
   bin\scripts\ExtendedShops_pause_icon.luau     VISE script: the logo on the pause menu row
   bin\scripts\ExtendedShops\pause_icon.png      its picture
   ```

3. Start the game (see below).

</details>

**First start:** the mod asks how you want to play (see [Your choice](#your-choice)) and writes its settings into
`bin\plugins\ExtendedShops\ExtendedShops.ini`. Then visit a barber, hair salon, nail salon, tattoo studio or clothing
store. NPC styles load when the shop shows them, so a new tab can take a few seconds to fill.

> [!TIP]
> If the mod does not appear in the game, see [Troubleshooting](#troubleshooting).

> [!NOTE]
> **Virus scanner warnings.** A few scanners flag `ExtendedShops-Setup-<version>.exe` and the uninstaller. At our last
> check these were Microsoft Defender (a machine-learning hit, the name ends in `!ml`), SecureAge and Skyhigh. All of
> them were heuristic: the scanner judges how a program behaves and has not recognised known malware. The setup
> carries other programs inside it, writes them into your runner folder and can download VISE from GitHub, and the
> uninstaller deletes itself at the end. It also isn't code-signed, so Windows SmartScreen may ask before it starts.
>
> You can check it yourself: the [source](../tools/installer) is here, [GitHub
> Actions](../.github/workflows/release.yml) builds the release files from it, the release page shows each file's
> SHA-256, and the release notes link the VirusTotal results. If you do not want to run the setup, install the mod by
> hand from the zip. It contains the same files.

### Updating

<p align="center">
  <img src="screenshots/update-popup.jpg?v=2" alt="The mod's update window at game start" width="100%"><br>
  <sub>The mod's update window at game start</sub>
</p>

**In the game:** when a newer release is available, the mod shows this window at game start.

| Button | What it does |
|---|---|
| **Start update** | Downloads the setup from GitHub, checks its SHA-256, backs up your files to `plugins\ExtendedShops\update\backup-<version>\` and installs |
| **Later** | Asks again at the next start |
| **Open changelog** | Shows what's new, full screen. <kbd>X</kbd> / <kbd>□</kbd> or <kbd>Tab</kbd> opens the release page |

- Some updates are installed while the game runs. If the release needs a restart, or VISE's plugin watch is off, the
  update is installed after you close the game. A small window at the top of the screen is shown during the
  installation. Wait until it closes before you start the game again. If you start the game earlier, the update is
  installed the next time you close it.
- If the installation fails, the previous files are restored.
- The same buttons are on the menu page **Settings** under Updates. The [switches](#switches) are `check_updates`,
  `update_check_minutes` and `auto_update`. An update is only installed after you confirm it.

**With the setup:** run it again. It keeps your settings, offers to update itself first and asks before it puts an older
version over a newer one.

**By hand:** close the game and copy the release's `bin` folder over the old files.

> [!IMPORTANT]
> New styles and new menu entries always need a game restart, because the game's item tables can only be extended once per
> session.

<details>
<summary><b>Swapping the mod while the game runs, and version numbers</b></summary>

With `enable_plugin_watch = true` in `vise.ini` you can replace `ExtendedShops.asi` while the game runs, and VISE
loads the new version. Your shop visit continues: make-up you just bought keeps its tick and **Remove Makeup**,
previews you did not buy are removed, and the other character's styles keep their names and badges. An open shop menu
is not updated. Leave the shop and enter it again.

Version numbers follow [Semantic Versioning](https://semver.org), `MAJOR.MINOR.PATCH`: the last number goes up for
fixes, the middle one for new features, the first one for changes that are not compatible with earlier versions. A
test build carries the number of the coming release and a build number, such as `1.1.0-dev.51`, and counts as older
than that release. The update check and the setup only offer releases, never test builds.

</details>

### Uninstalling

1. **Recommended first:** in game, open the mod's menu, go to **Styles** and use **Remove all styles of the mod** for
   Jason and for Lucia. This also takes off NPC clothing and replaces it with clothes of the game that you own. If a
   piece cannot be replaced, the mod shows a message. Then save the game. Without the mod, the game cannot show NPC
   styles and clothes that are still in a save.
2. Close the game and run **Uninstall ExtendedShops** (in Windows under *Installed apps*, or
   `bin\plugins\ExtendedShops\Uninstall ExtendedShops.exe`). It backs up your saves first. Your settings and fitted
   styles are kept unless you choose to delete them. If you installed the mod by hand, delete
   `bin\plugins\ExtendedShops.asi`, the folder `bin\plugins\ExtendedShops\`,
   `bin\scripts\ExtendedShops_pause_icon.luau` and the folder `bin\scripts\ExtendedShops\`.

<a name="your-choice"></a>

<img src="images/readme/section-choice.jpg?v=6" alt="Your choice" width="100%">

On the first start the mod asks how you want to play and offers four presets. **Complete** is preselected on a new
install:

| | Immersive | Complete (recommended) | Lite |
|---|---|---|---|
| **Locked styles** (magazines, chapters, editions, packs) | unlocked | unlocked | unlocked |
| **NPC styles** | in the shops | in the shops | in the shops |
| **The other character's styles** | not in your shops | in your shops, in a tab of their own | in your shops, in a tab of their own |
| **NPC hairstyles** | only those made for the body you play | for both bodies | for both bodies |
| **Prices** | an NPC style costs what the game's own style it is based on costs, NPC clothing what the stores' own pieces of its kind cost | like Immersive | NPC styles and NPC clothing are free |
| **Shop spread** | as in the original game, each shop sells its own fixed part of the styles, so other shops sell other styles | every shop sells everything | every shop sells everything |
| **Fitted to your body** | yes, from your game files, when you wear or look at a style | like Immersive | not fitted: no extra disk space, but more hairstyles, piercings and grillz float or sit in the wrong place |
| **Play as** | only characters you have met | every character | every character |

**Custom** asks you for every setting one by one. You can change the preset and every single setting later in the
mod's menu (pause menu → **ExtendedShops**) or in `ExtendedShops.ini`. Every switch is listed under
[Settings](#settings).

<p align="center">
  <img src="screenshots/menu.jpg?v=6" alt="The mod's menu, opened from the game's pause menu" width="100%"><br>
  <sub>The mod's menu, opened from the game's pause menu: four presets and a page for every setting</sub>
</p>

<a name="features"></a>

<img src="images/readme/section-features.jpg?v=7" alt="Features" width="100%">

### In the shops

The mod adds its styles and clothes to the shop menus of the game, as additional tabs and tiles.

| Shop | What's new |
|---|---|
| **Barber / hair salon** | Every hairstyle, beard, colour and make-up of the game, the NPC hairstyles by length and style (Short ... Mohawk) and a **Variants** tab, NPC hair colours by colour family, NPC make-up, NPC beards and moustaches and their colours, a **Jason** or **Lucia** tab for the other character's styles, **Remove Mod Styles** in the main list |
| **Tattoo studio** | Every tattoo, piercing and grillz, an NPC tab for every tattoo zone and for piercings, the gang face tattoos under Head & Neck, NPC grillz, the other character's tattoos, **Remove Mod Tattoos / Piercings / Grillz** beside Grillz |
| **Nail salon** | Every nail style, plus **Fingernails** and **Toenails** tabs with the NPC nails |
| **Clothing stores** | The clothes only NPCs wear, on the racks of their kind, in all their colours (see [NPC clothing](#npc-clothing)) |

- **Whole shop lists:** every branch sells everything that any shop of its kind sells. With `all_styles_everywhere=0`,
  each shop sells its own fixed part of the new styles instead, as in the original game. You can set this on the menu
  page **Shops** for all shops, for one kind of shop, for a category or for a single tab
- **Locked styles open:** styles that need a magazine, a story chapter, an edition or a pack can be bought from the
  start
- **Both characters' styles:** Lucia's shops also sell Jason's styles, and Jason's shops sell Lucia's. Tabs that only
  the other character's shop has are added: Lucia gets Facial Hair and Shaves, Jason gets Makeup. The other
  character's styles are in a separate tab, **Jason** or **Lucia**
- **Purchases:** you confirm a purchase as with the game's own styles. The tile then shows the game's tick, and the
  style is added to your inventory and your save. An NPC style costs as much as the game style it is based on. You can
  switch prices off
- **Saved with your game:** bought styles are saved like the game's own items. The mod puts them back on after you
  load a save and after a character switch
- **Camera:** previews of NPC styles use the same camera and pose as the game's styles of that kind. For NPC tattoos
  you can choose another camera with <kbd>Page Up</kbd> / <kbd>Page Down</kbd> (D-pad up / down on a controller). The
  mod saves your choice. In the Head & Neck previews, <kbd>T</kbd> (<kbd>L3</kbd>) ties the hair back so that the
  face, neck and ears are visible
- **Hairstyle variants on one tile:** hairstyles with the same 3D model share one tile. Press V (controller: View) to
  switch between the variants. If **Shop tiles** is set to One row, use D-pad up / down

### NPC styles

- **6,401 NPC styles as shop items:** hairstyles, beards and moustaches, hair and beard colours, make-up, tattoos,
  piercings, nails and grillz that the game only puts on NPCs, each next to the shop items of the same kind
- **Tabs:** NPC styles are sorted by kind:

  | Where | Tabs with NPC styles |
  |---|---|
  | Barber, hairstyles | **Short**, **Medium**, **Long**, **Braids**, **Buns**, **Ponytails**, **Dreads**, **Afro**, **Mohawk**, **Variants** |
  | Barber, hair colours | **Blonde**, **Bleach Blonde**, **Platinum**, **Brown**, **Black**, **Red & Fantasy**, **Other Colors** |
  | Barber, beards | One tab each for beards and moustaches, and for their colours |
  | Barber, make-up | **Lipstick**, **Eyeshadow**, **Eyeliner**, **Blush**, **Brows**, **Lashes**, **Other Makeup**. You can wear one of each at once. Brows and Lashes also hold the brows and lashes of all NPCs |
  | Nail salon | **Fingernails**, **Toenails**. You can wear both at once |
  | Tattoo studio, tattoos | **NPCs** in every zone |
  | Tattoo studio, piercings | **Piercing Sets**, **Earrings**, **Nose Piercings**, **Lip Piercings**, **Brow Piercings**, **Other Piercings** |
  | Tattoo studio, grillz | One tab for the game's own and one for the NPC grillz |

- **Grillz in more colours:** every grill design of the game (Panels, Bejeweled, Window Frame, Canine Panels, Gem
  Bejeweled, for Jason and Lucia) in White, Gunmetal, Orange, Pink, Cyan, Lime, Red and Beige, 80 grillz, and 32
  two-tone ones (gold with coloured stones, white with gold stones) in the tattoo studio's NPC grillz tab
- **Variants tab:** NPC hairstyles that use the 3D model of a hairstyle the game sells are in the **Variants** tab.
  The other tabs contain the hairstyles that no shop in the game sells
- **Gang face tattoos:** the NPC face tattoos in the tattoo studio under Head & Neck
- **Names, logo and badge:** every NPC style has a name, such as "Wavy Lob" or "Tourist Lipstick". Its tile shows the
  ExtendedShops logo, and the mod's name is shown where the game shows a pack name. NPC piercings have no metal in the
  game and would be black in the studio. The mod makes them silver
- **Loading:** the game can only show an NPC style while an NPC outfit that contains it is loaded. The mod loads this
  outfit when the style is shown in a shop or worn. No NPC is spawned

<details>
<summary><b>In numbers</b></summary>

| | |
|---|---:|
| **NPC styles as new shop items** | **6,401** |
| &nbsp;&nbsp;Tattoos (the gang face tattoos included) | 3,009 |
| &nbsp;&nbsp;Hairstyles | 1,290 |
| &nbsp;&nbsp;Beard colours | 907 |
| &nbsp;&nbsp;Hair colours | 376 |
| &nbsp;&nbsp;Piercings | 301 |
| &nbsp;&nbsp;Make-up | 219 |
| &nbsp;&nbsp;Nails | 181 |
| &nbsp;&nbsp;Beards and moustaches | 100 |
| &nbsp;&nbsp;Grillz | 18 |
| **Game styles added to shops that did not sell them** (other character's styles, styles no shop sells) | **1,337** |
| **New in the shops, in all** | **about 7,700** |

Plus every magazine, chapter, edition and pack style unlocked, and the brows and lashes of all NPCs (371 brows, 37
lashes; `npc_brows=0` leaves them out). Hairstyles with the same 3D model share one tile, so the hairstyle tabs show
fewer tiles than styles.

**Comparison with the game's own styles:** we compared 4,768 NPC styles with the styles of the game ([style
check](styles/style_check.md); hairstyles added later are not included). **849 are unique**: they have a 3D model or
textures that no style of the game has. **383 are variants**: they use the model of a style the game sells in another
colour, pattern or material. The other 3,536, mostly tattoos, make-up and colours, could not be compared, because the
game files do not show what they look like. The full lists are in [`docs/styles`](styles).

</details>

### Fitted to your body

<p align="center">
  <img src="images/shots/feat-same-hair.jpg?v=3" alt="Jason and Lucia in the same NPC hairstyle" width="100%"><br>
  <sub>Jason and Lucia in the same NPC hairstyle, each fitted to their own body</sub>
</p>

Many NPC hairstyles, beards, piercings and grillz are made for the head of one NPC. On another head they float or are
in the wrong place. The mod reshapes them for Jason's and Lucia's heads and uses your own game files to do so. Jason,
Lucia and NPCs can wear the same style at the same time.

The menu page **Fit NPC styles** has one switch, **Fit NPC styles**, and one choice, **When to fit**:

| When to fit | What happens |
|---|---|
| **On demand** (default, recommended) | A style is fitted when you wear it or look at it in a shop. This takes a few seconds. The tile shows "Being fitted to Jason" (or Lucia) until the style is ready |
| **All in advance** | Every style is fitted once in the background. Fitting pauses while you are in a shop and continues after a game restart. It runs again after an update that improves the fitting |

- **Faces from other mods:** if another mod gives Jason or Lucia a new face, the styles are fitted to that face too
- **Clothes** are not affected by this setting. When you [play as](#play-as) another character, your clothes are
  always fitted to that body
- **Fit all again** (with All in advance) fits every style again. **Delete fitted files** deletes all fitted styles at
  the next game start, including those for other faces and bodies
- **If a style still does not fit,** report it in the shop with <kbd>R3</kbd> + D-pad down or
  <kbd>Ctrl</kbd> + <kbd>Shift</kbd> + <kbd>C</kbd>. The mod then fits it again in four different ways and uses the
  best result

<details>
<summary><b>Fitting every style before you play</b></summary>

On a slower PC, fitting every style takes a long time and lowers the frame rate. You can fit the styles while the game
is closed: use **Fit NPC styles** on the last page of the setup. To open this page later, start `ExtendedShops
Converter.exe` or `esconvert.exe` in `plugins\ExtendedShops\converter\`.

- The page shows the progress and the time left. You can close it at any time. If you start the game before it has
  finished, fitting continues in the game.
- The game folder is read from `game_folder.txt` (written by the mod while the game runs), from `[Convert]
  game_folder=` or from the usual install locations. To choose another folder, press **Game folder**.
- Styles are also fitted to faces from other mods. These faces are listed below the runner after you have used them in
  the game once.

</details>

<details>
<summary><b>Fitted styles are off after a crash</b></summary>

If the game crashes while it loads a fitted style, fitted styles are switched off at the next start and the mod shows
a message. The same happens after two sessions in a row that did not end normally and for which the mod found no
cause. To switch fitted styles on again, press **Use fitted styles again** on the page **Fit NPC styles**. The button
is only shown while they are off. The next version of the mod also switches them on again. After any other crash they
stay on, and the message names the place of the crash.

</details>

### NPC clothing

<table>
  <tr>
    <td width="50%"><img src="screenshots/npc-clothing.jpg?v=3" alt="NPC clothing on a T-shirt rack"><br><sub>NPC clothing on a T-shirt rack</sub></td>
    <td width="50%"><img src="screenshots/npc-clothing-lucia.jpg?v=2" alt="NPC clothing on one of Lucia's racks, here as Jada Watts"><br><sub>NPC clothing on one of Lucia's racks, here as Jada Watts</sub></td>
  </tr>
</table>

- **Selection:** clothing stores sell over 27,800 pieces that only NPCs wear in the original game: 13,991 for Jason
  and 13,836 for Lucia. Every colour and print is counted, identical copies are not. The pieces are on the racks with
  the store's own clothes of the same kind. [Where to find NPC clothing](#npc-clothing-racks) lists every rack and its
  stores
- **Colours:** all colours of a piece share one tile. A color wheel in the corner of the tile means that more colours
  are available. Press <kbd>V</kbd> (controller: View) to switch between them. The line under the name shows the
  current colour
- **Wardrobe:** bought pieces are saved with your game and are available in the wardrobe and in changing rooms. In the
  wardrobe, each group has a shelf named "ExtendedShops" for them, for example Tops > Shirts > ExtendedShops
- **Stores:** by default every store sells all pieces for its racks. If you give the stores their own range on the
  menu page **Shops**, each store only sells pieces that match its style; uniforms and work clothes are then sold at
  thrift stores. To remove NPC clothing from all stores, switch **NPC clothing** off
- **Prices** are within the price range of the store's own pieces of the same kind and depend on the NPCs that wear
  the piece. Clothes of wealthy NPCs cost close to the highest price, work clothes and clothes of poor NPCs cost close
  to the lowest. Colours of the same piece can have different prices. If prices are off (preset Lite), NPC clothing is
  free
- **Taking it off:** put on another piece. **Remove all styles of the mod** in the mod's menu takes off all NPC
  clothing and replaces it with clothes of the game that you own. You keep the NPC pieces you bought
- **Wardrobe Studio:** NPC clothing is disabled while Wardrobe Studio is loaded. Pieces you already bought [can be
  lost from your save](#other-mods)
- **Display errors:** not every piece has been checked in the game. If a piece looks wrong, please [report
  it](#found-a-bug). Collect several pieces with their names in one report

### Play as

<p align="center">
  <img src="screenshots/play-as.jpg?v=3" alt="The page Play as in the mod's menu: a list of the story characters" width="100%"><br>
  <sub>The page Play as in the mod's menu: a list of the story characters</sub>
</p>

You can play as one of more than 200 story characters. Male characters are available for Jason, female characters for
Lucia.

- **Choosing a character:** open the menu page **Play as** and select a character. To change back, select Jason or
  Lucia at the top of the list. **Search** filters the list by name. On a controller, choose the first letter with
  left / right
- **What changes:** face, skin, brows and lashes. If **Body shape and height** is on (default), the body changes as
  well and your clothes are fitted to it
- **What does not change:** clothes, hair, bought styles, weapons, money, save and voice. Your styles are fitted to
  the new face
- **Only characters you have met:** if this setting is on, the list only contains characters you have already met in
  the story. A message appears when a new character is available. It is on in the preset Immersive and off in the
  others
- Your choice is saved per save game, separately for Jason and Lucia
- **Other mods:** Play as is disabled while Protagonist Swap or Modmee is loaded. The page then shows which mod is the
  reason. It works beside [Kerosene](#kerosene), but Kerosene's body sliders then have little or no effect

### Random look

<img src="screenshots/random-panel.jpg?v=3" alt="The random look panel" width="100%">

- **Function:** Random look gives your character a random combination of all styles in the game, free of charge. Your
  own look is saved first and restored when you leave the mode
- **Open:** press <kbd>R3</kbd> + D-pad up, <kbd>Ctrl</kbd> + <kbd>R</kbd> or use the mod's menu. <kbd>B</kbd> /
  <kbd>Esc</kbd> closes it
- **Controls:** select a row with the D-pad or the arrow keys, change its value with left / right and confirm with
  <kbd>A</kbd> / <kbd>Enter</kbd>. <kbd>R3</kbd> + D-pad down or <kbd>H</kbd> hides the panel for screenshots
- **Focus mode:** the mod only uses <kbd>R3</kbd> (or the hold button you set) together with a D-pad button. Focus
  mode (<kbd>L3</kbd> + <kbd>R3</kbd>) works as usual

<details>
<summary><b>Every row of the panel</b></summary>

| Row | What it does |
|---|---|
| **Randomize** | A new look. With **Loop** set (every 3 to 30 seconds) it starts and stops the loop instead |
| **Previous look**, **Save this look** | Returns to the previous look, or saves the current look |
| **Randomizes** | What a new look changes: Everything, Hair, Hair color, Beard, Beard color, Makeup, Tattoos, Piercings, Grillz or Brows |
| **Underwear** | Shows the look in underwear: a studio set or a set of your own |
| **Camera** | Free (the game's camera) or a fixed view for screenshots: Auto, Face, Upper body, Full body, Back, Left side, Right side |
| **Only ES styles** | Uses only the styles that ExtendedShops adds |
| **Style** | **Random** (the default: every new look takes another preset) or one of 15 style presets: Clean, Natural, Balanced, Glam, Bold, Inked, Punk, Wild, Gang, 80s, Hip-hop, Rockabilly, Raver, Biker, Max ink. Opened, it shows what the preset sets, and you can change each: Tattoos, Face tattoos, Piercings, Brows (how often a look gets other brows instead of the character's own), Makeup (how often a look gets make-up) with a chance for each make-up kind of the barber (Lipstick, Eyeshadow, Eyeliner, Blush, Brow makeup, Lashes, Other makeup; one of each at most, so they combine), Grillz, Hair length (Any, Short, Medium, Long; kept separately for men and women; with Any, men mostly get short or medium hair and seldom long), Women's hair (only while you play a man, off by default: On also gives men the NPC hairstyles made for women) and Dreads (Allowed, None, Only dreads) |
| **Categories** | Which kinds "Everything" changes: hair, beard, make-up, every tattoo zone, piercings, grillz. <kbd>X</kbd> / <kbd>Delete</kbd> on a category takes it off immediately |
| **More** | **Better randomness**: a style is not used again for the next 10 to 20 looks. You can also save the bikini you wear as a set |

</details>

### Removing the mod's styles again

<p align="center">
  <img src="screenshots/menu-styles.jpg?v=2" alt="The page Styles of the mod's menu: take the mod's styles off, sort them, start the random look" width="100%"><br>
  <sub>The page Styles of the mod's menu: take the mod's styles off, sort them, start the random look</sub>
</p>

On the menu page **Styles** you can take off all styles of the mod, or all styles of one kind, without visiting a
shop. The shops also have entries for this. `remove_entry=0` removes these entries from the next game start:

| Shop | Entry | Takes off |
|---|---|---|
| Barber / hair salon | **Remove Mod Styles**, in the main list | one kind per tile: **Remove Mod Hairstyles**, **Remove Mod Beards**, **Remove Mod Make-up** (make-up and brows) |
| Tattoo studio | **Remove Mod Tattoos**, **Remove Mod Piercings**, **Remove Mod Grillz**, beside Grillz | one kind each; tattoos and piercings have a second tile that takes off **all** of them, the game's own too |
| Nail salon | **Remove Mod Nails**, a tab | nails |

<p align="center">
  <img src="screenshots/remove-makeup.jpg?v=2" alt="Remove Mod Make-up at the barber" width="100%"><br>
  <sub>Remove Mod Make-up at the barber</sub>
</p>

Highlight a tile to preview your character without these styles. Buy it (free) to take them off.

The game's own **Remove Makeup** at the barber applies to one make-up tab at a time. It is shown in a tab (Lipstick,
Eyeshadow, ...) while you wear a make-up of that tab, and it removes only this make-up.

<details>
<summary><b>What exactly comes off</b></summary>

NPC styles are taken off and removed from the mod's list for this character. This includes NPC styles the mod has no
record of, for example from an older save. The other character's styles are taken off but stay in your inventory. The
game's own styles for your character are only taken off by the second tile in the tattoo studio (**Remove All
Tattoos**, **Remove All Piercings**). You keep them.

</details>

<a name="npc-clothing-racks"></a>

## Where to find NPC clothing

NPC clothing is sold on the racks of the clothing stores, together with the store's own pieces of the same kind
(switch `npc_clothing`). For example, NPC polo shirts are on the T-shirt rack and NPC helmets are on the army cap
rack. Jason's and Lucia's racks only contain pieces made for their body.

- **Accessories** (bags, gloves, hats, glasses, jewellery, watches, masks) are in the first table for each character.
  It lists the rack for each kind and the stores that have this rack. Kinds that the game has no rack for are on the
  rack of a similar kind: gloves are on the bracelet rack, headphones on the hat rack.
- **Clothing and shoes** are in the tables after it. They list every rack by kind, with its stores.
- **Store locations** are in the last table. It lists the areas in which each chain has stores.

The number is the total of NPC pieces for this rack. With `all_styles_everywhere=1`, each of these stores sells all of
them. With `all_styles_everywhere=0`, each store sells about half of the pieces that match its style, and the
selection differs between stores. 247 and most gift shops and gun stores then sell no NPC clothing.

<!-- npc-racks:start (written by tools/gen_npc_garments.py, do not edit by hand) -->
#### Accessories and special pieces for Jason

| What | Hangs on this rack | NPC pieces | Stores with this rack |
|---|---|---:|---|
| Anklets | Chain bracelets | 4 | Dr Froogal; This / That (all 4 stores) |
| Army caps | Army caps | 45 | Chuck's Tackle & Shot; Gellhorn Outfitters; Iron & Oak; Phil's Ammu-Nation; Quickscope; Vice City Firearms |
| Aviator sunglasses | Aviator sunglasses | 164 | Bargain World; De'Luge Swimwear; Nola (all 5 stores); Suburban; The Wonder Whale |
| Bags, backpacks, fanny packs, belt buckles, suspenders | Track jackets (sports stores) | 115 | Endzone (all 4 stores) |
| Balaclavas | Balaclavas | 74 | Aline's Thrift Store; Quickscope; Stock 305; Suburban |
| Bandanas | Bandanas | 77 | Stock 305; Suburban |
| Bangles | Bangles | 77 | Coquina Box; Dock Ring Souvenirs; Dollar Domain; Hamlet Thrift; Island Gifts; Knick Knack Paddle Shack; Sea Swell Gifts; Souvenir Shop; Starboard Souvenirs; Sunshine Sally's; The Wonder Whale; Vice Style |
| Baseball caps | Baseball caps | 1527 | Aline's Thrift Store; Alpha Sports (all 6 stores); Bargain World; Beach Please; Billie's Key Lento Gift Shop; Chuck's Tackle & Shot; Coastal Souvenirs; Dirt Merchants; Dr Froogal; Drip Drops; Endzone (all 4 stores); Eris; Flip Flop House; Gellhorn Outfitters; Gifts A GoGo; Hamlet Thrift; Iron & Oak; Island Dreams; Key Lento Kahuna; King Gator Adventure Golf; Larry's Lagoon; Leroy's; Little Cuba Souvenir Store; Lost Mines Souvenirs; MID (all 3 stores); Nifty Threads Island Wear; Phil's Ammu-Nation; Podium Sports (all 6 stores); Poppers Convenience; Prestige Firearms; Quickscope; Sarena's Bargain Store; Slinger (all 6 stores); Stock 305; Telegraphe; The Rusty Anchor; The Wonder Whale; This / That (all 4 stores); Thrillbilly Mud Club; Trotman's; Urban Legendz; Vice City Firearms; Vice Vinyl; Washed Ashore Souvenirs; Waves; Xero store (Ambrosia); Yard sale (Key Lento); Yard sale (Port Gellhorn) |
| Beaded bracelets | Beaded bracelets | 25 | Aline's Thrift Store; Coquina Box; Dock Ring Souvenirs; Dollar Domain; Island Gifts; Knick Knack Paddle Shack; Sea Swell Gifts; Souvenir Shop; Starboard Souvenirs; Sunshine Sally's; The Wonder Whale; Vice Style |
| Beanies | Beanies | 162 | Alpha Convenience Store (Gellhorn); Bargain World; Dr Froogal; MID (all 3 stores); Suburban |
| Bucket hats | Bucket hats | 138 | A&L Surf Mart; Bargain World; De'Luge Swimwear; Dr Froogal; The Wonder Whale; Urban Legendz |
| Casual watches | Casual watches | 216 | Aline's Thrift Store; Bargain World; Hamlet Thrift; MID (all 3 stores); Nola (all 5 stores) |
| Cat-eye sunglasses | Cat-eye sunglasses | 17 | This / That (all 4 stores) |
| Chain bracelets | Chain bracelets | 71 | Dr Froogal; This / That (all 4 stores) |
| Chain necklaces | Chain necklaces | 129 | De'Luge Swimwear; This / That (all 4 stores) |
| Costumes (animal, demon, hero) and their parts | Zip hoodies | 51 | Aline's Thrift Store; Alpha Sports (all 6 stores) |
| Cowboy hats | Cowboy hats | 59 | Yard sale (Port Gellhorn) |
| Dress watches | Dress watches | 37 | Ferruccio Tucci (all 5 stores); Nola (all 5 stores) |
| Fedoras | Fedoras | 75 | Billie's Key Lento Gift Shop; Little Cuba Souvenir Store |
| Gloves | Beaded bracelets | 142 | Aline's Thrift Store; Coquina Box; Dock Ring Souvenirs; Dollar Domain; Island Gifts; Knick Knack Paddle Shack; Sea Swell Gifts; Souvenir Shop; Starboard Souvenirs; Sunshine Sally's; The Wonder Whale; Vice Style |
| Goggles | Round sunglasses | 40 | Bargain World; Ferruccio Tucci (all 5 stores); MID (all 3 stores); The Wonder Whale; Vice City Firearms; Yard sale (Key Lento) |
| Headbands | Headbands | 151 | Eris |
| Headphones | Beanies | 41 | Alpha Convenience Store (Gellhorn); Bargain World; Dr Froogal; MID (all 3 stores); Suburban |
| Helmets, head lamps, helmet cameras, sports lights | Army caps | 153 | Chuck's Tackle & Shot; Gellhorn Outfitters; Iron & Oak; Phil's Ammu-Nation; Quickscope; Vice City Firearms |
| Holsters, badges, name tags, patches, tool belts, SWAT and protective gear, bandages | Work pants | 218 | Hamlet Thrift; Iron & Oak; Suburban |
| Neck gaiters | Neck gaiters | 45 | Chuck's Tackle & Shot |
| Nipple tape | Swim briefs and bikini bottoms | 2 | De'Luge Swimwear |
| Novelty sunglasses | Novelty sunglasses | 17 | Billie's Key Lento Gift Shop |
| Pendants | Pendants | 117 | MID (all 3 stores) |
| Rectangle glasses | Rectangle glasses | 199 | Stock 305 |
| Rectangle sunglasses | Rectangle sunglasses | 53 | Bargain World; Dr Froogal; Ferruccio Tucci (all 5 stores); Hamlet Thrift; Prestige Firearms |
| Round sunglasses | Round sunglasses | 56 | Bargain World; Ferruccio Tucci (all 5 stores); MID (all 3 stores); The Wonder Whale; Vice City Firearms; Yard sale (Key Lento) |
| Safety glasses | Safety glasses | 36 | Thrillbilly Mud Club |
| Safety sunglasses | Safety sunglasses | 17 | Stock 305 |
| Signet rings | Signet rings | 156 | Bargain World |
| Socks | Sports shorts | 72 | Aline's Thrift Store; Alpha Sports (all 6 stores); Endzone (all 4 stores); Eris; Hamlet Thrift; MID (all 3 stores); Stock 305; Suburban |
| Sports and tactical masks | Sports and tactical masks | 140 | Bargain World; Suburban |
| Square glasses | Square glasses | 96 | This / That (all 4 stores) |
| Square sunglasses | Square sunglasses | 252 | 247 (all 11 stores); A&L Surf Mart; Aline's Thrift Store; Bargain World; De'Luge Swimwear; Dr Froogal; Flip Flop House; MID (all 3 stores); Nifty Threads Island Wear; Nola (all 5 stores); Sarena's Bargain Store; Xero store (Belville) |
| Swimsuits | Swim shorts | 12 | Bargain World; Billie's Key Lento Gift Shop; De'Luge Swimwear; Island Dreams; Key Lento Kahuna; Larry's Lagoon; Lost Mines Souvenirs; MID (all 3 stores); Nola (all 5 stores); The Wonder Whale; This / That (all 4 stores); Thrillbilly Mud Club; Waves |
| Ties, bow ties, cravats | Suit jackets | 76 | Ferruccio Tucci (all 5 stores); Nola (all 5 stores) |
| Towels and shower caps | Swim shorts | 20 | Bargain World; Billie's Key Lento Gift Shop; De'Luge Swimwear; Island Dreams; Key Lento Kahuna; Larry's Lagoon; Lost Mines Souvenirs; MID (all 3 stores); Nola (all 5 stores); The Wonder Whale; This / That (all 4 stores); Thrillbilly Mud Club; Waves |
| Woven bracelets | Woven bracelets | 25 | Hamlet Thrift |
| Wrap sunglasses | Wrap sunglasses | 457 | Bargain World; Chuck's Tackle & Shot; Flip Flop House; Gellhorn Outfitters; Hamlet Thrift; Iron & Oak; Island Dreams; Stock 305; Suburban |
| Wristbands | Wristbands | 13 | Aline's Thrift Store |

#### Clothing for Jason

**Jackets and hoodies**

| Hangs on this rack | NPC pieces | Stores with this rack |
|---|---:|---|
| Baseball jackets | 12 | Aline's Thrift Store; Endzone (all 4 stores); Suburban |
| Blazers | 28 | This / That (all 4 stores) |
| Blousons | 14 | Dr Froogal |
| Bomber jackets | 143 | Eris; Nifty Threads Island Wear; Stock 305; Suburban; This / That (all 4 stores) |
| Chore jackets | 10 | Hamlet Thrift; MID (all 3 stores) |
| Coach jackets | 22 | Endzone (all 4 stores) |
| Denim jackets | 62 | Aline's Thrift Store; Bargain World; Dr Froogal; Hamlet Thrift; Slinger (all 6 stores); Stock 305 |
| Gilets | 82 | Suburban |
| Harrington jackets | 11 | Bargain World; MID (all 3 stores) |
| Hoodies | 131 | Aline's Thrift Store; Alpha Sports (all 6 stores); Drip Drops; MID (all 3 stores); Stock 305; Suburban; The Wonder Whale; Urban Legendz |
| Leather racer jackets | 19 | Dr Froogal |
| Shirt jackets | 10 | This / That (all 4 stores) |
| Suit jackets<br><sub>also Ties, bow ties, cravats</sub> | 188 | Ferruccio Tucci (all 5 stores); Nola (all 5 stores) |
| Track jackets | 37 | Aline's Thrift Store; Eris |
| Track jackets (sports stores)<br><sub>also Bags, backpacks, fanny packs, belt buckles, suspenders</sub> | 115 | Endzone (all 4 stores) |
| Zip hoodies<br><sub>also Costumes (animal, demon, hero) and their parts</sub> | 106 | Aline's Thrift Store; Alpha Sports (all 6 stores) |

**Shirts and tops**

| Hangs on this rack | NPC pieces | Stores with this rack |
|---|---:|---|
| Basketball jerseys | 81 | Aline's Thrift Store; Endzone (all 4 stores); Eris |
| Casual shirts | 444 | Aline's Thrift Store; Alpha Convenience Store (Gellhorn); Bargain World; De'Luge Swimwear; Dr Froogal; Ferruccio Tucci (all 5 stores); Hamlet Thrift; Little Cuba Souvenir Store; MID (all 3 stores); Nifty Threads Island Wear; Nola (all 5 stores); Phil's Ammu-Nation; Slinger (all 6 stores); Suburban; This / That (all 4 stores); Yard sale (Port Gellhorn) |
| Cuban shirts | 282 | Aline's Thrift Store; Bargain World; Nola (all 5 stores) |
| Dress shirts | 252 | Ferruccio Tucci (all 5 stores); Nifty Threads Island Wear; Nola (all 5 stores); This / That (all 4 stores) |
| Duty shirts | 87 | Hamlet Thrift |
| Henley shirts | 27 | This / That (all 4 stores) |
| Polo shirts | 300 | Ferruccio Tucci (all 5 stores); MID (all 3 stores); Nifty Threads Island Wear; Nola (all 5 stores); Suburban; This / That (all 4 stores) |
| Sports base tops | 36 | Eris; Nifty Threads Island Wear |
| Sports jerseys | 66 | Aline's Thrift Store; Endzone (all 4 stores); Eris; MID (all 3 stores) |
| Sweatshirts | 44 | Aline's Thrift Store; Alpha Sports (all 6 stores); Bargain World; Billie's Key Lento Gift Shop; Drip Drops; Eris; Key Lento Kahuna; Larry's Lagoon; Lost Mines Souvenirs; Nifty Threads Island Wear; Slinger (all 6 stores); Stock 305; The Wonder Whale; Urban Legendz; Vice Vinyl; Waves |
| T-shirts | 1159 | 247 (Bayside, Downtown, Millport, Washington Beach); Ajax Gym; Aline's Thrift Store; Alpha Convenience Store (Gellhorn); Alpha Sports (all 6 stores); Bargain World; Beach Please; Billie's Key Lento Gift Shop; Chuck's Tackle & Shot; Coastal Auto Care; Coastal Souvenirs; Coquina Box; De'Luge Swimwear; Delgado & Sons; Dirt Merchants; Dock Ring Souvenirs; Dollar Domain; Dr Froogal; Drip Drops; Dynamix Fitness; Endzone (all 4 stores); Eris; Ferruccio Tucci (all 5 stores); Frontier Adventure Golf; Gellhorn Outfitters; Gifts A GoGo; Hamlet Thrift; Hollow Earth Stall; Iron & Oak; Island Dreams; Island Gifts; Key Lento Kahuna; Knick Knack Paddle Shack; Larry's Lagoon; Leroy's; Little Cuba Souvenir Store; Lost Mines Souvenirs; MID (all 3 stores); Nifty Threads Island Wear; Nola (all 5 stores); Phil's Ammu-Nation; Poppers Convenience; Prestige Firearms; Quickscope; Sarena's Bargain Store; Sea Swell Gifts; Slinger (all 6 stores); Souvenir Shop; Starboard Souvenirs; Stock 305; Suburban; Sunshine Sally's; Telegraphe; The Rusty Anchor; The Wonder Whale; This / That (all 4 stores); Thrillbilly Mud Club; Trotman's; Urban Legendz; Venus Fitness; Vice City Firearms; Vice Style; Vice Vinyl; Washed Ashore Souvenirs; Waves; Xero store (Ambrosia); Xero store (Belville); XYZ Market; Yard sale (Key Lento); Zenith |
| Tactical shirts | 22 | Hamlet Thrift; Iron & Oak |
| Tank tops | 265 | 247 (Emerald Springs, Hamlet, Key Lento, Ocean Beach, Port Gellhorn, West Kalaga, West Vice-Dale County); A&L Surf Mart; Alpha Sports (all 6 stores); Beach Please; Billie's Key Lento Gift Shop; Chuck's Tackle & Shot; Coastal Auto Care; Coastal Souvenirs; De'Luge Swimwear; Dirt Merchants; Dr Froogal; Eris; Ferruccio Tucci (all 5 stores); Gellhorn Outfitters; Gifts A GoGo; Hamlet Thrift; Island Dreams; Key Lento Kahuna; Larry's Lagoon; Leroy's; Little Cuba Souvenir Store; Lost Mines Souvenirs; Nifty Threads Island Wear; Nola (all 5 stores); Phil's Ammu-Nation; Prestige Firearms; Quickscope; Rico's Convenience Store; Sarena's Bargain Store; Slinger (all 6 stores); Suburban; Telegraphe; The Wonder Whale; This / That (all 4 stores); Thrillbilly Mud Club; Vice City Firearms; Washed Ashore Souvenirs; Waves; Xero store (Belville) |
| V-neck sweatshirts | 19 | This / That (all 4 stores) |
| Zip-neck sweatshirts | 2 | Alpha Sports (all 6 stores); Suburban; This / That (all 4 stores) |

**Pants, shorts and skirts**

| Hangs on this rack | NPC pieces | Stores with this rack |
|---|---:|---|
| Board shorts | 56 | Bargain World |
| Cargo pants | 274 | Dr Froogal; MID (all 3 stores); Nifty Threads Island Wear; Phil's Ammu-Nation; Suburban |
| Cargo shorts | 156 | Bargain World; Chuck's Tackle & Shot; Gellhorn Outfitters; MID (all 3 stores); Nifty Threads Island Wear; Phil's Ammu-Nation; Quickscope; Suburban; The Wonder Whale; Vice City Firearms |
| Chino shorts | 85 | De'Luge Swimwear; Nola (all 5 stores); This / That (all 4 stores) |
| Chinos | 137 | De'Luge Swimwear; Nola (all 5 stores); This / That (all 4 stores) |
| Denim shorts | 99 | Dr Froogal; Hamlet Thrift; MID (all 3 stores); Nifty Threads Island Wear; Slinger (all 6 stores) |
| Jeans | 487 | Aline's Thrift Store; Bargain World; Dr Froogal; Hamlet Thrift; MID (all 3 stores); Nifty Threads Island Wear; Slinger (all 6 stores); Stock 305; This / That (all 4 stores) |
| Leggings (base layer) | 5 | Eris |
| Sports shorts<br><sub>also Socks</sub> | 220 | Aline's Thrift Store; Alpha Sports (all 6 stores); Endzone (all 4 stores); Eris; Hamlet Thrift; MID (all 3 stores); Stock 305; Suburban |
| Sports shorts (few) | 2 | Suburban |
| Suit pants | 206 | Ferruccio Tucci (all 5 stores); Nola (all 5 stores); This / That (all 4 stores) |
| Swim shorts<br><sub>also Swimsuits; Towels and shower caps</sub> | 406 | Bargain World; Billie's Key Lento Gift Shop; De'Luge Swimwear; Island Dreams; Key Lento Kahuna; Larry's Lagoon; Lost Mines Souvenirs; MID (all 3 stores); Nola (all 5 stores); The Wonder Whale; This / That (all 4 stores); Thrillbilly Mud Club; Waves |
| Tactical shorts | 7 | Nifty Threads Island Wear |
| Track pants | 284 | Aline's Thrift Store; Alpha Sports (all 6 stores); Drip Drops; Endzone (all 4 stores); Eris; Suburban; This / That (all 4 stores); Urban Legendz |
| Track shorts | 54 | Alpha Sports (all 6 stores); Eris |
| Work pants<br><sub>also Holsters, badges, name tags, patches, tool belts, SWAT and protective gear, bandages</sub> | 284 | Hamlet Thrift; Iron & Oak; Suburban |
| Work shorts | 38 | Thrillbilly Mud Club |

**Underwear and swimwear**

| Hangs on this rack | NPC pieces | Stores with this rack |
|---|---:|---|
| Swim briefs and bikini bottoms<br><sub>also Nipple tape</sub> | 169 | De'Luge Swimwear |

**Shoes**

| Hangs on this rack | NPC pieces | Stores with this rack |
|---|---:|---|
| Brogues | 314 | Callus (all 5 stores); Ferruccio Tucci (all 5 stores) |
| Canvas shoes | 106 | Aline's Thrift Store; Bargain World; Dr Froogal; Flip Flop House; MID (all 3 stores); Nifty Threads Island Wear |
| Chelsea boots | 100 | Ferruccio Tucci (all 5 stores) |
| Clogs and espadrilles | 58 | Flip Flop House; WHS (all 5 stores) |
| Flip-flops | 186 | A&L Surf Mart; Aline's Thrift Store; Billie's Key Lento Gift Shop; Callus (all 5 stores); Coquina Box; De'Luge Swimwear; Delgado & Sons; Dock Ring Souvenirs; Dollar Domain; Eris; Flip Flop House; Island Gifts; Key Lento Kahuna; Knick Knack Paddle Shack; Larry's Lagoon; Lost Mines Souvenirs; Nifty Threads Island Wear; Podium Sports (all 6 stores); Rico's Convenience Store; Sarena's Bargain Store; Sea Swell Gifts; Souvenir Shop; Starboard Souvenirs; Suburban; Sunshine Sally's; The Wonder Whale; Vice Style; Waves; WHS (all 5 stores); XYZ Market |
| Loafers | 180 | Ferruccio Tucci (all 5 stores); Nola (all 5 stores); This / That (all 4 stores) |
| Logger boots | 59 | Dr Froogal; Stock 305; This / That (all 4 stores); WHS (all 5 stores) |
| Moccasins | 18 | Flip Flop House; WHS (all 5 stores) |
| Sandals | 91 | De'Luge Swimwear; Nola (all 5 stores); This / That (all 4 stores) |
| Sneakers | 563 | Aline's Thrift Store; Alpha Sports (all 6 stores); Bargain World; Callus (all 5 stores); Dr Froogal; Endzone (all 4 stores); Eris; Flip Flop House; Hamlet Thrift; MID (all 3 stores); Nifty Threads Island Wear; Nola (all 5 stores); Podium Sports (all 6 stores); Slinger (all 6 stores); Stock 305; Suburban; This / That (all 4 stores); WHS (all 5 stores); Yard sale (Key Lento); Yard sale (Port Gellhorn) |
| Tactical boots | 137 | Iron & Oak |
| Work boots | 32 | Callus (all 5 stores); Hamlet Thrift; Nifty Threads Island Wear; WHS (all 5 stores) |

#### Accessories and special pieces for Lucia

| What | Hangs on this rack | NPC pieces | Stores with this rack |
|---|---|---:|---|
| Anklets | Chain bracelets | 15 | Dr Froogal; Nola (all 5 stores); Stock 305 |
| Army caps | Army caps | 20 | Bargain World; Chuck's Tackle & Shot; Gellhorn Outfitters; Iron & Oak; Phil's Ammu-Nation; Quickscope; Vice City Firearms |
| Aviator sunglasses | Aviator sunglasses | 140 | Bargain World; Nola (all 5 stores); The Wonder Whale |
| Bags, backpacks, fanny packs, belt buckles, suspenders | Track jackets | 117 | Aline's Thrift Store; Alpha Sports (all 6 stores); Endzone (all 4 stores); Eris; MID (all 3 stores); Suburban |
| Balaclavas | Balaclavas | 14 | Aline's Thrift Store; Quickscope; Stock 305; Suburban |
| Bandanas | Bandanas | 44 | Stock 305; Suburban |
| Bangles | Bangles | 150 | Bargain World; Coquina Box; Dock Ring Souvenirs; Dollar Domain; Ferruccio Tucci (all 5 stores); Hamlet Thrift; Island Gifts; Knick Knack Paddle Shack; Sea Swell Gifts; Souvenir Shop; Starboard Souvenirs; Stock 305; Sunshine Sally's; The Wonder Whale; Vice Style |
| Baseball caps | Baseball caps | 669 | Aline's Thrift Store; Alpha Sports (all 6 stores); Bargain World; Beach Please; Billie's Key Lento Gift Shop; Chuck's Tackle & Shot; Coastal Souvenirs; Dirt Merchants; Dr Froogal; Drip Drops; Endzone (all 4 stores); Eris; Flip Flop House; Gellhorn Outfitters; Gifts A GoGo; Hamlet Thrift; Iron & Oak; Island Dreams; Key Lento Kahuna; King Gator Adventure Golf; Larry's Lagoon; Leroy's; Little Cuba Souvenir Store; Lost Mines Souvenirs; MID (all 3 stores); Nifty Threads Island Wear; Phil's Ammu-Nation; Podium Sports (all 6 stores); Poppers Convenience; Prestige Firearms; Quickscope; Sarena's Bargain Store; Slinger (all 6 stores); Telegraphe; The Wonder Whale; This / That (all 4 stores); Thrillbilly Mud Club; Trotman's; Urban Legendz; Vice City Firearms; Vice Vinyl; Washed Ashore Souvenirs; Waves; Xero store (Ambrosia); Yard sale (Port Gellhorn) |
| Bead necklaces | Bead necklaces | 109 | De'Luge Swimwear; The Wonder Whale |
| Beaded bracelets | Beaded bracelets | 46 | Aline's Thrift Store; Coquina Box; Dock Ring Souvenirs; Dollar Domain; Island Gifts; Knick Knack Paddle Shack; Sea Swell Gifts; Souvenir Shop; Starboard Souvenirs; Sunshine Sally's; The Wonder Whale; Vice Style |
| Beanies | Beanies | 43 | Suburban |
| Body chains | Beaded necklaces | 4 | MID (all 3 stores) |
| Bucket hats | Bucket hats | 91 | A&L Surf Mart; Bargain World; De'Luge Swimwear; Dr Froogal; Stock 305; Suburban; The Wonder Whale; Urban Legendz |
| Casual watches | Casual watches | 144 | Aline's Thrift Store; Hamlet Thrift; MID (all 3 stores) |
| Cat-eye sunglasses | Cat-eye sunglasses | 238 | Ferruccio Tucci (all 5 stores); Flip Flop House; MID (all 3 stores) |
| Chain bracelets | Chain bracelets | 97 | Dr Froogal; Nola (all 5 stores); Stock 305 |
| Chain necklaces | Chain necklaces | 68 | De'Luge Swimwear; Stock 305 |
| Costumes (animal, demon, hero) and their parts | Bodysuits | 13 | Eris; Ferruccio Tucci (all 5 stores) |
| Cowboy hats | Cowboy hats | 10 | Yard sale (Port Gellhorn) |
| Dress watches | Dress watches | 6 | Ferruccio Tucci (all 5 stores) |
| Fedoras | Fedoras | 23 | Billie's Key Lento Gift Shop; Little Cuba Souvenir Store |
| Gloves | Beaded bracelets | 121 | Aline's Thrift Store; Coquina Box; Dock Ring Souvenirs; Dollar Domain; Island Gifts; Knick Knack Paddle Shack; Sea Swell Gifts; Souvenir Shop; Starboard Souvenirs; Sunshine Sally's; The Wonder Whale; Vice Style |
| Goggles | Round sunglasses | 19 | Bargain World; De'Luge Swimwear; Nifty Threads Island Wear; Nola (all 5 stores); The Wonder Whale; Vice City Firearms; Yard sale (Key Lento) |
| Hair bands and wigs | Bucket hats | 19 | A&L Surf Mart; Bargain World; De'Luge Swimwear; Dr Froogal; Stock 305; Suburban; The Wonder Whale; Urban Legendz |
| Headbands | Headbands | 87 | Eris |
| Headphones | Bucket hats | 29 | A&L Surf Mart; Bargain World; De'Luge Swimwear; Dr Froogal; Stock 305; Suburban; The Wonder Whale; Urban Legendz |
| Headscarves | Headscarves | 55 | Aline's Thrift Store; De'Luge Swimwear |
| Helmets, head lamps, helmet cameras, sports lights | Army caps | 110 | Bargain World; Chuck's Tackle & Shot; Gellhorn Outfitters; Iron & Oak; Phil's Ammu-Nation; Quickscope; Vice City Firearms |
| Holsters, badges, name tags, patches, tool belts, SWAT and protective gear, bandages | Bomber jackets | 95 | Aline's Thrift Store; Endzone (all 4 stores); Eris; Stock 305 |
| Hoop earrings | Hoop earrings | 4 | MID (all 3 stores); Stock 305; This / That (all 4 stores) |
| Neck gaiters | Neck gaiters | 33 | Chuck's Tackle & Shot |
| Nipple tape | Balcony bras | 9 | Ferruccio Tucci (all 5 stores); MID (all 3 stores) |
| Novelty sunglasses | Novelty sunglasses | 6 | Billie's Key Lento Gift Shop |
| Pendants | Pendants | 216 | Bargain World |
| Rectangle glasses | Rectangle glasses | 208 | Stock 305; Suburban; This / That (all 4 stores) |
| Rectangle sunglasses | Rectangle sunglasses | 78 | Bargain World; Dr Froogal; Hamlet Thrift; MID (all 3 stores); Prestige Firearms |
| Rings | Rings | 167 | Bargain World |
| Round sunglasses | Round sunglasses | 70 | Bargain World; De'Luge Swimwear; Nifty Threads Island Wear; Nola (all 5 stores); The Wonder Whale; Vice City Firearms; Yard sale (Key Lento) |
| Safety glasses | Safety glasses | 17 | Thrillbilly Mud Club |
| Socks | Sports leggings and base shorts | 16 | Aline's Thrift Store; Alpha Sports (all 6 stores); Eris |
| Sports and tactical masks | Sports and tactical masks | 71 | Bargain World; Suburban |
| Square glasses | Rectangle glasses | 66 | Stock 305; Suburban; This / That (all 4 stores) |
| Square sunglasses | Square sunglasses | 215 | 247 (all 11 stores); A&L Surf Mart; Bargain World; Dr Froogal; Ferruccio Tucci (all 5 stores); Flip Flop House; Sarena's Bargain Store; Stock 305; Xero store (Belville) |
| Suit jackets | Blazers | 23 | Ferruccio Tucci (all 5 stores); Nola (all 5 stores); This / That (all 4 stores) |
| Sun hats | Sun hats | 17 | De'Luge Swimwear |
| Swimsuits | Sports swimsuits | 19 | Alpha Sports (all 6 stores); Billie's Key Lento Gift Shop; Eris; Island Dreams; Key Lento Kahuna; Larry's Lagoon; Lost Mines Souvenirs; Suburban; The Wonder Whale; This / That (all 4 stores); Waves |
| Ties, bow ties, cravats | Blazers | 31 | Ferruccio Tucci (all 5 stores); Nola (all 5 stores); This / That (all 4 stores) |
| Towels and shower caps | Sports swimsuits | 8 | Alpha Sports (all 6 stores); Billie's Key Lento Gift Shop; Eris; Island Dreams; Key Lento Kahuna; Larry's Lagoon; Lost Mines Souvenirs; Suburban; The Wonder Whale; This / That (all 4 stores); Waves |
| Visors | Visors | 181 | Bargain World; Dr Froogal; Endzone (all 4 stores); Flip Flop House |
| Woven bracelets | Woven bracelets | 29 | Hamlet Thrift |
| Wrap sunglasses | Wrap sunglasses | 203 | Aline's Thrift Store; Bargain World; Chuck's Tackle & Shot; De'Luge Swimwear; Flip Flop House; Gellhorn Outfitters; Hamlet Thrift; Iron & Oak; Island Dreams; MID (all 3 stores); Nola (all 5 stores); Stock 305; Suburban; This / That (all 4 stores) |
| Wristbands | Wristbands | 53 | Aline's Thrift Store |

#### Clothing for Lucia

**Jackets and hoodies**

| Hangs on this rack | NPC pieces | Stores with this rack |
|---|---:|---|
| Baseball jackets | 2 | Endzone (all 4 stores) |
| Biker jackets | 20 | Dr Froogal; Nifty Threads Island Wear |
| Blazers<br><sub>also Suit jackets; Ties, bow ties, cravats</sub> | 122 | Ferruccio Tucci (all 5 stores); Nola (all 5 stores); This / That (all 4 stores) |
| Bomber jackets<br><sub>also Holsters, badges, name tags, patches, tool belts, SWAT and protective gear, bandages</sub> | 220 | Aline's Thrift Store; Endzone (all 4 stores); Eris; Stock 305 |
| Cardigans | 30 | MID (all 3 stores); This / That (all 4 stores) |
| Denim jackets | 44 | Aline's Thrift Store; Bargain World; Dr Froogal; Hamlet Thrift; MID (all 3 stores); Slinger (all 6 stores); Stock 305; This / That (all 4 stores) |
| Fur jackets | 7 | Stock 305 |
| Hoodies | 63 | Aline's Thrift Store; Drip Drops; Eris; The Wonder Whale; Urban Legendz |
| Leather racer jackets | 32 | Dr Froogal |
| Track jackets<br><sub>also Bags, backpacks, fanny packs, belt buckles, suspenders</sub> | 175 | Aline's Thrift Store; Alpha Sports (all 6 stores); Endzone (all 4 stores); Eris; MID (all 3 stores); Suburban |
| Zip hoodies | 95 | Alpha Sports (all 6 stores); MID (all 3 stores); Nifty Threads Island Wear; Suburban; Vice Vinyl |

**Shirts and tops**

| Hangs on this rack | NPC pieces | Stores with this rack |
|---|---:|---|
| Basketball jerseys | 52 | Aline's Thrift Store; Endzone (all 4 stores); Eris |
| Bustiers | 33 | Stock 305; This / That (all 4 stores) |
| Casual shirts | 329 | Bargain World; De'Luge Swimwear; Dr Froogal; Hamlet Thrift; Little Cuba Souvenir Store; MID (all 3 stores); Nifty Threads Island Wear; Phil's Ammu-Nation; Slinger (all 6 stores); This / That (all 4 stores); Yard sale (Port Gellhorn) |
| Corsets | 19 | MID (all 3 stores); Slinger (all 6 stores); This / That (all 4 stores) |
| Crop shirts | 93 | Alpha Convenience Store (Gellhorn); Bargain World; Hamlet Thrift; Nola (all 5 stores); This / That (all 4 stores) |
| Crop T-shirts | 195 | Ajax Gym; Aline's Thrift Store; Alpha Sports (all 6 stores); Bargain World; Chuck's Tackle & Shot; Dr Froogal; Drip Drops; Endzone (all 4 stores); Hamlet Thrift; Island Dreams; MID (all 3 stores); Nifty Threads Island Wear; Slinger (all 6 stores); Stock 305; The Rusty Anchor; The Wonder Whale; Urban Legendz |
| Cropped tank tops | 357 | Aline's Thrift Store; Alpha Sports (all 6 stores); Bargain World; Dr Froogal; MID (all 3 stores); Nifty Threads Island Wear; Nola (all 5 stores); Suburban; The Wonder Whale; This / That (all 4 stores); Thrillbilly Mud Club |
| Dress shirts | 163 | Ferruccio Tucci (all 5 stores) |
| Raglan tops | 4 | MID (all 3 stores) |
| Sports base tops | 70 | Alpha Sports (all 6 stores); Eris |
| Sports jerseys | 86 | Aline's Thrift Store; Endzone (all 4 stores); Eris |
| Strapless tops | 100 | Aline's Thrift Store; De'Luge Swimwear; Stock 305; This / That (all 4 stores) |
| Sweatshirts | 31 | Aline's Thrift Store; Alpha Sports (all 6 stores); Bargain World; Billie's Key Lento Gift Shop; Eris; Key Lento Kahuna; Larry's Lagoon; Lost Mines Souvenirs; Nifty Threads Island Wear; The Wonder Whale; Waves |
| T-shirts | 689 | 247 (Bayside, Downtown, Millport, Washington Beach); Ajax Gym; Aline's Thrift Store; Alpha Convenience Store (Gellhorn); Bargain World; Beach Please; Billie's Key Lento Gift Shop; Coastal Auto Care; Coastal Souvenirs; Coquina Box; De'Luge Swimwear; Delgado & Sons; Dirt Merchants; Dock Ring Souvenirs; Dollar Domain; Dr Froogal; Ferruccio Tucci (all 5 stores); Frontier Adventure Golf; Gellhorn Outfitters; Gifts A GoGo; Hamlet Thrift; Hollow Earth Stall; Iron & Oak; Island Gifts; Key Lento Kahuna; Knick Knack Paddle Shack; Larry's Lagoon; Leroy's; Little Cuba Souvenir Store; Lost Mines Souvenirs; MID (all 3 stores); Nifty Threads Island Wear; Nola (all 5 stores); Phil's Ammu-Nation; Poppers Convenience; Prestige Firearms; Quickscope; Sarena's Bargain Store; Sea Swell Gifts; Souvenir Shop; Starboard Souvenirs; Suburban; Sunshine Sally's; Telegraphe; The Wonder Whale; This / That (all 4 stores); Trotman's; Urban Legendz; Venus Fitness; Vice City Firearms; Vice Style; Vice Vinyl; Washed Ashore Souvenirs; Waves; Xero store (Ambrosia); Xero store (Belville); XYZ Market; Yard sale (Key Lento); Zenith |
| Tactical shirts | 3 | Iron & Oak |
| Tank tops | 436 | 247 (Emerald Springs, Hamlet, Key Lento, Ocean Beach, Port Gellhorn, West Kalaga, West Vice-Dale County); A&L Surf Mart; Beach Please; Billie's Key Lento Gift Shop; Chuck's Tackle & Shot; Coastal Auto Care; Coastal Souvenirs; Dirt Merchants; Dr Froogal; Dynamix Fitness; Gellhorn Outfitters; Gifts A GoGo; Hamlet Thrift; Island Dreams; Key Lento Kahuna; Larry's Lagoon; Leroy's; Little Cuba Souvenir Store; Lost Mines Souvenirs; MID (all 3 stores); Nola (all 5 stores); Phil's Ammu-Nation; Prestige Firearms; Quickscope; Rico's Convenience Store; Sarena's Bargain Store; Slinger (all 6 stores); Stock 305; Telegraphe; The Wonder Whale; This / That (all 4 stores); Venus Fitness; Vice City Firearms; Washed Ashore Souvenirs; Waves; Xero store (Belville); Zenith |

**Pants, shorts and skirts**

| Hangs on this rack | NPC pieces | Stores with this rack |
|---|---:|---|
| Cargo pants | 356 | Alpha Sports (all 6 stores); De'Luge Swimwear; Dr Froogal; Iron & Oak; MID (all 3 stores); Nifty Threads Island Wear; Nola (all 5 stores); Phil's Ammu-Nation; Stock 305; Suburban; This / That (all 4 stores) |
| Cargo shorts | 53 | Chuck's Tackle & Shot; Gellhorn Outfitters; Phil's Ammu-Nation; Quickscope; Thrillbilly Mud Club; Vice City Firearms |
| Chino shorts | 49 | Ferruccio Tucci (all 5 stores); Nola (all 5 stores); This / That (all 4 stores) |
| Denim shorts | 195 | Bargain World; De'Luge Swimwear; Dr Froogal; Hamlet Thrift; MID (all 3 stores); Nifty Threads Island Wear; Slinger (all 6 stores); Suburban; This / That (all 4 stores) |
| Hot pants | 45 | Bargain World |
| Jeans | 378 | Aline's Thrift Store; Bargain World; Dr Froogal; Hamlet Thrift; MID (all 3 stores); Nifty Threads Island Wear; Slinger (all 6 stores); Stock 305; This / That (all 4 stores) |
| Leggings | 214 | Alpha Sports (all 6 stores); Dr Froogal; Eris; Ferruccio Tucci (all 5 stores); MID (all 3 stores) |
| Lounge shorts | 16 | MID (all 3 stores); The Wonder Whale; This / That (all 4 stores) |
| Pencil skirts | 270 | De'Luge Swimwear; Ferruccio Tucci (all 5 stores); MID (all 3 stores); Nola (all 5 stores); Stock 305; Suburban; This / That (all 4 stores) |
| Sports leggings and base shorts<br><sub>also Socks</sub> | 129 | Aline's Thrift Store; Alpha Sports (all 6 stores); Eris |
| Sports shorts | 37 | Aline's Thrift Store; Bargain World; Eris; Suburban |
| Suit pants | 139 | Ferruccio Tucci (all 5 stores); This / That (all 4 stores) |
| Track pants | 122 | Aline's Thrift Store; Alpha Sports (all 6 stores); Drip Drops; Endzone (all 4 stores); Eris; Hamlet Thrift; Suburban; Urban Legendz |
| Track shorts | 57 | Endzone (all 4 stores) |
| Tube skirts | 124 | De'Luge Swimwear; Nola (all 5 stores); Stock 305; This / That (all 4 stores) |

**Dresses and one-pieces**

| Hangs on this rack | NPC pieces | Stores with this rack |
|---|---:|---|
| Bodysuits<br><sub>also Costumes (animal, demon, hero) and their parts</sub> | 71 | Eris; Ferruccio Tucci (all 5 stores) |
| Cocktail and maxi dresses | 175 | De'Luge Swimwear; This / That (all 4 stores) |
| Jumpsuits | 42 | Ferruccio Tucci (all 5 stores) |
| Mini dresses | 145 | Aline's Thrift Store; Bargain World; Ferruccio Tucci (all 5 stores); MID (all 3 stores); Nola (all 5 stores); Stock 305; Suburban; This / That (all 4 stores) |
| Rompers | 40 | Alpha Sports (all 6 stores); Suburban |
| Sun dresses | 113 | De'Luge Swimwear; MID (all 3 stores); This / That (all 4 stores) |
| T-shirt dresses | 23 | The Wonder Whale |

**Underwear and swimwear**

| Hangs on this rack | NPC pieces | Stores with this rack |
|---|---:|---|
| Balcony bras<br><sub>also Nipple tape</sub> | 99 | Ferruccio Tucci (all 5 stores); MID (all 3 stores) |
| Bikini tops | 550 | Alpha Sports (all 6 stores); De'Luge Swimwear; MID (all 3 stores); Stock 305; Suburban; This / That (all 4 stores); Thrillbilly Mud Club |
| Bustier bras | 4 | Nola (all 5 stores) |
| G-strings | 192 | De'Luge Swimwear |
| Halter swimsuits | 95 | De'Luge Swimwear |
| Lingerie bodysuits | 13 | Ferruccio Tucci (all 5 stores) |
| Plunge swimsuits | 65 | De'Luge Swimwear; Ferruccio Tucci (all 5 stores); Nola (all 5 stores) |
| Sports bras | 123 | Alpha Sports (all 6 stores); Eris |
| Sports swimsuits<br><sub>also Swimsuits; Towels and shower caps</sub> | 130 | Alpha Sports (all 6 stores); Billie's Key Lento Gift Shop; Eris; Island Dreams; Key Lento Kahuna; Larry's Lagoon; Lost Mines Souvenirs; Suburban; The Wonder Whale; This / That (all 4 stores); Waves |
| Swim briefs and bikini bottoms | 359 | De'Luge Swimwear; MID (all 3 stores); This / That (all 4 stores); Thrillbilly Mud Club |
| Thongs | 76 | De'Luge Swimwear; This / That (all 4 stores) |

**Shoes**

| Hangs on this rack | NPC pieces | Stores with this rack |
|---|---:|---|
| Ankle boots | 111 | This / That (all 4 stores); WHS (all 5 stores) |
| Ballet flats | 39 | Flip Flop House |
| Canvas shoes | 124 | Flip Flop House; Hamlet Thrift; MID (all 3 stores); Nifty Threads Island Wear |
| Casual boots | 21 | Nifty Threads Island Wear; Stock 305 |
| Clogs and espadrilles | 72 | Flip Flop House; WHS (all 5 stores) |
| Cowboy boots | 42 | Hamlet Thrift |
| Flip-flops | 202 | A&L Surf Mart; Aline's Thrift Store; Billie's Key Lento Gift Shop; Coquina Box; De'Luge Swimwear; Delgado & Sons; Dock Ring Souvenirs; Dollar Domain; Eris; Flip Flop House; Island Gifts; Key Lento Kahuna; Knick Knack Paddle Shack; Larry's Lagoon; Lost Mines Souvenirs; Nifty Threads Island Wear; Podium Sports (all 6 stores); Rico's Convenience Store; Sarena's Bargain Store; Sea Swell Gifts; Souvenir Shop; Starboard Souvenirs; Stock 305; Sunshine Sally's; The Wonder Whale; This / That (all 4 stores); Vice Style; Waves; XYZ Market |
| Heels | 345 | Callus (all 5 stores); Ferruccio Tucci (all 5 stores); Nola (all 5 stores); Stock 305 |
| Knee-high boots | 39 | Callus (all 5 stores); Nola (all 5 stores) |
| Logger boots | 72 | WHS (all 5 stores) |
| Sandals | 229 | Callus (all 5 stores); Flip Flop House; MID (all 3 stores); WHS (all 5 stores) |
| Sneakers | 547 | Aline's Thrift Store; Alpha Sports (all 6 stores); Bargain World; Callus (all 5 stores); Dr Froogal; Endzone (all 4 stores); Eris; Flip Flop House; Hamlet Thrift; MID (all 3 stores); Nifty Threads Island Wear; Podium Sports (all 6 stores); Slinger (all 6 stores); Stock 305; Suburban; WHS (all 5 stores); Yard sale (Key Lento); Yard sale (Port Gellhorn) |
| Work boots | 51 | Dr Froogal; Hamlet Thrift |

#### Where the chains have stores

| Chain | Areas |
|---|---|
| 247 | Bayside, Downtown, Emerald Springs, Hamlet, Key Lento, Millport, Ocean Beach, Port Gellhorn, Washington Beach, West Kalaga, West Vice-Dale County |
| Alpha Sports | Downtown, Ocean Beach ×4, Waning Sands |
| Callus | Capri, Decor District, Ocean Beach ×2, Waning Sands |
| Endzone | Downtown, Ocean Beach ×2, Washington Beach |
| Ferruccio Tucci | Capri, Decor District, Ocean Beach ×2, Waning Sands |
| MID | Ocean Beach ×2, Waning Sands |
| Nola | Capri, Decor District, Ocean Beach ×2, Peacock Bay |
| Podium Sports | Downtown, Ocean Beach ×2, Southside, Tequesta, Waning Sands |
| Slinger | Decor District, Downtown, Ocean Beach, Peacock Bay, Southside, Tequesta |
| This / That | Decor District, Ocean Beach ×2, Waning Sands |
| WHS | Downtown ×2, Little Cuba, Ocean Beach, Port Gellhorn |
<!-- npc-racks:end -->

<a name="screenshots"></a>

<img src="images/readme/section-screenshots.jpg?v=7" alt="Screenshots" width="100%">

<table>
  <tr>
    <td width="50%"><img src="screenshots/npc-clothing.jpg?v=3" alt="NPC clothing on a T-shirt rack"><br><sub>NPC clothing on a T-shirt rack</sub></td>
    <td width="50%"><img src="screenshots/play-as.jpg?v=3" alt="The page Play as: pick one of over 200 story characters"><br><sub>The page Play as: pick one of over 200 story characters</sub></td>
  </tr>
  <tr>
    <td width="50%"><img src="screenshots/shop-grid.jpg?v=2" alt="NPC hairstyles at the barber in the 3 x 3 grid"><br><sub>NPC hairstyles at the barber in the 3 x 3 grid</sub></td>
    <td width="50%"><img src="screenshots/menu-shops.jpg?v=3" alt="The page Shops: everything in every shop, or each shop its own range"><br><sub>The page Shops: everything in every shop, or each shop its own range</sub></td>
  </tr>
  <tr>
    <td width="50%"><img src="screenshots/barber-npc-tab.jpg?v=2" alt="NPC hairstyles by length at the barber, tiles with the mod's logo"><br><sub>NPC hairstyles by length at the barber, tiles with the mod's logo</sub></td>
    <td width="50%"><img src="screenshots/partner-tab.jpg?v=3" alt="Jason's hairstyles for Lucia at the barber, in a tab of their own"><br><sub>Jason's hairstyles for Lucia at the barber, in a tab of their own</sub></td>
  </tr>
  <tr>
    <td width="50%"><img src="screenshots/hair-variants.jpg?v=2" alt="One tile, several variants: V (controller: View) switches between them"><br><sub>One tile, several variants: V (controller: View) switches between them</sub></td>
    <td width="50%"><img src="screenshots/tattoo-camera.jpg?v=2" alt="NPC face tattoos with the camera panel"><br><sub>NPC face tattoos with the camera panel</sub></td>
  </tr>
  <tr>
    <td width="50%"><img src="screenshots/remove-tiles.jpg?v=2" alt="Remove Mod Tattoos in the tattoo studio, with its two tiles"><br><sub>Remove Mod Tattoos in the tattoo studio, with its two tiles</sub></td>
    <td width="50%"><img src="screenshots/nails.jpg?v=2" alt="NPC nails in the nail salon"><br><sub>NPC nails in the nail salon</sub></td>
  </tr>
  <tr>
    <td width="50%"><img src="screenshots/piercings.jpg?v=2" alt="NPC piercings"><br><sub>NPC piercings</sub></td>
    <td width="50%"><img src="screenshots/grillz.jpg?v=2" alt="Grillz in the tattoo studio, with the mod's tiles"><br><sub>Grillz in the tattoo studio, with the mod's tiles</sub></td>
  </tr>
  <tr>
    <td width="50%"><img src="screenshots/grillz-two-tone.jpg?v=2" alt="A two-tone grill"><br><sub>A two-tone grill</sub></td>
    <td width="50%"><img src="screenshots/makeup-tabs.jpg?v=2" alt="NPC make-up in tabs of its own"><br><sub>NPC make-up in tabs of its own</sub></td>
  </tr>
</table>

<sub>Pictures with one row of tiles are from an earlier version. To use one row instead of the 3 x 3 grid, change the setting Shop tiles. Some names in the pictures have changed since.</sub>

<a name="settings"></a>

<img src="images/readme/section-settings.jpg?v=5" alt="Settings" width="100%">

### The mod's menu

You can open the menu in three ways:

- Open the pause menu and choose **ExtendedShops**. This needs VISE 0.9.7 or newer.
- Press <kbd>Ctrl</kbd> + <kbd>M</kbd>, or hold <kbd>R3</kbd> and press D-pad right.
- Press <kbd>F4</kbd> (vise-menu) and choose **ExtendedShops**.

The pages are listed in the bar on the left. The settings are to the left and right of your character. The box at the
bottom right explains the selected setting and shows its recommended value. The right stick (<kbd>Z</kbd> /
<kbd>C</kbd>, <kbd>Q</kbd> / <kbd>E</kbd>) turns and zooms the view. <kbd>Y</kbd> / <kbd>△</kbd> (<kbd>H</kbd>) hides
the menu for a screenshot.

<table>
  <tr>
    <td width="50%"><img src="screenshots/pause-menu.jpg?v=3" alt="The ExtendedShops row in the game's pause menu"><br><sub>The ExtendedShops row in the game's pause menu</sub></td>
    <td width="50%"><img src="screenshots/menu-conversion.jpg?v=6" alt="The page Fit NPC styles"><br><sub>The page Fit NPC styles</sub></td>
  </tr>
  <tr>
    <td width="50%"><img src="screenshots/menu-shops.jpg?v=3" alt="The page Shops: all shops, then one switch for each kind"><br><sub>The page Shops: all shops, then one switch for each kind</sub></td>
    <td width="50%"><img src="screenshots/menu-shops-clothing.jpg?v=3" alt="A single kind of shop, here clothing: pink is sold in every store"><br><sub>A single kind of shop, here clothing: pink is sold in every store</sub></td>
  </tr>
  <tr>
    <td width="50%"><img src="screenshots/menu-controls.jpg?v=4" alt="The page Controls: select a line and press the new keys"><br><sub>The page Controls: select a line and press the new keys</sub></td>
    <td width="50%"><img src="screenshots/menu-help.jpg?v=3" alt="The page Help: report a problem, status and logs"><br><sub>The page Help: report a problem, status and logs</sub></td>
  </tr>
</table>

| Page | What it holds |
|---|---|
| **Start** | The four presets: Immersive, Complete, Lite, Custom. Right: the Random look and its combos, your play stats (play time in total and as Jason and as Lucia, styles bought, random looks, the kind of shop you buy most in) |
| **Play as** | Play as another character of the story: the list with a search on the left, what changes and what stays on the right (see [Play as](#play-as)) |
| **Shops** | What the shops sell. **Everything in every shop** is one switch for all; below it one for each kind of shop. LB / RB (or Tab) opens a single kind (barber, tattoo studio, nail salon, clothing): its categories on the left, the tabs of the category as tiles on the right, pink = every shop sells all of it, grey = each shop has its own range. Also here: locked styles, NPC styles, the other character's styles, prices, tile grid and numbers, NPC clothing and the look of the racks |
| **Settings** | The mod's main switch, how many messages it shows and where, updates (tell me, download, off), this menu's language, button symbols, sounds and shade, **Reset everything on every page** |
| **Controls** | The combos that open this menu and Random look or report a wrong style in a shop: select a line and press the new keys. Switches for the keys in the shops and, behind a line, for those inside the Random look panel |
| **Fit NPC styles** | Left: the switch Fit NPC styles and "When to fit" (On demand or All in advance). Right: the progress, fit all again (with All in advance) and delete the fitted files |
| **Styles** | Left: take off all styles of the mod, or one kind, without a shop. Right: put NPC styles into the right tabs, find styles that look the same, export your sorting (see [Help sort the styles](#help-sorting)), start Random look |
| **Help** | **Report a problem on GitHub** (logs as a zip, opens the bug report form), **Repair invisible character**, the guide, the website; version, problems of this session, the install check, what runs right now; the newest log lines, the log files, clearing them; mod info, worn styles panel, **Open the mod folder** |

A button with cut corners runs an action immediately. A row with an arrow › opens another page or list. A switch turns
a setting on or off; if it is half on, only some of the settings it controls are on. The bottom row shows the keys for
the keyboard or controller you use:

| | Controller | Keyboard |
|---|---|---|
| Move through rows and columns | D-pad | <kbd>↑</kbd> <kbd>↓</kbd> <kbd>←</kbd> <kbd>→</kbd> |
| Flip a switch, press a button, change a choice | <kbd>A</kbd> / <kbd>✕</kbd> | <kbd>Enter</kbd> |
| While changing a choice | D-pad left / right, then <kbd>A</kbd> or <kbd>B</kbd> | <kbd>←</kbd> <kbd>→</kbd>, then <kbd>Enter</kbd> or <kbd>Esc</kbd> |
| Other shop on the page Shops | <kbd>LB</kbd> / <kbd>RB</kbd> | <kbd>Shift</kbd> + <kbd>Tab</kbd> / <kbd>Tab</kbd> |
| Reset the open shop on the page Shops | <kbd>X</kbd> / <kbd>□</kbd> | <kbd>R</kbd> |
| Change a key combo | <kbd>A</kbd> on its line, then the new button | <kbd>Enter</kbd> on its line, then the new keys; <kbd>Esc</kbd> keeps, <kbd>Del</kbd> switches off |
| Switch page | D-pad left from the left column into the page bar, then up / down | <kbd>←</kbd>, then <kbd>↑</kbd> <kbd>↓</kbd> |
| Back | <kbd>B</kbd> / <kbd>○</kbd> | <kbd>Esc</kbd> |

#### Sorting

Some NPC styles are in the wrong tab, and some look the same as another style. You can correct this on the page Styles
with **Sort styles into the right tabs** and **Find styles that look the same**. **Export my sorting** saves your
changes to a file that you can send in, so that they can become the default for all players. For instructions, see
[Help sort the styles](#help-sorting).

### Switches

All settings are saved in `bin\plugins\ExtendedShops\ExtendedShops.ini`, section `[ExtendedShops]`. `1` means on, `0`
means off. Changes to the file apply from the next game start.

> [!NOTE]
> "Default" is what the mod writes into a new ini. On a new install the setup then applies the **Complete** preset:
> the other character's styles in the shops, every shop sells everything, NPC styles have prices.

<details>
<summary><b>All switches</b></summary>

| Key | Default | Meaning |
|---|:---:|---|
| `enabled` | 1 | `0` switches the whole mod off |
| `language` | auto | Language of the mod's menu, messages and shop names: `auto` = the one the game is set to, `en`, `de`, `fr`, or the name of a file in `languages\` (`es` for `es.po`). On the menu's page Settings |
| `unlock_locked_styles` | 1 | Magazine, chapter, edition and pack styles can be bought |
| `whole_shop_lists` | 1 | Every branch offers every style of its kind |
| `all_styles_everywhere` | 1 | 1: every shop sells all the styles the mod adds. 0: like in the game itself, every shop has its own range, a fixed part (about 40 %) chosen by where the shop is, the same in every session. The game's own styles are not changed |
| `own_range_tabs` | empty | With `all_styles_everywhere` `1`: the tabs that still have their own range per shop, separated by commas, for example `barber.dreads,studio.torso`. Set on the menu's page Shops |
| `cross_character` | 1 | Jason's styles in Lucia's shops and the other way round. Some styles are made for one body and can look wrong |
| `missing_tabs` | 1 | With `cross_character`: a shop also gets the tabs only the other character's shop has |
| `partner_tab` | 1 | With `missing_tabs`: the other character's styles are in a separate tab (**Jason** / **Lucia**) instead of between your own styles |
| `npc_styles` | 1 | NPC styles as extra shop items |
| `npc_clothing` | 1 | Clothing stores sell clothing that only NPCs wear, on the racks of the same kind and only for the character whose body it fits. If a rack has its own range (`all_styles_everywhere` `0` or `own_range_tabs`), a store only sells pieces that match its style; uniforms and work clothes are then sold at thrift stores. Disabled while Wardrobe Studio is loaded |
| `clothing_sort_by_cut` | 1 | Sorts NPC clothing on a rack so that all colors and prints of a piece are next to each other |
| `clothing_colours_in_tile` | 1 | All colors and prints of a piece of NPC clothing share one tile. V (controller: View) or Page Up / Page Down switches between them |
| `clothing_look_tabs` | 0 | The racks with the most NPC clothing get tabs: All (the store's own pieces, then all NPC pieces), Casual, Sport, Swim, Going Out, Work, Street and Story. The tab depends on the NPCs that wear the piece. Requires a game restart |
| `npc_tab` | 1 | NPC hairstyles (barber: Short, Medium, Long, Dreads) and NPC nails (nail salon) get tabs of their own; `0` puts them into *Special* and the salon's own tabs |
| `hair_own_body` | 0 (1 with Immersive) | `1`: the barbers list only the NPC hairstyles made for the body you play: men's for Jason, women's for Lucia. Applies from the next visit to a barber (Shops > Only hair for this body) |
| `hair_variant_tiles` | 1 | NPC hairstyles with the same 3D model are one tile; V (controller: View) steps through its variants (in the one-row view D-pad up / down). `0`: every hairstyle a tile of its own. Needs a game restart |
| `hair_variant_native` | 1 | With `hair_variant_tiles`: the variant tiles use the game's own variant groups, as in the tattoo studio |
| `hair_variants_tab` | 1 | NPC hairstyles that use the 3D model of a game hairstyle go into a **Variants** tab behind the NPC tab. Needs `npc_tab` and a game restart |
| `npc_kind_tabs` | 1 | NPC hair colours and make-up (barber), NPC tattoos of each body zone and NPC piercings (tattoo studio) get tabs of their own; `0` mixes them into the game's tabs |
| `npc_list_tabs` | 1 | With `npc_kind_tabs`: Facial Hair Color and Grillz get two tabs, the game's own items and the NPC styles |
| `npc_brows` | 1 | the brows and lashes of all NPCs in the barbers' Brows and Lashes tabs (the game itself lets no one choose brows); `0` leaves them out |
| `npc_body_tattoos` | 1 | NPC tattoos below the head as well; `0`: only head and neck |
| `other_studio_zones` | 1 | An NPC tattoo of a kind only the other character's studio sells is added to the matching zone tab |
| `piercing_metal` | 1 | NPC piercings, which come without a metal (black in the studio), are silver |
| `compare_hair` | 0 | For sorting out duplicates: NPC hairstyle tabs sorted by 3D model, tiles named with their group. Needs a game restart |
| `prices` | 1 | An NPC style costs what the shop item it is based on costs, NPC clothing what the stores' own pieces of its kind cost, from the cheapest to the dearest. 0: both are free. The game's own items keep their prices |
| `price_range` | 0 | Experimental. With prices on, an NPC style costs what one fixed game style of the same kind costs, so prices differ |
| `npc_outfits` | 1 | Loads the NPC outfit that contains a style when the style is shown in a shop or worn. `0`: loads only the outfits with the face tattoos |
| `face_tattoos` | 1 | Keeps the outfits of nine NPC models loaded that hold the gang face tattoos |
| `list_outfits_body_tattoos` | 0 | In test: NPC body tattoos in a studio list also load their NPC outfits (about 400 models) |
| `preload_npc_outfits` | 0 | `1` loads every NPC outfit (about 500) right after the game start instead of when needed. Not recommended |
| `npc_tiles_always` | 1 | The shop menus list every NPC style from the start, also while its NPC outfit is not loaded yet; the outfit is loaded when the tile is shown |
| `book_npc_styles` | 1 | A bought NPC style goes into the inventory like a real one |
| `play_as_body` | 1 | A lead that plays as another character takes its body shape and height too, and the clothes are fitted to that body; 0: only its face and skin |
| `play_as_met_only` | 0 (1 with Immersive) | A lead can only play as characters you have already met in this save; the list grows with the story, and a message names each new one (**You met a new playable character**). 0: all characters are available |
| `redress_after_load` | 1 | The mod remembers bought NPC styles itself and puts them back on after loading a save |
| `remove_entry` | 1 | Menu entries that take the mod's styles off the current character again, one at the barbers (tiles for hairstyles, beards, make-up with brows) and three in the tattoo studios (tattoos, piercings, grillz) |
| `remove_all_tiles` | 1 | With `remove_entry`: **Remove Mod Tattoos** and **Remove Mod Piercings** get a second tile that takes off every tattoo or piercing, the game's own too (they stay in your inventory) |
| `remove_nails_entry` | 1 | With `remove_entry` on, the nail salon gets such an entry too (a tab with one tile) |
| `remove_alert` | 0 | In test: the message after a removal is the game's alert screen with a button instead of a message card |
| `logo` | 1 | Tiles of NPC styles show `logo.png` |
| `mod_symbol` | 0 | Shows `symbol.png` over the logo's bottom right corner |
| `tile_numbers` | 1 | Tiles of the mod's styles show their place in the tab at the top left (drawn on `logo.png`) |
| `shop_grid` | 3 | The tiles of barbers, tattoo studios, nail salons and clothing stores: `3` a grid of 3 x 3 that scrolls down, `0` one row like in the game; the wardrobe and every other shop always use one row. Requires a game restart (Shops > Shop tiles) |
| `game_tabs_first` | 0 | 1: the mod's tabs come after all of the game's tabs. 0: they start in second place. Requires a game restart (Shops > Game's tabs first) |
| `random_beard` | 0 | Random look also gives Jason a random beard with a random colour |
| `start_message` | 1 | A message a few seconds after loading that says the mod is loaded (not on the first start, when the setup opens) |
| `ready_message` | 1 | With `preload_npc_outfits=1`: a second message once all NPC styles are loaded |
| `debug_log` | 0 | 1: every part of the mod writes its own log, for a bug report. 0: only the start, warnings, errors, updates and the install check (Help > Debug logs) |
| `developer` | 0 | For development: extra log lines and a menu action that writes data for the generators in `tools/` |
| `groups` | all | Kinds of styles the mod adds to the shops: `Hair,FacialHair,Brows,Makeup,Nails,Tattoos,Grills,Piercings` |

</details>

<details>
<summary><b>More keys</b> (the mod's menu sets most of them)</summary>

| Key | Default | Meaning |
|---|:---:|---|
| `menu_key_mod`, `menu_key_vk` | 3, 77 | The keyboard combo that opens the mod menu anywhere in the game: the keys to hold (0 Ctrl + Shift, 1 Ctrl + Alt, 2 Shift + Alt, 3 Ctrl, 4 Alt, 5 off) and the key to press (77 = M; a letter or F1 to F12) |
| `menu_pad` | right | The controller button that opens the mod menu while `[Random] pad_hold` (R3) is held: `right`, `left`, `up`, `y`, `x` or `none` |
| `notifications` | 2 | How many messages the mod shows: 0 none, 1 problems only, 2 problems and actions. The message that fitted styles are off is always shown in a window with an OK button |
| `shop_notices` | 1 | Messages show in the mod's own small window; `0`: the game's hint box |
| `notice_corner` | 0 | Corner of that window: 0 top right, 1 top left, 2 bottom right, 3 bottom left |
| `menu_sound_volume` | 20 | The mod menu plays the game's own menu sounds (open, close, move, tabs, pick, back); `0` switches them off. If the game's sounds are not available, the mod plays its own sounds at this volume (0 to 100) |
| `menu_shade` | 1 | How dark the mod menu's sides are over the game: `0` light, `1` normal, `2` dark (Settings > Menu shade) |
| `check_updates` | 1 | Asks GitHub whether a newer release exists: at game start a newer one is offered in a popup (Start update, Later, Open changelog), later in the game only a small message points to Settings > Updates |
| `update_check_minutes` | 30 | How often the check runs again while you play (0 = only at game start) |
| `auto_update` | 0 | 1: a newer release's Setup is downloaded at game start and checked against GitHub's SHA-256. It is installed only when you pick **Install when the game closes** (mod menu > Settings > Updates) |
| `pause_icon` | 1 | The ExtendedShops row in the pause menu shows the mod's logo |
| `tattoo_hair` | 1 | The Head & Neck previews of the mod's tattoos and piercings can tie the hair back |
| `logo_size` | 100 | Size of the logo on the tiles, in percent |
| `npc_outfit_keep_seconds`, `npc_outfits_max` | 90, 60 | How long an NPC outfit stays loaded after its styles were last shown, and how many at most |

Section `[Random]` holds what the random look panel sets (style, loop time, sound volume, categories, the controller
buttons), and `[Convert] game_folder=` names the game folder for fitting NPC styles. If the mod does not find the game
folder, it asks you to choose it when fitting starts and saves it here. `[Convert] fitting=` is `on` or `off` (the
switch Fit NPC styles; an ini of an earlier version is moved over once: on when any of its kinds `convert_hair`, ...
was on). `[Convert] fit_mode=` is `as_needed` (On demand: styles worn or looked at are fitted then) or `all` (All in
advance: every style in the background, again after an update that improves the fitting). `[Convert]
close_up_copies=done` is set by the mod after it has added close-up copies to styles fitted by version 1.2.1.
`[Random] keys_off=` lists the keys switched off on the Controls page (for example `panel_hide,tie_hair`); the random
look's controller combo is off with `pad_toggle=none`. `[Convert] report_key_mod=` and `report_key_vk=` are the combo
that reports a wrong style in a shop, counted like `menu_key_mod` and `menu_key_vk` (0 and 67 = Ctrl + Shift + C).

</details>

### Texts

Section `[Texts]`. The names of the mod's tabs, menu entries and tiles and a few messages can be changed here, for
example to give the mod another name. A text you change here is used in every language.

**Language:** the menu's page **Settings > Language** (`language` in the ini) sets the language of the mod's menu,
messages, panels and shop tabs: Automatic (the default: the game's language), English, German or French. The names in the
shops change at the next game start; the names of NPC styles, the logs and the Setup stay English.

**Adding a language:** **Settings > Translate the mod yourself** creates a file with all texts and opens its folder.
Changes to the file appear in the game immediately. For instructions, see [Translate the mod](#translate).

<details>
<summary><b>All texts and their defaults</b></summary>

| Key | Default |
|---|---|
| `mod_name` | `ExtendedShops` (badge and source line of NPC styles, title of the start message) |
| `npc_tab` | `NPCs` |
| `variants_tab` | `Variants` (tab of the hairstyle variants) |
| `own_tab` | `Standard` (tab of the game's own items in Facial Hair Color and Grillz) |
| `jason_tab`, `lucia_tab` | `Jason`, `Lucia` |
| `remove_entry`, `remove_tile` | `Remove Mod Styles` (barber's menu entry), `Remove Mod Hairstyles` (its first tile) |
| `remove_beards_tile`, `remove_makeup_tile` | `Remove Mod Beards`, `Remove Mod Make-up` (its other tiles) |
| `remove_tattoos`, `remove_piercings`, `remove_grillz` | `Remove Mod Tattoos`, `Remove Mod Piercings`, `Remove Mod Grillz` (tattoo studio's menu entries) |
| `remove_nails` | `Remove Mod Nails` (nail salon's tab) |
| `remove_all_tattoos`, `remove_all_piercings` | `Remove All Tattoos`, `Remove All Piercings` (the second tiles) |
| `removed_message` | `The mod's styles were taken off this character.` |
| `start_message` | `Version {version} loaded` (`{version}` = the mod's version) |
| `ready_message` | `All {count} NPC styles are ready` (only with `preload_npc_outfits=1`; `{count}` = number of NPC styles loaded) |
| `hair_variant` | `Variant` (name of a hairstyle tile's variants: Variant 1, 2, 3 ...) |
| `remove_beard_tile` | `Clean Shaven` |
| `alert_button` | `OK` (button of the alert screen with `remove_alert=1`) |

</details>

### Logo and symbol

`logo.png` and `symbol.png` in `bin\plugins\ExtendedShops\` can be replaced with your own pictures (PNG, square,
transparent, at most 512 × 512). A changed file is used from the next game start. Updates do not replace your own
picture. To restore the original, delete your file and install the mod again. The logo's source and generator are in
[`assets/logo`](../assets/logo).

### Files

All files of the mod are in `bin\plugins\ExtendedShops\`. The folder itself contains the settings, the main log and
the setup's files. All other files are in subfolders. Files from versions before 1.1.0 are moved there at the first
start and not deleted. To open the folder, use **Help > Open the mod folder** in the mod's menu.

<details>
<summary><b>All files</b></summary>

| File | Purpose |
|---|---|
| `ExtendedShops.ini` | Settings |
| `ExtendedShops.log`, `ExtendedShops.previous.log` | Log of this and the last session: its header, the mod's core and every warning and error. **Please attach it to bug reports.** |
| folder `logs\` | One log per part of the mod (`shop`, `styles`, `random`, `convert`, `fit`, `ui`, `update`, `dev`, `reload`, `install`), `summary.txt` (counts and codes of the session), `install_check.txt` (the result of the install check, as on the menu's Help page), `archive\` (older logs, deleted after 14 days). See [Logs](#logs) |
| folder `data\` | Your own data: `KeptStyles.txt` (NPC styles you bought, per character, for putting them back on after loading), `play_as.txt` (the character each lead plays as), `play_as_names.txt` (the names the game gives the characters you have seen, for "only characters you have met"), `category_fixes.txt` and `copy_check.txt` (your sorting from the Styles page), `TattooCameras.txt` (the cameras you picked for NPC tattoos), `RandomLookBackup.txt` and `UnderwearBackup.txt` (your own look while the random look or underwear mode is on, used to restore it, also after a crash), `UnderwearLook.txt` (the underwear sets for the random look), `install_check_seen.txt` (the incompatible mods the install check has already reported), `stats.txt` (the play stats on the menu's Start page). A `.bak` beside a file is its copy from the last start: the mod puts it back when a power cut left the file empty. To start over, delete the file itself; its copy goes with it |
| folder `converter\` | The converter that fits styles to your body: `esconvert.exe`, `ExtendedShops Converter.exe` (fits them without the game), `convert_models.txt` (the models it converts), `game_folder.txt` (the game folder, for the converter window), `converted.txt`, `convert_*.txt` (what it fitted, its progress and errors), `convert_tidy.request` (after a finished run: unlisted fitted files are deleted at the next start), `reported_styles.txt` (styles you reported as looking wrong), `body_fit_running.txt`, `body_fit_paused.txt` and `body_fit_unclear_ends.txt` (the crash guard: converted styles in use, switched off after a crash, sessions that did not end normally) and the folder `converted\` with the fitted files and `copies\` with the copies of styles for the other body |
| folder `languages\` | Your own translations (`es.po`) and `ExtendedShops.pot`, the file to translate from. Made by **Settings > Translate the mod yourself** |
| folder `cache\` | What the mod learned from the game while you played (`catalog.txt` with shop lists and items, `hair_kit_models.txt`, `pictures\` with the style pictures, ...). If you delete the folder, the mod creates it again |
| folder `reports\` | Files to read or to send in: `ExtendedShops_report_<time>.zip` and `ExtendedShops_worn_styles.txt` from the Help page, `exports\ExtendedShops_sorting_<time>.txt` from the Styles page |
| folder `update\` | The in-game update: the downloaded setup, its install log and `backup-<version>\` (a copy of your files from before the update) |
| folder `dev\` | Only with `developer=1`: dumps and tables of the developer tools |
| `before-1.1.0\` in a folder | Only when the update to 1.1.0 found a file twice (the old one at the top and a newer one in its folder): the old one is kept there. Nothing in it is used; delete it when everything works |
| `logo.png`, `symbol.png` | Tile picture and symbol |
| `installed.txt`, `Uninstall ExtendedShops.exe` | From the setup program: the list of installed files and the uninstaller |

</details>

<a name="logs"></a>

### Logs

<p align="center">
  <img src="screenshots/menu-help.jpg?v=3" alt="The page Help: what the mod is doing, the newest log lines and the log files" width="100%"><br>
  <sub>The page Help: what the mod is doing, the newest log lines and the log files</sub>
</p>

`ExtendedShops.log` holds the header (version, runner, game, character, settings), the core and every warning and
error of all parts. With **Debug logs** on (page **Help**, ini `debug_log`), each part writes its own file in `logs\`: `shop`, `styles`, `random`, `convert`, `fit`, `ui`,
`update`, `dev`, `reload` (hot reloads) and `install` (the install check). `logs\summary.txt` counts the lines and
codes of each session and states how the session ended. It is written when the game closes, one second after each
warning or error, and at a crash, including the place of the crash. If a crash could not be recorded, it is noted at
the next start.

Every line has the same columns: `time | level | area | code | text | key=value`. Levels are `ERROR`, `WARN`, `INFO`
(the core, `update` and `install` always, the other parts with `debug_log=1`) and `DEBUG`, `TRACE` (only with `developer=1`). Every warning and error has a fixed code such as
`CONV-E01`; [the log codes](notes/log-codes.md) list them with their meaning and likely cause. The same line many
times in a row is written once, followed by `same as above xN`. Old logs are archived: a full file (4 MB for
`ExtendedShops.log`, 2 MB for a part) goes to `logs\archive\`, the last session's files are kept as `.previous.log`
and go to the archive at the next start, and archived files are deleted after 14 days or when the archive grows above
64 MB (oldest first). After an update the first start also removes log files of earlier versions that nothing writes
any more. The mod's menu shows them on the page **Help**. Section `[Log]` of the ini: `level` (`info`, `warn`,
`error`), `debug_areas` / `trace_areas` (with `developer=1`: `all` or a list such as `styles,convert`),
`archive_days`, `archive_mb`.

<a name="help-sorting"></a>

<img src="images/readme/section-sorting.jpg?v=5" alt="Help sort the styles" width="100%">

The mod sorts more than 6,400 NPC styles into the shop tabs, based on the game's data. Some of them are in the wrong
tab, for example a medium hairstyle in the Short tab, and some look exactly like another style. You can correct both
in the game. If you send in your sorting, it can become the default for all players. Nothing is bought while you sort,
and your own look is restored when you stop.

### Start

1. Open the mod's menu (pause menu → **ExtendedShops**, or vise-menu).
2. Go to the page **Styles** in the page bar on the left (D-pad / arrow keys left, then down).
3. Pick a tool and press <kbd>A</kbd> / <kbd>✕</kbd> / <kbd>Enter</kbd>. The menu closes, the camera turns to your
   character's face and the tool's panel opens. Your character then wears one style after the other.

<p align="center">
  <img src="screenshots/menu-styles.jpg?v=2" alt="The page Styles of the mod's menu, with the two tools on the right" width="100%"><br>
  <sub>The page Styles of the mod's menu, with the two tools on the right</sub>
</p>

The bottom of the panel shows the buttons for the controller or keyboard you use.

### Sort styles into the right tabs

The panel is called **Sort styles**. It shows one tab of one list at a time: the list on top (for example
*Hairstyles*), the tab open now in capitals (for example *SHORT*), then the style your character wears ("Style 3 of
120") and every tab of the list. The cursor starts on the tab the style is in now (`filed here`).

1. Look at the style. Turn the camera with <kbd>X</kbd> / <kbd>□</kbd> / <kbd>Del</kbd> (front, left, back, right),
   for example to see a ponytail or a bun.
2. If the tab is correct, press <kbd>A</kbd> / <kbd>✕</kbd> / <kbd>Enter</kbd>. The next style is shown.
3. If the tab is wrong, choose the correct one with up / down and press <kbd>A</kbd> / <kbd>✕</kbd> /
   <kbd>Enter</kbd>. The line under the list describes which styles belong in the chosen tab. The style is moved and
   the next one is shown.
4. When a tab is done, open the next one with <kbd>LB</kbd> <kbd>RB</kbd> / <kbd>L1</kbd> <kbd>R1</kbd> /
   <kbd>PgUp</kbd> <kbd>PgDn</kbd>. After the last tab of a list, the next list opens.
5. Stop with <kbd>B</kbd> / <kbd>○</kbd> / <kbd>Esc</kbd>. The next time, the tool opens the same tab again.

<p align="center">
  <img src="screenshots/sort-styles.jpg?v=3" alt="The Sort styles panel with a hairstyle on the character" width="100%"><br>
  <sub>The Sort styles panel with a hairstyle on the character</sub>
</p>

Other buttons: left / right shows another style without moving anything; <kbd>Y</kbd> / <kbd>△</kbd> /
<kbd>Space</kbd> shows all styles of the tab one after the other (press again to pause). Moving a style back to the
tab marked `mod's own` undoes your change.

| List | Tabs and what belongs in them |
|---|---|
| **Hairstyles** | **Short**: above the ears · **Medium**: down to the chin or shoulders · **Long**: past the shoulders · **Braids**: cornrows, box braids, French braids, pigtails · **Buns**: tied up into a knot on the head (also half bun, top knot) · **Ponytails**: tied back into one tail · **Dreads**: dreadlocks · **Afro**: big round natural curls (also afro puffs) · **Mohawk**: a strip of hair in the middle, the sides shaved or short |
| **Hair colours** | **Blonde**: golden or yellow · **Brown**: light to dark · **Black** · **Platinum**: very light, silver-white · **Bleach Blonde**: bleached, light yellowish white · **Red & Fantasy**: red, ginger and unnatural colours (blue, pink, green ...) · **Other**: grey, mixed, two-tone |
| **Beards** | **Beard**: on chin and cheeks (also stubble, goatee) · **Moustache**: hair above the upper lip only |
| **Piercings** | **Set**: several piercings in one style · **Earring**: lobe or upper ear · **Nose** · **Lips**: in or around the lips · **Brows**: in the eyebrow · **Other**: none of these |
| **Moustache colours**, **Beard colours** | **Black**, **Brown**, **Blonde**, **Red** (also ginger), **Grey & White** (also silver), **Green**, **Blue**, **Other** (pink, purple, mixed). They all start in **Not sorted**: the game's data has no colour name for them |

How to decide:
- Sort by what you see on your character, not by the style's name.
- If a style fits two tabs, choose the tab in which a player would look for it first: long braids under **Braids**, a
  long ponytail under **Ponytails**.
- If you are not sure, leave the style in its tab and press <kbd>A</kbd>.

Your changes are saved immediately in `data\category_fixes.txt`. The shops show them **after a game restart**.

### Find styles that look the same

The panel is called **Find copies**. Some NPC styles have the same game data as another style. Most of them look the
same, a few do not. 447 hair and beard colours, hairstyles, piercings and nails that are proven copies have already
been removed from the mod. The remaining groups can only be checked by looking at them. The tool shows one group at a
time: **D** groups (styles with the same data), **H** groups (a hairstyle of the game and the NPC hairstyles made from
the same 3D model) and **U1** / **U2** (moustache and beard colours that no shop sells).

1. Switch through the styles of the group with left / right. <kbd>Y</kbd> / <kbd>△</kbd> / <kbd>Space</kbd> shows the
   styles of the group in a loop.
2. If all styles look the same, press <kbd>A</kbd> / <kbd>✕</kbd> / <kbd>Enter</kbd> (**Yes, the same**). If there is
   any difference, including the colour or a detail at the back, press <kbd>X</kbd> / <kbd>□</kbd> / <kbd>Del</kbd>
   (**No, they differ**).
3. Up / down goes to the next or previous group.
4. Stop with <kbd>B</kbd> / <kbd>○</kbd> / <kbd>Esc</kbd>. The next time, the tool continues with the same group.

<p align="center">
  <img src="screenshots/find-copies.jpg?v=3" alt="The Find copies panel with a group of hairstyles" width="100%"><br>
  <sub>The Find copies panel with a group of hairstyles</sub>
</p>

In **U1** and **U2** each row is one colour: mark every colour that looks different from the rest with <kbd>X</kbd> /
<kbd>□</kbd> / <kbd>Del</kbd> (**Outlier**, again to undo), then press <kbd>A</kbd> / <kbd>✕</kbd> / <kbd>Enter</kbd>
(**All others same**). <kbd>LB</kbd> <kbd>RB</kbd> / <kbd>L1</kbd> <kbd>R1</kbd> / <kbd>PgUp</kbd> <kbd>PgDn</kbd>
moves the style shown one place up or down, so that similar styles are next to each other.

Your answers are saved in `data\copy_check.txt`. If you marked a group as the same, the shops only list its first
style **from the next game start**. Styles of the game are never removed. The Styles page shows your progress ("12 of
485 groups checked").

### Send in your sorting

1. On the Styles page press **Export my sorting**. It writes both lists into one file,
   `plugins\ExtendedShops\reports\exports\ExtendedShops_sorting_<date>_<time>.txt`, and opens the folder with the file marked.
   The file holds only the styles' keys and names, your answers and the mod's version, nothing about you or your PC.
2. [Open a new issue on GitHub](https://github.com/iMex6K/ExtendedShops/issues/new) (a free GitHub account is needed),
   title it *Sorting export*, drag the file into the text box and submit. If a style looks broken, report it in a [bug
   report](#found-a-bug) instead.
3. After it has been checked, your sorting is added to the mod with an update. Styles you moved yourself stay in the
   tab you chose, also after updates.

The mod does not send the file itself. For all buttons and details of both tools, see [copy-check.md](copy-check.md).

<a name="translate"></a>

## Translate the mod

The mod's menu, messages, panels, shop tabs and tiles can be shown in any language. English, German and French are
included. You can add another language or improve one of these. You need no programming, only a text editor or
[Poedit](https://poedit.net) (free).

### Make a translation

1. Open the mod's menu and choose **Settings > Translate the mod yourself**. The mod writes `ExtendedShops.pot`, the file
   with all texts, into `plugins\ExtendedShops\languages\` and opens the folder. If you play in a language the mod
   already has, its `.po` file is there too. Change that file instead and go on with step 4.
2. Open `ExtendedShops.pot` in Poedit, choose **Create new translation** and your language, and save the file in the same
   folder under the short code of the language, for example `es.po`, `pl.po` or `pt_BR.po`. In a text editor, copy the
   file under that name and fill in the lines `msgstr ""`.
3. Set `X-Language-Name` at the top of the file to the language's own name, for example `Español`. The menu shows this
   name. In Poedit it is under **Translation > Properties > Extra headers**.
4. Choose your language in **Settings > Language**. While the menu is open, every save of the file appears in the game
   within two seconds. The names in the shops change at the next game start.

You do not have to translate everything. Texts without a translation stay English.

### What to watch for

- **Names in braces** such as `{count}` or `{name}` are filled in by the mod. Do not change them. You can move them within
  the sentence. If the braces differ from the English text, the text stays English.
- **Length:** keep the text about as long as the English one. Longer text gets smaller, wraps or ends in "…".
- **Special characters:** keep `\n` (line break), `\"` and `\\`.
- **Buttons, files and ini keys** such as `LB`, `R3` or `ExtendedShops.ini` stay as they are.

### Send in your translation

Your translation can become part of the mod, so that all players can choose it.

- **With a pull request:** put the file into the folder `languages/` and open a pull request to the branch `dev`.
- **Without a pull request:** pack the file into a zip and attach it to a [feature
  request](https://github.com/iMex6K/ExtendedShops/issues/new?template=feature_request.yml).

Send in only your own work. The [licence of contributions](../.github/CONTRIBUTING.md#licence-of-contributions) applies.

### What stays English

The names of the NPC styles and NPC clothing, the logs, the details of the install check, the Setup, the uninstaller and
the converter window cannot be translated. More details are in [Translating](translating.md).

<a name="other-mods"></a>

<img src="images/readme/section-other-mods.jpg?v=5" alt="Other mods" width="100%">

Most mods work together with ExtendedShops without further settings. The first part applies to every mod, the pages
below to the mods we know more about. Mods with known conflicts are also listed in the setup's overview and on the menu
page **Help**.

### Mods with their own page

| Mod | Works together | What to know |
|---|---|---|
| **[Protagonist Swap](#protagonist-swap)** | Yes, with two settings | Play as is disabled |
| **[Modmee](#modmee)** | Partly | Can remove bought styles, Play as is disabled |
| **[Kerosene](#kerosene)** | At your own risk, it uses another mod loader | Body Shape has little or no effect while you play as another character |
| **[Wardrobe Studio](#wardrobe-studio)** | Yes | NPC clothing is disabled |

### How ExtendedShops treats every other mod

- **Looks from other mods:** ExtendedShops does not overwrite a look that another mod gives your character. It only
  puts its styles on after you load a save, after a character switch and when you buy a style.
  - If the other mod's look has no style of a kind, your bought style of that kind stays on.
  - If the other mod's look has its own style of that kind, it replaces yours, also after loading a save.
  - You still own the replaced style. To wear it again, put it on in a shop.
- **Body sliders of other mods:** they work as usual while Jason and Lucia have their own body. If you use [Play as](#play-as),
  ExtendedShops keeps the body of the character you chose, so the sliders have little or no effect. This is intended.
- **Mods that change the same game functions**, such as the text lookup: ExtendedShops calls their changes as well.
- **Other mod loaders:** ExtendedShops is only tested with VISE. You use other loaders at your own risk.
- **vise-menu** is optional. Its <kbd>F4</kbd> menu has an entry that opens the mod's menu.

<a name="protagonist-swap"></a>

<img src="images/readme/section-protagonist-swap.jpg?v=6" alt="Protagonist Swap" width="100%">

You can use **Protagonist Swap** together with ExtendedShops. This needs the settings below. [Play as](#play-as), the
character selection of ExtendedShops, is disabled while Protagonist Swap is loaded, because both mods give Jason and
Lucia another look. The character you chose there stays saved and is used again without Protagonist Swap.

### Set it up

In Protagonist Swap's F5 menu, under the character:

1. Set **Body** to **Lucia's own** (or Jason's own). With **Body: theirs**, Protagonist Swap skips the game's wardrobe,
   barber and shops, so you can't buy or preview anything there.
2. Set **Wardrobe** to **On**. With **Off**, Protagonist Swap keeps its own outfit on and the shops do not show
   previews.
3. Save the game and load this save with **Load Game**. Do not use Continue, because it loads the autosave. The
   wardrobe and the shops only work for the new character after this step. Repeat it whenever you choose another
   character or change Body. According to Protagonist Swap, versions from 3.0 on only need it after a change of Body.

### What happens to your styles

Bought styles belong to Jason or Lucia. The character you choose wears them, also after saving and loading. The remove
tiles at the barber restore the character's own hairstyle, beard and make-up. If the character has a different face,
ExtendedShops [fits the styles](#fitted-to-your-body) to it.

<p align="center">
  <img src="images/shots/other-mods-raul.jpg" alt="Raul from Protagonist Swap with an NPC hair colour" width="49%">
  <img src="images/shots/other-mods-vicki.jpg" alt="Vicki from Protagonist Swap with an NPC hairstyle" width="49%"><br>
  <sub>Raul and Vicki from Protagonist Swap with styles bought in ExtendedShops</sub>
</p>

### Limits

These problems are caused by Protagonist Swap, not by ExtendedShops:

- Picking characters quickly in the F5 menu can crash the game. Wait about a second after each pick.
- With some characters, for example Raul, the previews in the tattoo studio do not show bought styles and grillz.

<a name="modmee"></a>

<img src="images/readme/section-modmee.jpg?v=5" alt="Modmee" width="100%">

**Modmee Character Editor** is not fully supported yet. Modmee applies its own saved look again and again, which can
remove styles you bought in the shops. To prevent this, Modmee has to read the bought styles through the [mod
API](#mod-api) of ExtendedShops. This requires an update of Modmee.

- **Hairstyle previews:** if the barber shows no hairstyle previews while Lucia uses a Modmee character, add the line
  `dress_gate=0` to Modmee's `modmee.ini`. Without this line, Modmee replaces the outfits of the shop's preview
  character.
- **Faces:** ExtendedShops [fits the styles](#fitted-to-your-body) to the faces of Modmee characters.
- **[Play as](#play-as)** is disabled while Modmee is loaded, because both mods give Jason and Lucia another look. The
  character you chose there stays saved and is used again without Modmee.
- **Body sliders:** ExtendedShops 1.3.0 switches them off. This is fixed in later versions.
- **Imported characters:** Modmee cannot load them while ExtendedShops is installed, because both mods need the same
  game function. Remove ExtendedShops from the game's folder for as long as you want to use them.

<a name="kerosene"></a>

## Kerosene

**Kerosene** is a mod menu for the mod loader ViceHook. VISE 0.9.8 can load it too: copy `Kerosene.asi` and the folder
`Kerosene` into the folder `mods` beside VISE. Kerosene 0.14.5 was tested with ExtendedShops this way. You use ViceHook's
own loader beside VISE at your own risk.

- **Clothes and hair** you put on in Kerosene's wardrobe follow the [rules for every other mod](#other-mods).
- **Body Shape:** the sliders work while Jason and Lucia have their own body. If you use [Play as](#play-as), ExtendedShops
  keeps the body of the character you chose, so the sliders have little or no effect. This is intended. To use
  them again, select Jason or Lucia on the menu page **Play as**, or switch off **Body shape and height** there.
- **Heavy Weight**, an add-on for Kerosene, changes the same body. The same applies to it. After you used Play as, its
  fat levels can show only in part. Load a save in that case. You do not have to restart the game.
- **Body Shape is locked:** ExtendedShops 1.3.0 switches Body Shape and Heavy Weight off. This is fixed in later
  versions. Update ExtendedShops and restart the game.
- **ExtendedShops no longer starts:** the loaders of VISE and Kerosene are both called `xinput1_4.dll`. If Kerosene's
  installer replaces the file of VISE, VISE does not start any more. The replaced file is in the folder
  `Kerosene-backup`.
- **Controller:** Kerosene 0.14.5 fixes button presses that counted twice, according to its changelog. Update Kerosene
  if the controller behaves strangely.

<a name="wardrobe-studio"></a>

## Wardrobe Studio

[NPC clothing](#npc-clothing) is disabled while **Wardrobe Studio** is loaded. Hair, beards, tattoos and all other
styles are not affected.

NPC clothing you already bought can be lost from your save if Wardrobe Studio does not have the same piece. Keep a copy
of your save from before you install Wardrobe Studio.

<a name="troubleshooting"></a>

<img src="images/readme/section-troubleshooting.jpg?v=5" alt="Troubleshooting" width="100%">

### The mod doesn't start

1. Open `vise.log` in the runner's `bin` folder (on Vodka, next to `vodka.exe`). It lists the plugins VISE loaded.
2. If there is no `vise.log`, VISE is not installed in this runner. Run the setup again and select the installation of
   VISE.
3. If `ExtendedShops.asi` is not in the list, the mod is in the wrong folder. Move it to the `plugins` folder next to
   `vise.ini`.
4. If it is in the list but the mod does not work, check the game build. The mod only works on 1.0.2.1.

### The setup doesn't find your runner

Press **Add folder** and pick the folder with the runner's program, on Vodka the one with `vodka.exe`.
AmericasLauncher keeps its runners in `%LOCALAPPDATA%\AmericasLauncher\sources\`; if it built Vodka itself, the
program is in the subfolder `target\release`.

### ExtendedShops is missing from the pause menu

Open the menu with <kbd>Ctrl</kbd> + <kbd>M</kbd> or <kbd>R3</kbd> + D-pad right. The pause menu row needs VISE 0.9.7 or
newer.

### Shops and styles

| What you see | What to do |
|---|---|
| A tab is empty or short | NPC styles are loaded when the shop shows them. Wait a few seconds, then close the menu and open it again |
| No NPC clothing in a store | NPC clothing is on the racks with the store's own pieces, see [Where to find NPC clothing](#npc-clothing-racks). Check that **NPC clothing** is on (menu page **Shops**) and that Wardrobe Studio isn't loaded |
| A shop has only some of the styles | Each shop has its own range in the preset Immersive. Turn on **Everything in every shop** on the page **Shops** |
| A style floats or is in the wrong place | Check that **Fit NPC styles** is on; the preset Lite turns it off. If the style still does not fit, report it in the shop with <kbd>Ctrl</kbd> + <kbd>Shift</kbd> + <kbd>C</kbd> or <kbd>R3</kbd> + D-pad down. The mod then fits it again |

### Your character

| What you see | What to do |
|---|---|
| A bought style is gone | Another mod has probably replaced it with its own style. You still own the bought style. Put it on again in a shop |
| Fitted styles are off after a crash | The mod switches them off if the game crashes while loading one. To switch them on again, open the menu page **Fit NPC styles** and press **Use fitted styles again** |
| Jason or Lucia is invisible or has no head | Wait a few seconds after loading. If nothing changes, use **Repair invisible character** on the menu page **Help**, then save |
| Styles are missing after you removed the mod | The game cannot show NPC styles without the mod. Install the mod again, or follow the order under [Uninstalling](#uninstalling) when you remove it |

### Get a save back

1. Close the game and open `%LOCALAPPDATA%\ExtendedShops\Save backups`.
2. Open the folder of your runner, then the folder with the date you want. The file `from.txt` in it contains the
   original location of the saves.
3. Make a copy of the current saves in that location, then replace them with the backup.

If the problem remains, check the [known issues](#known-issues) and [report it](#found-a-bug).

<a name="known-issues"></a>

<img src="images/readme/section-known-issues.jpg?v=5" alt="Known issues" width="100%">

- **Some styles do not fit correctly.** Hair can float or clip into the head, and grillz can be in the wrong place.
  Please [report](#found-a-bug) styles that do not fit.
- **Some NPC clothing is displayed incorrectly.** A piece can hide part of the body or be invisible, and some shirts
  poke through a jacket. Not all of the 27,800 pieces have been checked in the game. To take a piece off, use a
  changing room or the wardrobe. Please [report](#found-a-bug) such pieces and collect several of them, with their
  names, in one report.
- **A hidden jacket comes off when you buy a shirt.** If you hide your jacket in the store and then buy a shirt, you no
  longer wear the jacket. The game does the same with its own shirts. Show the jacket before you buy, or put it on again
  at the wardrobe.
- **"Remove all styles of the mod" can leave NPC clothing on.** The mod replaces NPC clothing with clothes of the game
  that you own. If you own no matching piece, the NPC piece stays on. Before you uninstall the mod, put on a piece of
  the game instead and save.
- **Some of the game's make-ups come off only in part.** This concerns make-ups with brows or lashes of their own. The
  tile can show them as not applied. To take such a make-up off, use "Remove Mod Make-up" at the barber.
- **Ear piercings come off while a mask covers the ears.** The game never shows both. NPC piercing sets and ear lobe
  piercings come back when you take the mask off.
- **Some of the new NPC tattoos show nothing.** Not all of the 1,000 new tattoos have been checked in the game. Please
  [report](#found-a-bug) tiles without a tattoo.

<a name="found-a-bug"></a>

<img src="images/readme/section-bug.jpg?v=5" alt="Found a bug?" width="100%">

> [!TIP]
> Look at [Troubleshooting](#troubleshooting) and the [known issues](#known-issues) first.

### From the mod's menu

<p align="center">
  <img src="screenshots/menu-help.jpg?v=3" alt="The page Help with Report a problem on GitHub" width="100%"><br>
  <sub>The page Help with Report a problem on GitHub</sub>
</p>

1. Open the menu page **Help**, turn on **Debug logs** and make the problem happen again.
2. On the same page press **Report a problem on GitHub**. The mod saves your logs in a zip file and
   opens its folder. It also opens the bug report form in your browser, with version, runner and start already filled
   in.
3. Drag the zip into the form, or paste it with <kbd>Ctrl</kbd> + <kbd>V</kbd>.
4. Write what you did, what happened and what you expected. Add a screenshot if the problem is visible in the game.
   Submit the form.

You need a GitHub account. The mod does not send the report itself.

<details>
<summary><b>What is in the zip</b></summary>

The file is `plugins\ExtendedShops\reports\ExtendedShops_report_<time>.zip`. It holds:

- `report.txt`: version, runner, settings, worn styles and the end of `vise.log`
- the logs of this and the last session, `summary.txt` and `install_check.txt`; older sessions are left out

Your Windows user name in paths and the computer name are replaced by `<user>` and `<pc>`.

</details>

### By hand

[Open an issue](https://github.com/iMex6K/ExtendedShops/issues/new?template=bug_report.yml) and add:

1. `ExtendedShops.log` and the folder `logs` from `bin\plugins\ExtendedShops\`, and `bin\vise.log`. After a crash,
   also add the `.previous.log` files, because the game writes new logs at the next start.
2. The mod's version (first line of the log) and the other mods and scripts you use.
3. What you did, what you expected, and a screenshot if the problem is visible in the game.

<a name="for-modders"></a>

<img src="images/readme/section-modders.jpg?v=5" alt="For modders" width="100%">

This chapter describes how the mod works, what is known about the game's shops and how to build the mod.

### How it works

The shops use natives to query which items a list contains, whether a shop sells an item and whether it is unlocked.
ExtendedShops hooks these natives. The game's own function runs first. For style items, the hook then changes a "no"
to a "yes" or returns a longer list.

**NPC styles** are styles (kits) no shop sells. In this game an item's key is its kit hash, so an item with an NPC
kit's hash as key shows that NPC style, if the item database accepts it. The mod makes it accept it in two ways:

1. Every ITEMDATABASE, INVENTORY and UNLOCK native that gets an NPC style's key is answered for a real item of the
   same kind (the template) instead, and item info handed back names the NPC key again.
2. At game start, before a saved game is loaded, the mod copies the template's entries in the game's item tables for
   every NPC style, with the key changed. From then on the inventory books, saves and dresses an NPC style like a
   real one.

**NPC outfits:** many NPC styles are only in the game's kit store while an NPC that wears them is loaded. Loading the
first outfit of an NPC model brings all its kits along, so when a shop shows an NPC style or the player wears one, the
mod asks the game to load one outfit of a model that holds it and keeps it for the session. Which kit belongs to which
model and category is in generated tables, so lists and tabs need no loaded kit. No NPC is created.

**The logo** is a texture of the mod's own with an asset entry of its own; the mod answers the tile picture's size,
loaded and lookup questions for its key.

**Own tabs and entries** (NPCs, Jason / Lucia, Remove Mod Styles) are extra nodes in the shop's menu tree, answered in
the hooks of the menu natives; their titles and item names come from a hook on the game's text lookup.

**Putting styles back on** after loading works like the game's own shops do it: copy the player's look into an outfit
collection, put the kept styles into it, let the game load it and apply it to the player.

<details>
<summary><b>Source files</b></summary>

The sources are in `src/<module>/`: `plugin` (entry point, ini, menu pages), `shop` (shop lists, hooks, item tables),
`styles` (kept styles, random look, tattoo camera), `fit` (fitting styles to the body), `ui` (the mod's window,
messages, input), `game` (game calls and helpers), `dev` (research tools) and `generated` (tables written by the
scripts in `tools/`).

| File | Purpose |
|---|---|
| `plugin_main.cpp` | Plugin entry, log, reading the ini, tick |
| `folder_migration.cpp`, `mod_files.cpp` | Where the mod's files live (`data\`, `converter\`, `cache\`, `reports\`, `dev\`) and moving the files of versions before 1.1.0 there at the start |
| `hot_reload.cpp` | What one copy of the mod hands to the next on a hot reload (the shop visit, labels), its own log `logs\reload.log` |
| `plugin_menu.cpp`, `plugin_shops_page.cpp`, `plugin_controls_page.cpp`, `plugin_convert_page.cpp`, `plugin_pause_menu.cpp`, `plugin_random_settings.cpp`, `plugin_internal.hpp` | The pages of the mod's menu, the converter page, the pause menu row, the random look's settings; what these units share |
| `mod_gui.cpp`, `mod_gui_draw.cpp`, `overlay_toast.cpp`, `notify.cpp`, `input_device.cpp`, `ui_font.cpp`, `ui_look.cpp`, `markdown.cpp`, `notes_view.cpp` | The mod's own menu window (window and input; its drawing in `mod_gui_draw`), the small message window and side panels, input, their fonts (Roboto, Anton, Permanent Marker, built in) and their shared look (colours, plates, panels, chips, keys: `ui_look`, pictures from `tools/gen_gui_art.py`); the changelog full screen, read and laid out like GitHub's release page |
| `config.cpp` | The ini |
| `style_rules.cpp`, `catalog_file.cpp` | Which lists are style lists and which items they get (no game code) |
| `native_hooks.cpp` | Hooks on the shop natives, the unlock checks and the item lookup; `install_hooks` puts the hooks of the units below in place |
| `native_hooks_lists.cpp`, `native_hooks_tabs.cpp`, `native_hooks_ui.cpp`, `native_hooks_logo.cpp`, `native_hooks_internal.hpp` | What a shop list holds, the mod's own tabs in the shop tree, text lookup and item marks, the logo on the tiles |
| `native_aliases.cpp` | NPC style keys in the item natives, purchase and preview watch, other look mods |
| `item_tables.cpp` | Copies template entries into the item tables for every NPC style |
| `item_lookup_stub.cpp` | The way from the middle of the game's item lookup into the mod and back: its first bytes stay the game's, so VISE and other mods can hook it for clothing of their own |
| `unlock_check_stub.cpp` | The same for the purchase's unlock check, so clothing that other mods add through VISE can be bought beside ExtendedShops |
| `item_texts.cpp`, `item_marks.cpp` | Names, badge and source line of the mod's items |
| `category_fixes.cpp` | Kinds corrected by hand (`data\category_fixes.txt`, made with Sort styles, [copy-check.md](copy-check.md), and the shipped `generated/default_category_fixes.hpp` from `tools/gen_default_category_fixes.py`): which tab of a row lists an NPC style |
| `hair_bodies.cpp` | The body each NPC hairstyle is made for (`generated/hair_bodies.hpp` from `tools/gen_hair_bodies.py`), for the switch `hair_own_body` and the random look |
| `style_copies.cpp` | Copies left out of the shops: the proven ones (`generated/proven_copies.hpp` from `tools/gen_identical_styles.py`, [styles/proven_copies.md](styles/proven_copies.md)) and the groups marked the same in `data\copy_check.txt`; a kept copy counts as its original |
| `list_coverage.cpp` | Developer check: which NPC styles the shop lists held this session (`reports\shop_coverage.txt`, [list-coverage.md](list-coverage.md)) |
| `shop_tabs.cpp`, `mod_actions.hpp` | Own tabs and the Remove Mod Styles entry |
| `remove_prompt.cpp` | The barber's Remove Makeup per make-up tab, the plain look on the tile after it, no leftover prompt on other tiles |
| `kept_styles.cpp` | Remembers bought NPC styles and puts them back on after loading; its tick drives the units below |
| `kept_styles_dressing.cpp`, `kept_styles_booking.cpp`, `kept_styles_npc_dressing.cpp`, `kept_styles_load_steps.cpp`, `kept_styles_character_steps.cpp`, `kept_styles_settings.cpp` | Dressing the character with the kept styles, booking them into the game's inventory, dressing an NPC for the developer tests, the tick's steps around loads and for the other character and the shop, the settings the rest of the mod sets |
| `kept_styles_purchase.cpp`, `kept_styles_removal.cpp`, `kept_styles_garments_off.cpp`, `kept_styles_tied_hair.cpp` | What a shop previews and sells, taking styles off again, hair tied back in the tattoo studio |
| `kept_styles_random.cpp`, `kept_styles_random_panel.cpp`, `kept_styles_look_backup.cpp`, `kept_styles_underwear.cpp`, `kept_styles_face_camera.cpp`, `kept_styles_copy_check.cpp` | The random look: rolling, its controls and panel, the look before it, underwear only, the face camera, the copy check of styles with identical data and Fix categories |
| `kept_styles_worn_look.cpp`, `worn_look.cpp` | The clothing each lead wears, remembered in the save and put back on after a load |
| `kept_styles_handover.cpp` | The shop visit in progress, handed to the next copy on a hot reload |
| `kept_styles_look_loss.cpp` | Writes to the log why bought styles left the character's look and what put them back on (only when something changed) |
| `kept_styles_self_test.cpp`, `kept_styles_copies_loop.cpp`, `kept_styles_inventory_test.cpp`, `kept_styles_test_dressing.cpp`, `kept_styles_skin_probe.cpp`, `kept_styles_internal.hpp` | Developer self-tests, the loop test of per-character copies ([copies-loop-test.md](copies-loop-test.md)), the inventory test ([inventory-test.md](inventory-test.md)), the skin probe ([skin-probe.md](skin-probe.md)) and the dressing they share; what the `kept_styles*` units share |
| `convert_files.cpp` | The converter's files as the game and the converter window both read them: game folder, progress, time left, the list of styles to fit first |
| `convert.cpp`, `body_fit.cpp` (and its parts `body_fit_probe`, `_load`, `_kit_store`), `body_fit_guard.cpp`, `body_fit_crash.cpp`, `tools/esconvert` (Rust) | Fitting styles to the other body: starts the converter, uses its results |
| `copies.cpp`, `copies_hooks.cpp`, `stand_ins.cpp` | Per-character copies: a converted style is its own model for the other body, and each body's look wears it; a face piece made for the other body without a copy is drawn by the body's own one |
| `kit_templates.cpp` | The game's grill templates (NPC Grillz offered by the mod) made wearable kits |
| `grill_colours.cpp`, `tools/gen_grill_colours.py` | The mod's own grill colours: a game grill's kit under a name of its own with other palette colours |
| `hair_variants.cpp` | Hairstyles of one 3D model on one tile |
| `update_check.cpp`, `portrait_refresh.cpp` | Check for a newer release, the character wheel's portrait |
| `auto_update.cpp`, `release_info.cpp`, `web_get.cpp`, `semver.hpp`, `update_test_source.cpp` | Download a newer release's Setup, check its SHA-256, back up and install when the game closes; read GitHub's release answer; one HTTPS request; version order by SemVer (shared with the setup); a local stand-in for GitHub to test the update (developer=1, [update-test.md](update-test.md)) |
| `plugin_style_tools_page.cpp` | The sorting rows of the Styles page: starts Sort styles and Find copies, their progress, the export |
| `install_check.cpp`, `install_check_lists.cpp`, `plugin_install_page.cpp` | The install check: VISE, the mod's files, the fitted styles, other mods and the clash list (the setup's `conflicts.ini`, built in), its rows on the Help page and `logs\install_check.txt` |
| `npc_outfits.cpp` | Loads the NPC outfits that bring the NPC styles shown or worn, and the face tattoos |
| `tattoo_camera.cpp` | Camera choice for NPC tattoos (Page Up / Page Down, `data\TattooCameras.txt`) |
| `safe_lock.cpp` | Locks that log instead of hanging when a hook is entered twice |
| `game_call_mark.cpp`, `thread_stop.cpp` | The last game call (named at a crash, a hang and the unload); stopping the mod's threads at an unload with a time limit |
| `process_end.cpp` | Tells a normal close of the game from a crash (hook on the process end), so converted styles stay on after a close |
| `log.cpp`, `log_codes.hpp`, `plugin_log_pages.cpp` | The one logger (levels, areas, codes, rotation, summary), its code table, the status and log rows of the Help page |
| `mod_picture.cpp`, `hud_card.cpp`, `start_message.cpp` | Logo on the tiles, the start message card |
| `tile_numbers.cpp` | The logo with each tile's place in its list, one picture per number, made while no shop menu is open |
| `game_calls.cpp`, `game_image.cpp`, `game_window.cpp`, `text.cpp`, `title_imports.cpp` | Finding the game image and its imports, calling native handlers directly, the game's window, text conversion |
| `hook_target.hpp` | What stands where a hook goes: the game's code, another mod's jump with the game's code behind it (hooked over, both run), or an unknown build (left alone) |
| `hook_code.hpp` | Puts a hook on a game function once its first bytes are checked |
| `played_body.hpp` | Who is played and on which body: the two leads' model, inventory and character, and the body of any other model from the game's "is male" answer (for mods that swap the player's look or model) |
| `virtual_items.cpp` | Which NPC style borrows from which real item |
| `style_dump.cpp`, `character_kit_scan.cpp`, `ui_research.cpp`, `hook_times.cpp` | Developer tools (only with `developer=1`) |
| `model_probe.cpp` | Developer research probe (only with `developer=1`): what a mod that swaps the player's look, head or model changes on the played ped, in `dev\model_probe.txt` ([model-probe.md](model-probe.md)) |
| `start_watch.cpp`, `hook_count.cpp` | Developer start watch (only with `developer=1`): every hook and game call of the mod from the game's start to the first loaded save, in `logs\start.log` ([start-watch.md](start-watch.md)) |
| `recorder.cpp`, `recorder_scene.cpp`, `recorder_data.cpp`, `recorder_filter.cpp`, `recorder_internal.hpp`, `tools/logq.py` | Developer recorder (only with `developer=1`): the game's native calls with their triggers, scenes (<kbd>Ctrl</kbd>+<kbd>F9</kbd>), shop tile data in `dev\`; `logq.py` searches it |
| `*_items.hpp`, `virtual_*.hpp`, `catalog_seed.hpp`, `alias_sites.hpp`, `npc_kit_models.hpp`, `npc_kit_categories.hpp`, `added_styles.hpp`, `hair_duplicates.hpp`, `identical_styles.hpp`, `tattoo_poses.hpp` | Generated tables (see `tools/`) |

</details>

### Notes for other modders

Everything we learned on the way, with the exact hashes and offsets, is in
[`docs/modding-notes.md`](modding-notes.md), including how we did the visible parts:

- [the logo on the item tiles and the message card](notes/shops.md#pictures-and-message-cards)
- [own tabs and the Remove Mod Styles tile](notes/shops.md#own-menu-entries-and-action-tiles)
- [item names, badges and texts](notes/shops.md#item-names-badges-and-texts)
- [loading NPC styles without NPCs](notes/dressing.md#loading-an-npcs-outfit-without-the-npc) and
  [the character kit files](notes/items-and-kits.md#character-kit-files)

**Mod API:** another mod (a look editor, for example) can ask a running ExtendedShops for the name and kind of
every NPC style and the styles a character bought, through a small C header: [Mod API](#mod-api).

**Style and item list:** [`docs/styles`](styles) has every style item of the game
([`shop_items.csv`](styles/shop_items.csv): 1,466 items with name, kind and which shops sell them) and
1,630 NPC styles ([`npc_styles.csv`](styles/npc_styles.csv): kind, shop and the NPC models that wear them; an older list, without
the styles and names added since), generated from
the game files by `tools/gen_style_list.py`, plus [`style_check.md`](styles/style_check.md) /
[`style_check.csv`](styles/style_check.csv) (every NPC style compared with the game's styles by model and textures,
`tools/gen_style_check.py`).

The short version:

- **Shop lists** come from `_ITEMDATABASE_GET_ITEM_SOURCE_LIST` (a span of 8-byte entries) and the menu tree from
  `_ITEMDATABASE_GET_ITEM_SET_ENTRIES` (24-byte entries, item key first). Handing back your own span works, as long as
  the memory stays alive: scripts keep the view for a while.
- **Tabs** come from `_ITEMDATABASE_GET_ITEM_SUBSETS`. A tab's title is the text whose label is the node key.
- **Kit hash == item key.** A shop previews an item by putting `0x44E21C90 << 32 | key` into an outfit collection.
- **The shop menu filters entries** whose item record does not belong to the list. A virtual item has to borrow the
  record of an item from the same list, not just of the same kind.
- **Purchases** are refused by a transaction unlock check (RVA `0x2EC3CA0`) with `B1362542` (item not unlocked) or
  `1AE73071` (required pack missing). Forcing `_INVENTORY_VALIDATE_ITEM_LIST` alone books nothing.
- **Item tables** are sorted arrays with a 16-bit count: object A (`0xABB9AA8`) +0x18 items, +0x30 item extras,
  object B (`0xABB75A0`) +0x58 item definitions. A new item needs entries in all three. Extend them once at start;
  inserting while the game runs froze it.
- **NPC-only kits** (face tattoos and more) are only in the kit store while an outfit that holds them is loaded.
  `REQUEST_MODEL` alone does not load character kits; requesting the model's first outfit does.
- **Own texts** for any number of items: answer unknown labels in the game's text lookup (RVA `0x37580D0`).
  `VISE::_SET_TEXT_LABEL` only overrides up to 64 existing labels.
- **Badges and edition lines** are labels shared by all items; to change them per item, swap the label in the menu's
  data binding step (RVA `0x100B0C0`), not in the text lookup.
- **Saved games keep NPC items** that are in the item tables, but the game only equips at load what it can dress right
  away.

### All styles at a glance

[`docs/styles`](styles) lists the styles the mod offers, generated from the game's files: the game's own style
items (with the shops that sell them and the shops the mod adds them to), the NPC styles (kind, shop and which NPC
models wear them), the [style check](styles/style_check.md) of 4,768 NPC styles (unique, variant or not comparable)
and the [hairstyle groups](styles/hair_duplicates.md) by 3D model and the [styles with identical kit data](styles/identical_styles.md). GitHub shows the CSV files as searchable
tables.

### Building

With MinGW-w64 (Linux, WSL or MSYS2):

```bash
sudo apt install g++-mingw-w64-x86-64-posix   # Debian/Ubuntu
./build.sh                                     # -> build/ExtendedShops.asi
```

The converter is a Rust program (`tools/esconvert`, `cargo build --release --target x86_64-pc-windows-gnu`), and
`tools/installer/build.sh` builds the setup program and the uninstaller.

GitHub Actions builds every push and pull request and uploads a ready-to-copy `bin` folder (with logo and symbol) as
an artifact.

The tables in `src/generated/` are generated by the Python scripts in `tools/` from game data and from data the mod writes
with `developer=1`. Neither is part of this repository; a normal build doesn't need them.

---

<a name="mod-api"></a>

## Mod API

Other mods can ask a running ExtendedShops about its styles. A look editor, a trainer or an outfit saver gets the
name and kind of every NPC style ExtendedShops puts into the shops, can tell whether a kit is one of them, and can see
which styles a character bought. It can then show and save "Wavy Lob" instead of an unknown kit, and leave a
bought style on instead of putting its own piece over it.

- **Reads.** The API calls nothing of the game and hooks nothing. The one thing it changes is a slot the player
  emptied or replaced in your mod's menu (`release_slot`). It costs nothing while no mod asks.
- **No hard dependency.** Without ExtendedShops (or with a version before 1.3.0) your mod simply gets no table and
  goes on as before.
- **Any language that can call C.** One header, no library to link, no export to look up.
- **Stable.** Version 1.0 keeps working in every later ExtendedShops; new functions and fields are only added at the
  end.

### What it answers

| Question | Function |
| --- | --- |
| Which version of ExtendedShops runs? | `mod_version` |
| Are the names there yet? | `is_ready` |
| How many styles are there, and which? | `style_count`, `style_at` |
| Is this kit one of ExtendedShops' styles, and what is its name? | `find_style` |
| Which styles did Jason (or Lucia, or another model) buy? | `bought_styles` |
| Is a style shop open right now? | `is_shop_open` |
| Which bought styles does ExtendedShops keep on in the save loaded now? | `active_styles` (1.1) |
| Is this style bought, kept on, or did another mod's look take its slot? | `style_state` (1.1) |
| Do two kits take the same place on the body? | `same_slot` (1.1) |
| Has any of that changed since I last asked? | `change_count` (1.1) |
| The player emptied or replaced a bought style's slot in my menu: give it to my mod | `release_slot` (1.1) |
| Which kit is this piece I read off the player really? | `original_kit` (1.2) |
| Which NPC clothing is there, and what is it called? | `garment_count`, `garment_at`, `find_garment` (1.3) |
| Which NPC clothing does Jason (or Lucia) own? | `bought_garments` (1.3) |
| Does the lead wear their own look, or does the Random Look or Play as run? | `look_state`, `played_character` (1.3) |

### Getting the files

| File | What it is |
| --- | --- |
| [`sdk/extendedshops_api.h`](../sdk/extendedshops_api.h) | The API: one C header, for C and C++ (C99 / C++11 or newer) |
| [`sdk/example/es_api_example.cpp`](../sdk/example/es_api_example.cpp) | Short examples: a name for a kit, is it ours, bought styles, every style |

These two files may be copied unchanged into another mod and shipped with it; their own notice at the top says so.
Everything else of ExtendedShops stays under its [licence](../LICENSE) ([terms of use](TERMS.md)).

### Quick start

```cpp
#include "extendedshops_api.h"

// A name for any kit: ExtendedShops' name when it is one of its styles, else your own fallback.
std::string name_of_kit(uint32_t kit, const std::string& fallback)
{
    const ES_Api* api = es_api_get();          // NULL: ExtendedShops is not there (yet)
    if (!api || !api->is_ready())
        return fallback;
    ES_StyleInfo info = {};
    info.size = sizeof info;                   // always set before a call that fills it
    return api->find_style(kit, &info) ? info.name : fallback;   // "Wavy Lob"
}
```

The rest of this chapter explains each part.

### How your mod finds ExtendedShops

When ExtendedShops loads, it writes the address of its function table into the process environment variable
`EXTENDEDSHOPS_API`, as a hex number. `es_api_get()` from the header reads the variable, checks the table's magic
number (`ES_API_MAGIC`), its major version and its size, and gives you the table or `NULL`.

- **`NULL`** means ExtendedShops is not installed, is older than 1.3.0, or has not loaded yet. Plugins load in no
  fixed order, so do not ask only once at your own start: ask when you need an answer (when your menu opens, at your
  first tick, when you save a look). Calling `es_api_get()` each time is cheap.
- **Keeping the pointer is fine.** The table stays valid until the game closes, also over a hot reload of
  ExtendedShops (below).
- **Without the header** (another language): read the variable, parse the hex number as a pointer, check the first
  four bytes against `0x49504553`, `version_major` against 1 and `size` against the size of version 1.0's table, then
  call through the function pointers. The table's layout is in the header; all functions use the platform's C
  calling convention (on Windows x64 the only one there is).

### Hot reload, threads, timing

- **Hot reload.** VISE can swap in a new ExtendedShops while the game runs. The old copy stays in memory (it pins
  itself) and from then on hands every call on to the new copy's table. A table pointer you kept therefore keeps
  answering with current data. While no copy is loaded (between the old one's shutdown and the new one's start, or
  after the last one shut down) every call answers "not ready": `is_ready` 0, counts 0, `find_style` 0.
- **Change count.** `change_count` starts at 0 again with every copy, so after a hot reload it can be smaller than
  before: compare it for "not equal", never for "greater".
- **Threads.** Every function may be called from any thread, also while the game's script thread runs. None of them
  waits for the game.
- **Cost.** `find_style` is a binary search over about 6,300 styles; `style_count` and `style_at` are a look into a
  list; `bought_styles` copies a short list under a lock. Asking every frame is fine; asking once per kit and keeping
  the answer is better.
- **When the names are there.** The names exist right after ExtendedShops loaded (before the first save is loaded).
  `is_ready` tells you; before it says 1, `style_count` is 0 and `find_style` finds nothing.

### Functions

All functions are members of the table (`api->find_style(...)`).

| Function | Answer |
| --- | --- |
| `uint32_t mod_version(char* text, uint32_t size)` | ExtendedShops' version (`1.3.0`, or `1.3.0-dev.1481` for a test build), cut to `size` bytes and always 0-terminated. Returns the full length, so a too small buffer can be told. |
| `int32_t is_ready(void)` | 1 once the names are there, 0 before and after ExtendedShops shut down. |
| `uint32_t style_count(void)` | How many styles there are. |
| `int32_t style_at(uint32_t index, ES_StyleInfo* out)` | The style at `index` (0 to count - 1, sorted by kit): 1 and `out` filled, 0 when there is none. |
| `int32_t find_style(uint32_t kit, ES_StyleInfo* out)` | 1 when `kit` is one of ExtendedShops' styles (and `out` filled, when it is not `NULL`), else 0. Pass `NULL` to only ask whether a kit is ours. |
| `uint32_t bought_styles(uint32_t model, uint32_t* kits, uint32_t capacity)` | The styles bought in the shops for a player model. Writes up to `capacity` kits into `kits` (may be `NULL`) and returns how many there are: call it once with `NULL, 0` for the count, then with a buffer that big. |
| `int32_t is_shop_open(void)` | 1 while a shop's menu is open (a barber, a tattoo studio, a nail salon, a clothing rack), from the first tile it shows. A look editor can wait until it is closed before it dresses the player. |
| `uint32_t active_styles(uint32_t model, uint32_t* kits, uint32_t capacity)` (1.1) | The bought styles ExtendedShops puts on this model in the save loaded now: `bought_styles` without the ones this save does not hold and without the ones whose slot another mod's look took. **These are the styles to leave alone.** Same arguments as `bought_styles`. |
| `uint32_t style_state(uint32_t model, uint32_t kit)` (1.1) | Flags: `ES_STATE_BOUGHT` (in `bought_styles`), `ES_STATE_ACTIVE` (in `active_styles`), `ES_STATE_OTHER_MODS_SLOT` (bought, but another mod's look filled its slot: the slot is that mod's). 0: ExtendedShops has nothing to do with this kit on this model. |
| `int32_t same_slot(uint32_t a, uint32_t b)` (1.1) | 1 when one kit replaces the other on the body: any two hairstyles, or two styles of the same kind and page (two beards, two lip make-ups). Works for the game's own kits too. Tattoos and piercings stack: always 0. |
| `uint32_t change_count(void)` (1.1) | Goes up whenever the three answers above may have changed: a purchase, a removal, a slot given to or taken back from another mod, a loaded save, a character switch. Read it at your own events and read the lists again only when it changed. |
| `uint32_t release_slot(uint32_t model, uint32_t kit)` (1.1) | **Only when the player, in your mod's menu, removed or replaced a bought style on purpose.** The bought styles of `model` in the slot of `kit` (the bought style itself, or any kit of that slot, also one of the game's) go to your mod: ExtendedShops takes them off at its next tick and leaves the slot to your mod, also after loading, until the player chooses a style for it in a shop again. They stay owned. Returns how many bought styles that are (0: none there). |
| `uint32_t original_kit(uint32_t kit)` (1.2) | A piece fitted to the lead's body is worn under a hash of ExtendedShops' own, which exists only while it runs. Gives the game's kit that hash stands for, and `kit` itself for every other kit. **Pass every kit you read off a ped or a look through it** before you call `find_style` or `same_slot`, compare it or save it. |
| `uint32_t garment_count(void)`, `int32_t garment_at(uint32_t index, ES_GarmentInfo* out)`, `int32_t find_garment(uint32_t kit, ES_GarmentInfo* out)` (1.3) | The NPC clothing, as `style_count`, `style_at` and `find_style` are for the styles. Clothing is in none of the style functions. They answer also while the player has NPC clothing switched off, because a bought piece stays an item. |
| `uint32_t bought_garments(uint32_t model, uint32_t* kits, uint32_t capacity)` (1.3) | The NPC clothing the lead owns in the save loaded now, worn or not. Arguments as for `bought_styles`. `ES_NOT_KNOWN` until it is read: the first call asks for that and it takes some seconds of play; ask again when `change_count` changed. It is read again after a load and after a shop closed. |
| `uint32_t look_state(uint32_t model)` (1.3) | `ES_LOOK_RANDOM`: the Random Look runs, so what the lead wears is not theirs; do not save it. `ES_LOOK_PLAY_AS`: the lead plays as another character. 0: their own look. |
| `uint64_t played_character(uint32_t model, char* name, uint32_t size)` (1.3) | Who the lead plays as: the character's 64-bit model hash, 0 for themselves; the name goes into `name` (may be `NULL`). |

The 1.1 functions are there only when `api->size >= ES_API_SIZE_1_1`, `original_kit` only when
`api->size >= ES_API_SIZE_1_2`, those of 1.3 only when `api->size >= ES_API_SIZE_1_3`; check that before calling them.

`style_at` and `find_style` only write into an `ES_StyleInfo` whose `size` is at least the size they know; set
`info.size = sizeof info` before each call.

`model` is the model hash as `ENTITY::GET_ENTITY_MODEL` gives it: Jason `0x1545B75D`, Lucia `0x3F959856`. A mod that
puts another model on a lead (for example "Body: theirs" in a character editor) gets that model's own list, which is
empty until something was bought with that model. With ExtendedShops' own [Play as](#play-as) a lead keeps their model
and their list; `played_character` (1.3) tells who they play as.

### A style (`ES_StyleInfo`)

| Field | Meaning |
| --- | --- |
| `size` | Set by you: `sizeof(ES_StyleInfo)`. |
| `kit` | The kit hash. The game's kit and inventory natives take it, and it is the style's item key in the shops and in the save. |
| `kind` | One of the kinds below. |
| `page` | The style page within the kind, below. |
| `flags` | What else is true of the style, below. |
| `same_as` | Another kit, see the flags; 0 = none. |
| `name` | The name the shops show, UTF-8, at most 95 bytes: `Wavy Lob`, `Curly Goatee 3`, `White Panels`, `ExtendedShops Logo`. |
| `kind_name` | The kind as a word, UTF-8: `NPC Hairstyle`, `NPC Hair Color`, `NPC Beard`, `NPC Moustache`, `NPC Beard Color`, `NPC Brows`, `NPC Lashes`, `NPC Makeup`, `NPC Nails`, `NPC Face Tattoo`, `NPC Tattoo`, `NPC Grillz`, `NPC Piercing`. |

**Kinds** (`enum ES_Kind`):

| Value | Name | What |
| --- | --- | --- |
| 0 | `ES_KIND_HAIR` | Hairstyles (page 0) and hair colours (page 1) |
| 1 | `ES_KIND_FACIAL_HAIR` | Beards, moustaches and their colours |
| 2 | `ES_KIND_BROWS` | Brows, brow colours, lashes |
| 3 | `ES_KIND_MAKEUP` | Make-up layers |
| 4 | `ES_KIND_NAILS` | Fingernails and toenails |
| 5 | `ES_KIND_TATTOO` | Tattoos, face and body |
| 6 | `ES_KIND_GRILLZ` | Grillz |
| 7 | `ES_KIND_PIERCING` | Piercings |

**Pages**: 0 hairstyles, 1 hair colours, 3 beards, 4 beard colours, 5 moustaches, 6 moustache colours, 7 brows,
8 brow colours, 9 lashes, 10 brow extras, 11-17 make-up layers (11 face, 12 eyes, 13 lips, 14 cheeks, 15 brows, 16 lashes,
17 other), 18 nails, 19 nail extras, 20 face tattoos, 21-23 head tattoos by part, 24 tattoos below the head, 45 grillz;
piercings are page 0.

**Flags**:

| Flag | Meaning |
| --- | --- |
| `ES_STYLE_IN_SHOPS` | The shops list it. |
| `ES_STYLE_COPY` | It looks the same as `same_as`, which the shops list instead. A copy a player bought or kept counts as that style. |
| `ES_STYLE_VARIANT` | A hairstyle with variants on one shop tile; `same_as` is the tile's kit (for a copy, `same_as` stays the original). |
| `ES_STYLE_MOD_MADE` | A kit ExtendedShops makes itself (the grill colours). It exists only while ExtendedShops runs: a mod that saves it should save it by kit and expect it to be missing without ExtendedShops. |

**Names** say what a style is and often who wears it; styles with the same name get a number. Hairstyles of one 3D model
share a name; a variant adds `· Variant N`. Names are English in every language of the menu (only the word "Variant"
follows the player's language and the ini) and can change with a new version: save the kit, never the name.

### A piece of NPC clothing (`ES_GarmentInfo`, 1.3)

| Field | Meaning |
| --- | --- |
| `size` | Set by you: `sizeof(ES_GarmentInfo)`. |
| `kit` | The kit hash, also the item key in the shops and in the save. |
| `body` | The lead whose body it is made for: `ES_BODY_FEMALE` (Lucia) or `ES_BODY_MALE` (Jason). |
| `flags` | `ES_GARMENT_IN_SHOPS`: a clothing rack can list it. Without it another piece shows its look, or the game cannot draw it. |
| `game_item` | The game's own garment it is sold and filed like (a shirt for a shirt). |
| `name` | The name the shops show, UTF-8: `Office Loafers`. |

### Examples

**Every style into a file**, for a lookup table of your own:

```cpp
const ES_Api* api = es_api_get();
if (api && api->is_ready()) {
    for (uint32_t i = 0, n = api->style_count(); i < n; ++i) {
        ES_StyleInfo info = {};
        info.size = sizeof info;
        if (api->style_at(i, &info))
            fprintf(out, "%08X\t%s\t%s\n", info.kit, info.kind_name, info.name);
    }
}
```

**The styles Jason bought:**

```cpp
std::vector<uint32_t> kits(api->bought_styles(0x1545B75Du, nullptr, 0));
kits.resize(api->bought_styles(0x1545B75Du, kits.data(), (uint32_t)kits.size()));
```

**Leave the bought styles on** when your mod applies a look (API 1.1):

```cpp
static uint32_t seen = ~0u;
static std::vector<uint32_t> active;
if (api->change_count() != seen) {   // read the list again only when it changed
    seen = api->change_count();
    active.resize(api->active_styles(model, nullptr, 0));
    active.resize(api->active_styles(model, active.data(), (uint32_t)active.size()));
}
for (uint32_t kit : pieces_of_my_look) {
    bool taken = false;
    for (uint32_t bought : active)
        taken = taken || api->same_slot(kit, bought);
    if (taken && !player_chose_this_slot_in_my_menu(kit))
        continue; // the player bought a style for this slot in ExtendedShops: keep it
    apply(kit);
}
// and never take a kit of `active` out of your look
```

**A version you need** (a function that came after 1.0): compare `api->version_minor` and check that `api->size`
reaches past that function before you call it.

### Working together with ExtendedShops

How ExtendedShops treats styles, and what a mod that dresses the player (a look editor, a character swap, an outfit
saver) should do so that both mods work side by side.

**How ExtendedShops treats its styles**

- A style belongs to the player only when it was **bought in a shop**. ExtendedShops books it into the character's
  inventory the way the game books its own items, so the save keeps it, and remembers it per player model.
- ExtendedShops puts the bought styles on only at its own events: a loaded save, a character switch, a purchase, its
  own dressing and one check a moment after it. Nothing checks on a timer whether they are still on.
- When another mod's look drops a bought style and leaves its slot **empty**, ExtendedShops puts the style back
  (into that look before the game applies it, or right after).
- When another mod's look puts **its own piece into the slot** of a bought style, that slot is the other mod's from
  then on, also after loads and restarts. The style stays owned, `style_state` says `ES_STATE_OTHER_MODS_SLOT` and
  it leaves `active_styles`. The slot comes back to ExtendedShops when the player buys or puts on a style for it in a
  shop.
- A kit of ExtendedShops that **another mod puts on by itself** (not bought) is not the player's to ExtendedShops: it
  is never in `bought_styles` and ExtendedShops does not put it on again after a load. ExtendedShops does not take it
  off either, but NPC kits load late after a game start and the game does not put NPC tattoos back after a load, so
  such a piece usually only comes back when your mod applies its look again. NPC make-up and nails that sit in the
  inventory without being worn and were not bought are used up once after the game start.

**What your mod should do**

1. Ask `es_api_get()` when you need it. If it returns `NULL`, ExtendedShops is not loaded and your mod works without
   it.
2. Before **every** look you apply, know the bought styles: `active_styles(model)`. Read it again when
   `change_count()` changed; no polling needed.
3. **Never take a kit of `active_styles` off**, and never leave it out of a look you build.
4. **Never put a piece of your own into a slot that holds one of them** (`same_slot(your_piece, bought) == 1`).
   Leave the bought style there.
5. **Only when the player picks something for that very slot in your mod's menu** may your piece replace the bought
   style, and only then may the slot be emptied. Call `release_slot(model, kit)` right then, for a replacement and
   for a removal: ExtendedShops takes the bought style off and leaves the slot to your mod (without the call it would
   see a replacement only when your look is applied, and an emptied slot not at all: it puts the style back). A piece
   your mod only remembered, rolled or carried over from another character is not such a pick.
6. Save the game's kit, never the hash you read off the player: pass it through `original_kit` first (1.2).
   Leave styles that were not bought out of the looks your mod saves, or save them by kit and expect them to be
   missing when ExtendedShops is not there (`ES_STYLE_MOD_MADE`).
7. Do not book ExtendedShops' kits into the inventory yourself. Buying is the shops' job.
8. Wait with your own dressing while `is_shop_open()` says 1: the shop shows its previews on the player.
9. Do not save the player's look while `look_state` says `ES_LOOK_RANDOM` (1.3): it goes when the Random Look ends.
10. Treat a piece of NPC clothing (`find_garment`) like a garment of the game: leave it on unless the player picks
    something else.

### Versions of the API

- The table starts with `magic`, `version_major`, `version_minor` and `size`. A new function or field only ever comes
  at the end, with a higher minor version. Nothing of 1.0 is ever changed or removed.
- Another major version would be another table; `es_api_get()` gives `NULL` for a major it does not know, so an old
  mod never calls into a layout it was not built for.

| API | ExtendedShops | What came |
| --- | --- | --- |
| 1.0 | 1.3.0 | `mod_version`, `is_ready`, `style_count`, `style_at`, `find_style`, `bought_styles`, `is_shop_open` |
| 1.1 | 1.3.0 | `active_styles`, `style_state`, `same_slot`, `change_count`, `release_slot` |
| 1.2 | 1.3.0 | `original_kit` |
| 1.3 | 1.3.0 | `garment_count`, `garment_at`, `find_garment`, `bought_garments`, `look_state`, `played_character` |

### Questions

- **My mod loads before ExtendedShops; the table is `NULL`.** Ask again later; see "How your mod finds ExtendedShops".
- **`find_style` says 0 for a kit an NPC wears.** Then the game sells it in a shop of its own (a game item, not an NPC
  style), or it is clothing: ask `find_garment` (1.3). Or the kit is one ExtendedShops fitted to the body: ask `original_kit` first.
- **Can my mod buy or put on styles through the API?** No. It can only give a bought style's slot to your mod
  (`release_slot`). To dress the player use the game's
  own natives with the kit; ExtendedShops sees it like any other look change.
- **Can a Luau script of VISE use it?** Not directly: it needs a native plugin that reads the table.
- **Can I see the shops' pictures of a style?** Not through the API; the shops draw them from the game at runtime.
- **Something is missing.** Open an issue on GitHub with what your mod needs; new functions come at the end of the
  table without breaking anything.

---


<a name="credits-and-license"></a>

<img src="images/readme/section-credits.jpg?v=5" alt="Credits and license" width="100%">

Made by iMex6K, built with the help of Claude. Thanks to the authors of VISE, MinHook and gta6-runtime-hashes. See [`THIRD_PARTY_NOTICES.md`](THIRD_PARTY_NOTICES.md).

Source available, not open source. Licensed under the [PolyForm Strict License 1.0.0](../LICENSE): free to use, the
source is there to read, but it may not be changed, reused or uploaded elsewhere without the author's written
permission. For details, see the [Terms of use](TERMS.md). Versions up to and including 1.1.2 were published under the
GNU General Public License v3.0, which still applies to those copies.

<a name="copyright-and-notes"></a>

- **No game files included.** The download contains no models, textures or other files from GTA VI. Every style,
  name and picture you see in the shops comes from your own copy of the game at runtime.
- The screenshots show content of GTA VI, © Rockstar Games / Take-Two Interactive. GTA and Grand Theft Auto are
  trademarks of Take-Two Interactive. This project is not affiliated with or endorsed by them.
- Made for single player.
- The logo is the project's own artwork, drawn with the Anton font (SIL Open Font License).

<p align="right"><a href="#top">Back to top ↑</a></p>
