<a name="top"></a>
# ExtendedShops: the full guide

<p><a href="../README.md">← Back to the short README</a> · <b>English</b> · <a href="guide.de.md">Deutsch</a></p>

ExtendedShops puts the styles and clothes of GTA VI's NPCs into the game's own shops and lets you
[play as](#play-as) more than 100 story characters. Here is everything about it in one place: installing, features, settings, other mods, help with problems and how it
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
- [Protagonist Swap](#protagonist-swap): [Set it up](#set-it-up) · [Limits](#limits)
- [Modmee](#modmee)
- [Other mods](#other-mods)
- [Troubleshooting](#troubleshooting): [The mod doesn't start](#the-mod-doesnt-start) · [Shops and styles](#shops-and-styles) · [Your character](#your-character) · [Get a save back](#get-a-save-back)
- [Known issues](#known-issues)
- [Found a bug?](#found-a-bug)
- [For modders](#for-modders): [How it works](#how-it-works) · [Notes for other modders](#notes-for-other-modders) · [All styles at a glance](#all-styles-at-a-glance) · [Building](#building)
- [Mod API](#mod-api)
- [Credits, license and copyright](#credits-and-license)

</details>

<a name="installation"></a>

<img src="images/readme/section-installation.jpg" alt="Installation" width="100%">

<p align="center">
  <a href="https://github.com/iMex6K/ExtendedShops/releases/latest"><img src="images/readme/download.png" alt="Download" width="310"></a>
</p>

> [!IMPORTANT]
> **Download:** [**latest release**](https://github.com/iMex6K/ExtendedShops/releases/latest). Take `ExtendedShops-Setup-<version>.exe` (recommended, installs
> everything for you). The `ExtendedShops-<version>.zip` is for installing by hand; the
> setup is in it as well.

> [!WARNING]
> **Back up your saves first.** The mod should not harm them, but you never know. The setup does it for you before
> it installs, see [Install](#install). With the zip, copy your save games somewhere safe yourself.

### Requirements

| | |
|---|---|
| **Game** | GTA VI, Xbox Series build **1.0.2.1**. The mod checks the game's code before it touches it and stays off where it doesn't match, so on other builds it does nothing useful. Single player only |
| **Runner** | A larp-based runner: LarpCity (tested with CNF / LarpCity v1.2.6) or [Vodka](https://github.com/Viztay/vodka-Copia) (tested with 0.4.14). The setup also finds other larp forks and marks them as untested |
| **[VISE](https://github.com/letilav0/VISE)** | **0.7.1** or newer. An older VISE still loads the mod, but its install check asks you at every start to update. The setup program installs or updates VISE for you |
| **Optional** | `vise-menu.asi` (comes with VISE): its <kbd>F4</kbd> menu has an entry that opens the mod's menu too |
| **Disk space** | Some room for the fitted copies of NPC styles. On demand (the default) that is only the styles you wear or look at; **All in advance** needs much more |

### Install

1. Download `ExtendedShops-Setup-<version>.exe` from the [latest release](https://github.com/iMex6K/ExtendedShops/releases/latest) and start it.
2. Pick your runner. The setup finds the usual folders by itself; for any other, use **Add folder**. On Vodka that is the
   folder with `vodka.exe`.
3. Look at the overview: other mods in the folder and whether they work with ExtendedShops, and anything in the way (the
   game still running, missing rights, too little space, an old VISE).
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
> The mod doesn't show up in the game? See [Troubleshooting](#troubleshooting).

> [!NOTE]
> **Virus scanner warnings.** A few scanners flag `ExtendedShops-Setup-<version>.exe` and the uninstaller. At our last
> check these were Microsoft Defender (a machine-learning hit, the name ends in `!ml`), SecureAge and Skyhigh. All of them
> were heuristic: the scanner judges how a program behaves, it hasn't recognised known malware. The setup carries other
> programs inside it, writes them into your runner folder and can download VISE from GitHub, and the uninstaller deletes
> itself at the end. It also isn't code-signed, so Windows SmartScreen may ask before it starts.
>
> You can check it yourself: the [source](../tools/installer) is here, [GitHub Actions](../.github/workflows/release.yml)
> builds the release files from it, the release page shows each file's SHA-256, and the release notes link the VirusTotal
> results. If you'd rather not run the setup, install the mod by hand from the zip: it has the same files, and
> you can leave the setup in it alone.

### Updating

<p align="center">
  <img src="screenshots/update-popup.jpg" alt="The mod's update window at game start" width="100%"><br>
  <sub>The mod's update window at game start</sub>
</p>

**In the game:** when a newer release is out, the mod asks at game start.

| Button | What it does |
|---|---|
| **Start update** | Downloads the setup from GitHub, checks its SHA-256, backs up your files to `plugins\ExtendedShops\update\backup-<version>\` and installs |
| **Later** | Asks again at the next start |
| **Open changelog** | Shows what's new, full screen. <kbd>X</kbd> / <kbd>□</kbd> or <kbd>Tab</kbd> opens the release page |

- Some updates go in right away. If the release needs a restart, or VISE's plugin watch is off, it is installed when you
  close the game. A small sign at the top of the screen shows while that runs. Start the game again when the sign is
  gone; if you start it earlier, the update waits until the game closes again.
- If the install fails, your old files are put back.
- The same buttons are on the menu page **Settings** under Updates. The [switches](#switches) are `check_updates`,
  `update_check_minutes` and `auto_update`. Nothing is installed unless you pick it.

**With the setup:** run it again. It keeps your settings, offers to update itself first and asks before it puts an older
version over a newer one.

**By hand:** close the game and copy the release's `bin` folder over the old files.

> [!IMPORTANT]
> New styles and new menu entries always need a game restart, because the game's item tables can only be extended once per
> session.

<details>
<summary><b>Swapping the mod while the game runs, and version numbers</b></summary>

With `enable_plugin_watch = true` in `vise.ini` you can replace `ExtendedShops.asi` while the game runs, and VISE loads
the new version. It takes over your shop visit: make-up you just bought keeps its tick and **Remove Makeup**, previews you
didn't buy still come off, and the other character's styles keep their names and badges. An open shop menu doesn't redraw
by itself, so leave the shop and enter it again.

Version numbers follow [Semantic Versioning](https://semver.org), `MAJOR.MINOR.PATCH`: the last number goes up for fixes,
the middle one for new features, the first one when something old stops working. A test build carries the number of the
coming release and a build number, such as `1.1.0-dev.51`, and counts as older than that release. The update check and the
setup only offer releases, never test builds.

</details>

### Uninstalling

1. **Recommended first:** in game, open the mod's menu, go to **Styles** and use **Remove all styles of the mod** for Jason and
   for Lucia. It takes NPC clothing off too and puts on clothes of the game you own; it tells you when a piece had to
   stay on. Then save, so your saves don't keep NPC styles and clothes that the game can't show without the mod.
2. Close the game and run **Uninstall ExtendedShops** (in Windows under *Installed apps*, or
   `bin\plugins\ExtendedShops\Uninstall ExtendedShops.exe`). It backs up your saves first and keeps your settings and
   fitted styles unless you tell it otherwise.
   Installed by hand: delete `bin\plugins\ExtendedShops.asi`, the folder `bin\plugins\ExtendedShops\`,
   `bin\scripts\ExtendedShops_pause_icon.luau` and the folder `bin\scripts\ExtendedShops\`.

<a name="your-choice"></a>

<img src="images/readme/section-choice.jpg" alt="Your choice" width="100%">

On the first start the mod asks how you want to play and offers four presets. **Complete** is preselected on a new
install:

| | Immersive | Complete (recommended) | Lite |
|---|---|---|---|
| **Locked styles** (magazines, chapters, editions, packs) | unlocked | unlocked | unlocked |
| **NPC styles** | in the shops | in the shops | in the shops |
| **The other character's styles** | not in your shops | in your shops, in a tab of their own | in your shops, in a tab of their own |
| **NPC hairstyles** | only those made for the body you play | for both bodies | for both bodies |
| **Prices** | an NPC style costs what the game's own style it is based on costs, NPC clothing what the stores' own pieces of its kind cost | like Immersive | NPC styles and NPC clothing are free |
| **Shop spread** | like in the original game, each shop sells its own fixed part, so it pays to visit other shops | every shop sells everything | every shop sells everything |
| **Fitted to your body** | yes, from your game files, when you wear or look at a style | like Immersive | not fitted: no extra disk space, but more hairstyles, piercings and grillz float or sit in the wrong place |
| **Play as** | only characters you have met | every character | every character |

**Custom** walks you through every setting instead. Nothing is final: switch presets or single settings any time in
the mod's menu (pause menu → **ExtendedShops**) or in `ExtendedShops.ini`. Every switch is listed under
[Settings](#settings).

<p align="center">
  <img src="screenshots/menu.jpg?v=4" alt="The mod's menu, opened from the game's pause menu" width="100%"><br>
  <sub>The mod's menu, opened from the game's pause menu: four presets and a page for every setting</sub>
</p>

<a name="features"></a>

<img src="images/readme/section-features.jpg" alt="Features" width="100%">

### In the shops

Walk into a shop, sit down and browse. Everything you buy is inside the normal shop menus, and new tabs and tiles look
like the game's own.

| Shop | What's new |
|---|---|
| **Barber / hair salon** | Every hairstyle, beard, colour and make-up of the game, the NPC hairstyles by length and style (Short ... Mohawk) and a **Variants** tab, NPC hair colours by colour family, NPC make-up, NPC beards and moustaches and their colours, a **Jason** or **Lucia** tab for the other character's styles, **Remove Mod Styles** in the main list |
| **Tattoo studio** | Every tattoo, piercing and grillz, an NPC tab for every tattoo zone and for piercings, the gang face tattoos under Head & Neck, NPC grillz, the other character's tattoos, **Remove Mod Tattoos / Piercings / Grillz** beside Grillz |
| **Nail salon** | Every nail style, plus **Fingernails** and **Toenails** tabs with the NPC nails |
| **Clothing stores** | The clothes only NPCs wear, on the racks of their kind, in all their colours (see [NPC clothing](#npc-clothing)) |

- **Whole shop lists:** every branch offers everything any shop of its kind sells. Or, if you prefer, shops with their
  own range like in the original game (`all_styles_everywhere=0`): each sells its own fixed part of the new styles, and
  another branch of the same shop has others. The menu page **Shops** sets this for all shops, for one kind of shop,
  for a category or for a single tab
- **Locked styles open:** styles that need a magazine, a story chapter, an edition or a pack can be bought right away
- **Both characters' styles:** Jason's styles in Lucia's shops and the other way round, with the menu tabs only the
  other character's shop has (Lucia gets Facial Hair and Shaves, Jason gets Makeup) and an extra **Jason** / **Lucia**
  tab per row, so the other character's styles don't get mixed into your own lists
- **Bought like the game's own:** a purchase needs your confirm press, the tile gets the game's own tick, and the style
  is booked into the inventory and the save. NPC styles cost what the game's own style they are based on costs (or
  nothing, if you prefer)
- **Your look stays:** bought styles are kept in the save like the game's own items, and the mod puts them back on after a
  save is loaded and after a character switch
- **The right camera and look:** NPC styles get the camera and pose of the game's styles of their kind. For an NPC
  tattoo you can pick another camera with <kbd>Page Up</kbd> / <kbd>Page Down</kbd> (D-pad up / down on a controller),
  and the mod remembers your choice. In the Head & Neck previews <kbd>T</kbd> (<kbd>L3</kbd>) ties the hair back so
  face, neck and ears can be seen
- **Hairstyle variants on one tile:** hairstyles that share a 3D model sit on one tile; V (controller: View) switches
  between the variants (with Shop tiles: One row, D-pad up / down)

### NPC styles

- **5,171 NPC styles as shop items:** hairstyles, beards and moustaches, hair and beard colours, make-up, tattoos,
  piercings, nails and grillz that the game only puts on NPCs, each next to the shop items of the same kind
- **Tabs for each kind,** so you don't have to scroll through everything:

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
- **Variants tab:** NPC hairstyles that use the 3D model of a hairstyle the game sells are in a **Variants** tab
  behind the hair kind tabs, so those show the hairstyles only the mod brings
- **Gang face tattoos:** the NPC face tattoos in the tattoo studio under Head & Neck
- **Names, logo and badge:** NPC styles get readable names ("Wavy Lob", "Tourist Lipstick"), the ExtendedShops logo on their tile
  instead of an empty picture, and the mod's name where the game shows a pack name, so you can always tell them from
  the game's own. NPC piercings, which the game leaves without a metal (the studio shows them black), are silver like
  most piercings the studios sell
- **Loaded when needed:** the game only has an NPC style while an NPC outfit with it is loaded. As soon as a style is
  shown in a shop or worn, the mod loads one outfit of an NPC model that brings it (no NPC is spawned)

<details>
<summary><b>In numbers</b></summary>

| | |
|---|---:|
| **NPC styles as new shop items** | **5,171** |
| &nbsp;&nbsp;Tattoos (the gang face tattoos included) | 1,759 |
| &nbsp;&nbsp;Hairstyles | 1,290 |
| &nbsp;&nbsp;Beard colours | 907 |
| &nbsp;&nbsp;Hair colours | 376 |
| &nbsp;&nbsp;Piercings | 301 |
| &nbsp;&nbsp;Make-up | 219 |
| &nbsp;&nbsp;Nails | 201 |
| &nbsp;&nbsp;Beards and moustaches | 100 |
| &nbsp;&nbsp;Grillz | 18 |
| **Game styles added to shops that did not sell them** (other character's styles, styles no shop sells) | **1,337** |
| **New in the shops, in all** | **about 6,500** |

Plus every magazine, chapter, edition and pack style unlocked, and the brows and lashes of all NPCs (371 brows, 37 lashes;
`npc_brows=0` leaves them out).
Hairstyles that share a 3D model sit on one tile in the shop, so the hairstyle tabs show fewer tiles than styles.

**How new are the NPC styles?** We compared 4,768 of them with the game's own styles
([style check](styles/style_check.md); the hairstyles added since are not in it yet): **849 are unique**, with a
3D model or textures no style of the game has, and **383 are variants** that use the model of a style the game sells
in another colour, pattern or material. For the other 3,536, mostly tattoos, make-up and colours, the game files
can't tell, because their look goes by the kit's name. The full lists are in [`docs/styles`](styles).

</details>

### Fitted to your body

<p align="center">
  <img src="images/shots/feat-same-hair.jpg" alt="Jason and Lucia in the same NPC hairstyle" width="100%"><br>
  <sub>Jason and Lucia in the same NPC hairstyle, each fitted to their own body</sub>
</p>

Many NPC hairstyles, beards, piercings and grillz are made for one head only. On someone else they would float or sit in the
wrong place. The mod reshapes them to Jason's and Lucia's heads, using your own game files. Jason, Lucia and NPCs can wear
the same style at the same time, each in the version for their body.

The menu page **Fit NPC styles** has one switch, **Fit NPC styles**, and one choice, **When to fit**:

| When to fit | What happens |
|---|---|
| **On demand** (default, recommended) | A style is fitted when you wear it or look at it in a shop. That takes a few seconds; the tile says "Being fitted to Jason" (or Lucia) and then shows the fitted style by itself |
| **All in advance** | Every style is fitted once in the background. It pauses while you are in a shop, goes on after a restart where it stopped, and runs again after an update that improves the fitting |

- **Faces from other mods:** if another mod gives Jason or Lucia a new face, the styles are fitted to that face too
- **Clothes** aren't part of this. When you [play as](#play-as) someone else, your clothes are fitted to that body by
  themselves
- **Fit all again** (with All in advance) starts over. **Delete fitted files** removes everything fitted, also for other
  faces and bodies; the files go at the next game start
- **A style still sits wrong?** Report it in the shop with <kbd>R3</kbd> + D-pad down or <kbd>Ctrl</kbd> +
  <kbd>Shift</kbd> + <kbd>C</kbd>, and it is fitted again with more care

<details>
<summary><b>Fitting every style before you play</b></summary>

On a slower PC, fitting everything takes a long while and costs frames in the game. You can do it without the game: the
setup's last page has **Fit NPC styles** with the same two settings. Later, `ExtendedShops Converter.exe` in
`plugins\ExtendedShops\converter\` opens the same page (so does a double click on `esconvert.exe` there).

- It shows the progress and the time left, and you can close it at any time. If you start the game meanwhile, the game
  goes on where it stopped.
- It gets the game folder from the mod (`game_folder.txt`, written while the game runs), from `[Convert] game_folder=` or
  from the usual install places. **Game folder** on the page picks it by hand.
- Faces from other mods are listed below the runner once the game has seen them, and are fitted too.

</details>

<details>
<summary><b>Fitted styles are off after a crash</b></summary>

If the game crashes while it loads a fitted style, the next start switches fitted styles off for this version of the mod
and tells you. The same happens after two sessions in a row that ended without the mod seeing why. To switch them on
again, use **Use fitted styles again** on the page **Fit NPC styles** (it shows only then). The next version of the mod
switches them on as well. Any other crash leaves them on, and the message says where it happened.

</details>

### NPC clothing

<table>
  <tr>
    <td width="50%"><img src="screenshots/npc-clothing.jpg" alt="NPC clothing on a T-shirt rack, here with Jason playing as Karim"><br><sub>NPC clothing on a T-shirt rack, here with Jason playing as Karim</sub></td>
    <td width="50%"><img src="screenshots/npc-clothing-lucia.jpg" alt="NPC clothing on one of Lucia's racks"><br><sub>NPC clothing on one of Lucia's racks</sub></td>
  </tr>
</table>

- **The clothes only NPCs wear, for sale:** over 27,800 different pieces, 14,005 for Jason and 13,859 for Lucia, all
  colours and prints counted, exact copies left out. They hang among the store's own pieces on the rack of their kind;
  [Where to find NPC clothing](#npc-clothing-racks) lists every rack and its stores
- **One tile per cut:** a color wheel in the tile's corner says that it comes in more colours, <kbd>V</kbd> (controller:
  View) steps through them, and the line under the name shows the colour
- **Real clothes:** they are in your wardrobe, your save and the changing room like the game's own. The
  wardrobe has a shelf "ExtendedShops" for them in each group, such as Tops > Shirts > ExtendedShops
- **What a store sells** fits its style (uniforms and work clothes at the thrift stores); the menu page **Shops** can put
  every piece in every store. The switch NPC clothing takes them out of the stores
- **Prices** run from the cheapest to the dearest piece the stores sell of the same kind, after the NPCs
  that wear them: what well-off NPCs wear costs close to the dearest piece, work clothes and what poor NPCs wear
  is cheap. Colours of one cut can cost different prices when different NPCs wear them. With prices off (preset Lite) they are free
- **Taking them off:** put on something else. The menu's "Remove all styles of the mod" takes all of them off and
  puts on clothes of the game you own; the NPC pieces stay yours
- While Wardrobe Studio is loaded, NPC clothing is off by itself, and pieces you already bought
  [can disappear from your save](#other-mods)
- **Something looks wrong?** With this many pieces we couldn't look at every one. [Report](#found-a-bug) what you find,
  best as a list: several pieces with their names in one report

### Play as

<p align="center">
  <img src="screenshots/play-as.jpg" alt="The page Play as in the mod's menu: Jason plays as Karim" width="100%"><br>
  <sub>The page Play as in the mod's menu: Jason plays as Karim</sub>
</p>

Play as one of more than 100 characters of the story: the men for Jason, the women for Lucia.

- **Pick someone** on the menu page **Play as**. The look changes right there in a moment. Your own name at the top of the
  list brings you back. **Search** filters the list: type a name, or pick a first letter with left / right on the controller
- **What changes:** face, skin, brows and lashes. With **Body shape and height** (on by default) the body too, and your
  clothes are fitted to it
- **What stays yours:** clothes, hair, every bought style, weapons, money, save and voice. Styles are fitted to the new
  face by themselves
- **Only characters you have met:** on in the preset Immersive, off in the others. The list then grows with the story,
  and a message names each new character
- The pick is kept per save, for Jason and Lucia each
- **Beside other mods:** Play as rests while Protagonist Swap or Modmee is loaded; the page then names the mod

### Random look

<img src="screenshots/random-panel.jpg" alt="The random look panel" width="100%">

- **A new look at the press of a button,** from every style in the game, free. Your own look is saved first and comes
  back when you leave the mode
- **Open it** with <kbd>R3</kbd> + D-pad up, <kbd>Ctrl</kbd> + <kbd>R</kbd> or from the mod's
  menu. <kbd>B</kbd> / <kbd>Esc</kbd> ends it
- **Move** with the D-pad or the arrow keys, change a value with left / right, confirm with <kbd>A</kbd> /
  <kbd>Enter</kbd>. <kbd>R3</kbd> + D-pad down or <kbd>H</kbd> hides the panel for screenshots
- **The hold button stays the game's:** <kbd>R3</kbd> (or whichever hold button you set) only belongs to the mod
  together with a D-pad button of a combo, so Focus mode (<kbd>L3</kbd> + <kbd>R3</kbd>) works as usual

<details>
<summary><b>Every row of the panel</b></summary>

| Row | What it does |
|---|---|
| **Randomize** | A new look. With **Loop** set (every 3 to 30 seconds) it starts and stops the loop instead |
| **Previous look**, **Save this look** | Go one look back, or keep the look you like |
| **Randomizes** | What a new look changes: Everything, Hair, Hair color, Beard, Beard color, Makeup, Tattoos, Piercings, Grillz or Brows |
| **Underwear** | Shows the look in underwear: a studio set or a set of your own |
| **Camera** | Free (the game's camera) or a fixed view for screenshots: Auto, Face, Upper body, Full body, Back, Left side, Right side |
| **Only ES styles** | Only the styles ExtendedShops brings, none of the game's own |
| **Style** | **Random** (the default: every new look takes another preset) or one of 15 style presets: Clean, Natural, Balanced, Glam, Bold, Inked, Punk, Wild, Gang, 80s, Hip-hop, Rockabilly, Raver, Biker, Max ink. Opened, it shows what the preset sets, and you can change each: Tattoos, Face tattoos, Piercings, Brows (how often a look gets other brows instead of the character's own), Makeup (how often a look gets make-up) with a chance for each make-up kind of the barber (Lipstick, Eyeshadow, Eyeliner, Blush, Brow makeup, Lashes, Other makeup; one of each at most, so they combine), Grillz, Hair length (Any, Short, Medium, Long; with Any, Jason mostly gets short or medium hair and seldom long) and Dreads (Allowed, None, Only dreads) |
| **Categories** | Which kinds "Everything" changes: hair, beard, make-up, every tattoo zone, piercings, grillz. <kbd>X</kbd> / <kbd>Delete</kbd> on a category takes it off right now |
| **More** | Better randomness (a style just worn sits out the next 10 to 20 looks) and saving the bikini you wear as a set |

</details>

### Removing the mod's styles again

<p align="center">
  <img src="screenshots/menu-styles.jpg" alt="The page Styles of the mod's menu: take the mod's styles off, sort them, start the random look" width="100%"><br>
  <sub>The page Styles of the mod's menu: take the mod's styles off, sort them, start the random look</sub>
</p>

The quickest way is the mod's menu: the page **Styles** takes off all styles of the mod, or one kind, right away and without a
shop. The shops also get entries of the mod's own with tiles that take styles off (`remove_entry=0` switches them off from
the next game start):

| Shop | Entry | Takes off |
|---|---|---|
| Barber / hair salon | **Remove Mod Styles**, in the main list | one kind per tile: **Remove Mod Hairstyles**, **Remove Mod Beards**, **Remove Mod Make-up** (make-up and brows) |
| Tattoo studio | **Remove Mod Tattoos**, **Remove Mod Piercings**, **Remove Mod Grillz**, beside Grillz | one kind each; tattoos and piercings have a second tile that takes off **all** of them, the game's own too |
| Nail salon | **Remove Mod Nails**, a tab | nails |

<p align="center">
  <img src="screenshots/remove-makeup.jpg" alt="Remove Mod Make-up at the barber" width="100%"><br>
  <sub>Remove Mod Make-up at the barber</sub>
</p>

Highlight the tile to preview yourself without those styles, buy it (free) to take them off.

The game's own **Remove Makeup** at the barber works per make-up tab: it shows in a tab (Lipstick, Eyeshadow, ...)
only while you wear a make-up of that tab, and it removes only that one. Afterwards the tile shows you without it
until you move on.

<details>
<summary><b>What exactly comes off</b></summary>

NPC styles leave the mod's list for this character; the other character's styles stay in your inventory but are taken
off (the game never deletes a style it sold you). NPC styles your character wears without the mod knowing them (from
an older save, for example) come off too. Real shop items of your own character are only taken off by the second tile
in the tattoo studio (**Remove All Tattoos**, **Remove All Piercings**); they stay yours.

</details>

<a name="npc-clothing-racks"></a>

## Where to find NPC clothing

The clothing NPCs wear that no store sells hangs on the clothing stores' racks, among the store's own pieces of the
same kind (switch `npc_clothing`): an NPC polo shirt on the T-shirt rack, an NPC helmet on the army cap rack. Each lead
finds only the pieces that fit their body, on their own racks.

- **Looking for an accessory** (bag, gloves, hat, glasses, jewellery, watch, mask)? Look it up in the first table of your
  lead: it says which rack it hangs on and which stores have that rack. Pieces of a kind no store sells hang on the rack
  that comes closest, so gloves are on the bracelet rack and headphones among the hats.
- **Looking for clothing or shoes?** The tables after it list every rack by kind, with its stores.
- The last table says in which areas the chains have their stores.

The number is how many NPC pieces hang there in all. With `all_styles_everywhere=1` every one of these stores has all of
them, otherwise a store has about half of the pieces that suit it, a different half in each store, and most gift
shops and gun stores and 247 have none.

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
| Wristbands | Wristbands | 14 | Aline's Thrift Store |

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
| Casual shirts | 445 | Aline's Thrift Store; Alpha Convenience Store (Gellhorn); Bargain World; De'Luge Swimwear; Dr Froogal; Ferruccio Tucci (all 5 stores); Hamlet Thrift; Little Cuba Souvenir Store; MID (all 3 stores); Nifty Threads Island Wear; Nola (all 5 stores); Phil's Ammu-Nation; Slinger (all 6 stores); Suburban; This / That (all 4 stores); Yard sale (Port Gellhorn) |
| Cuban shirts | 282 | Aline's Thrift Store; Bargain World; Nola (all 5 stores) |
| Dress shirts | 253 | Ferruccio Tucci (all 5 stores); Nifty Threads Island Wear; Nola (all 5 stores); This / That (all 4 stores) |
| Duty shirts | 87 | Hamlet Thrift |
| Henley shirts | 27 | This / That (all 4 stores) |
| Polo shirts | 300 | Ferruccio Tucci (all 5 stores); MID (all 3 stores); Nifty Threads Island Wear; Nola (all 5 stores); Suburban; This / That (all 4 stores) |
| Sports base tops | 36 | Eris; Nifty Threads Island Wear |
| Sports jerseys | 66 | Aline's Thrift Store; Endzone (all 4 stores); Eris; MID (all 3 stores) |
| Sweatshirts | 45 | Aline's Thrift Store; Alpha Sports (all 6 stores); Bargain World; Billie's Key Lento Gift Shop; Drip Drops; Eris; Key Lento Kahuna; Larry's Lagoon; Lost Mines Souvenirs; Nifty Threads Island Wear; Slinger (all 6 stores); Stock 305; The Wonder Whale; Urban Legendz; Vice Vinyl; Waves |
| T-shirts | 1164 | 247 (Bayside, Downtown, Millport, Washington Beach); Ajax Gym; Aline's Thrift Store; Alpha Convenience Store (Gellhorn); Alpha Sports (all 6 stores); Bargain World; Beach Please; Billie's Key Lento Gift Shop; Chuck's Tackle & Shot; Coastal Auto Care; Coastal Souvenirs; Coquina Box; De'Luge Swimwear; Delgado & Sons; Dirt Merchants; Dock Ring Souvenirs; Dollar Domain; Dr Froogal; Drip Drops; Dynamix Fitness; Endzone (all 4 stores); Eris; Ferruccio Tucci (all 5 stores); Frontier Adventure Golf; Gellhorn Outfitters; Gifts A GoGo; Hamlet Thrift; Hollow Earth Stall; Iron & Oak; Island Dreams; Island Gifts; Key Lento Kahuna; Knick Knack Paddle Shack; Larry's Lagoon; Leroy's; Little Cuba Souvenir Store; Lost Mines Souvenirs; MID (all 3 stores); Nifty Threads Island Wear; Nola (all 5 stores); Phil's Ammu-Nation; Poppers Convenience; Prestige Firearms; Quickscope; Sarena's Bargain Store; Sea Swell Gifts; Slinger (all 6 stores); Souvenir Shop; Starboard Souvenirs; Stock 305; Suburban; Sunshine Sally's; Telegraphe; The Rusty Anchor; The Wonder Whale; This / That (all 4 stores); Thrillbilly Mud Club; Trotman's; Urban Legendz; Venus Fitness; Vice City Firearms; Vice Style; Vice Vinyl; Washed Ashore Souvenirs; Waves; Xero store (Ambrosia); Xero store (Belville); XYZ Market; Yard sale (Key Lento); Zenith |
| Tactical shirts | 22 | Hamlet Thrift; Iron & Oak |
| Tank tops | 266 | 247 (Emerald Springs, Hamlet, Key Lento, Ocean Beach, Port Gellhorn, West Kalaga, West Vice-Dale County); A&L Surf Mart; Alpha Sports (all 6 stores); Beach Please; Billie's Key Lento Gift Shop; Chuck's Tackle & Shot; Coastal Auto Care; Coastal Souvenirs; De'Luge Swimwear; Dirt Merchants; Dr Froogal; Eris; Ferruccio Tucci (all 5 stores); Gellhorn Outfitters; Gifts A GoGo; Hamlet Thrift; Island Dreams; Key Lento Kahuna; Larry's Lagoon; Leroy's; Little Cuba Souvenir Store; Lost Mines Souvenirs; Nifty Threads Island Wear; Nola (all 5 stores); Phil's Ammu-Nation; Prestige Firearms; Quickscope; Rico's Convenience Store; Sarena's Bargain Store; Slinger (all 6 stores); Suburban; Telegraphe; The Wonder Whale; This / That (all 4 stores); Thrillbilly Mud Club; Vice City Firearms; Washed Ashore Souvenirs; Waves; Xero store (Belville) |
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
| Track pants | 285 | Aline's Thrift Store; Alpha Sports (all 6 stores); Drip Drops; Endzone (all 4 stores); Eris; Suburban; This / That (all 4 stores); Urban Legendz |
| Track shorts | 55 | Alpha Sports (all 6 stores); Eris |
| Work pants<br><sub>also Holsters, badges, name tags, patches, tool belts, SWAT and protective gear, bandages</sub> | 284 | Hamlet Thrift; Iron & Oak; Suburban |
| Work shorts | 38 | Thrillbilly Mud Club |

**Underwear and swimwear**

| Hangs on this rack | NPC pieces | Stores with this rack |
|---|---:|---|
| Swim briefs and bikini bottoms<br><sub>also Nipple tape</sub> | 170 | De'Luge Swimwear |

**Shoes**

| Hangs on this rack | NPC pieces | Stores with this rack |
|---|---:|---|
| Brogues | 314 | Callus (all 5 stores); Ferruccio Tucci (all 5 stores) |
| Canvas shoes | 107 | Aline's Thrift Store; Bargain World; Dr Froogal; Flip Flop House; MID (all 3 stores); Nifty Threads Island Wear |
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
| Denim jackets | 45 | Aline's Thrift Store; Bargain World; Dr Froogal; Hamlet Thrift; MID (all 3 stores); Slinger (all 6 stores); Stock 305; This / That (all 4 stores) |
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
| Cargo pants | 357 | Alpha Sports (all 6 stores); De'Luge Swimwear; Dr Froogal; Iron & Oak; MID (all 3 stores); Nifty Threads Island Wear; Nola (all 5 stores); Phil's Ammu-Nation; Stock 305; Suburban; This / That (all 4 stores) |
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
| Swim briefs and bikini bottoms | 360 | De'Luge Swimwear; MID (all 3 stores); This / That (all 4 stores); Thrillbilly Mud Club |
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
| Sneakers | 548 | Aline's Thrift Store; Alpha Sports (all 6 stores); Bargain World; Callus (all 5 stores); Dr Froogal; Endzone (all 4 stores); Eris; Flip Flop House; Hamlet Thrift; MID (all 3 stores); Nifty Threads Island Wear; Podium Sports (all 6 stores); Slinger (all 6 stores); Stock 305; Suburban; WHS (all 5 stores); Yard sale (Key Lento); Yard sale (Port Gellhorn) |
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

<img src="images/readme/section-screenshots.jpg" alt="Screenshots" width="100%">

<table>
  <tr>
    <td width="50%"><img src="screenshots/npc-clothing.jpg" alt="NPC clothing on a T-shirt rack, here with Jason playing as Karim"><br><sub>NPC clothing on a T-shirt rack, here with Jason playing as Karim</sub></td>
    <td width="50%"><img src="screenshots/play-as.jpg" alt="The page Play as: Jason with the face and body of another character"><br><sub>The page Play as: Jason with the face and body of another character</sub></td>
  </tr>
  <tr>
    <td width="50%"><img src="screenshots/shop-grid.jpg" alt="NPC hairstyles at the barber in the 3 x 3 grid"><br><sub>NPC hairstyles at the barber in the 3 x 3 grid</sub></td>
    <td width="50%"><img src="screenshots/menu-shops.jpg" alt="The page Shops: everything in every shop, or each shop its own range"><br><sub>The page Shops: everything in every shop, or each shop its own range</sub></td>
  </tr>
  <tr>
    <td width="50%"><img src="screenshots/barber-npc-tab.jpg" alt="NPC hairstyles by length at the barber, tiles with the mod's logo"><br><sub>NPC hairstyles by length at the barber, tiles with the mod's logo</sub></td>
    <td width="50%"><img src="screenshots/partner-tab.jpg" alt="Jason's hairstyles in Lucia's barber, in a tab of their own"><br><sub>Jason's hairstyles in Lucia's barber, in a tab of their own</sub></td>
  </tr>
  <tr>
    <td width="50%"><img src="screenshots/hair-variants.jpg" alt="One tile, several variants: V (controller: View) switches between them"><br><sub>One tile, several variants: V (controller: View) switches between them</sub></td>
    <td width="50%"><img src="screenshots/tattoo-camera.jpg" alt="An NPC neck tattoo with the camera panel"><br><sub>An NPC neck tattoo with the camera panel</sub></td>
  </tr>
  <tr>
    <td width="50%"><img src="screenshots/remove-tiles.jpg" alt="Remove Mod Tattoos in the tattoo studio, with its two tiles"><br><sub>Remove Mod Tattoos in the tattoo studio, with its two tiles</sub></td>
    <td width="50%"><img src="screenshots/nails.jpg" alt="NPC nails in the nail salon"><br><sub>NPC nails in the nail salon</sub></td>
  </tr>
  <tr>
    <td width="50%"><img src="screenshots/piercings.jpg" alt="NPC piercings"><br><sub>NPC piercings</sub></td>
    <td width="50%"><img src="screenshots/grillz.jpg" alt="Grillz in the tattoo studio, with the mod's tiles"><br><sub>Grillz in the tattoo studio, with the mod's tiles</sub></td>
  </tr>
  <tr>
    <td width="50%"><img src="screenshots/grillz-two-tone.jpg" alt="A two-tone grill"><br><sub>A two-tone grill</sub></td>
    <td width="50%"><img src="screenshots/makeup-tabs.jpg" alt="NPC make-up in tabs of its own"><br><sub>NPC make-up in tabs of its own</sub></td>
  </tr>
</table>

<sub>The pictures with one row of tiles were taken before the 3 x 3 grid; the setting Shop tiles brings the row back.
Some names on them have changed since.</sub>

<a name="settings"></a>

<img src="images/readme/section-settings.jpg" alt="Settings" width="100%">

### The mod's menu

Open the pause menu and choose **ExtendedShops** (needs VISE 0.7.1 or newer; the pause menu closes and the game shows
in the middle of the menu), press <kbd>Ctrl</kbd> + <kbd>M</kbd> or hold <kbd>R3</kbd> and press D-pad right anywhere
in the game, or press <kbd>F4</kbd> (vise-menu) and pick **ExtendedShops** there. The pages are in the bar on the
left, the rows stand left and right of your character, and the box at the bottom right explains the row under the
cursor with its recommended value. The right stick (<kbd>Z</kbd> / <kbd>C</kbd>, <kbd>Q</kbd> / <kbd>E</kbd>) turns the
view and zooms, <kbd>Y</kbd> / <kbd>△</kbd> (<kbd>H</kbd>) hides the menu for a screenshot.

<table>
  <tr>
    <td width="50%"><img src="screenshots/pause-menu.jpg" alt="The ExtendedShops row in the game's pause menu"><br><sub>The ExtendedShops row in the game's pause menu</sub></td>
    <td width="50%"><img src="screenshots/menu-conversion.jpg?v=4" alt="The page Fit NPC styles"><br><sub>The page Fit NPC styles</sub></td>
  </tr>
  <tr>
    <td width="50%"><img src="screenshots/menu-shops.jpg" alt="The page Shops: all shops, then one switch for each kind"><br><sub>The page Shops: all shops, then one switch for each kind</sub></td>
    <td width="50%"><img src="screenshots/menu-shops-clothing.jpg" alt="A single kind of shop, here clothing: pink is sold in every store"><br><sub>A single kind of shop, here clothing: pink is sold in every store</sub></td>
  </tr>
  <tr>
    <td width="50%"><img src="screenshots/menu-controls.jpg" alt="The page Controls: select a line and press the new keys"><br><sub>The page Controls: select a line and press the new keys</sub></td>
    <td width="50%"><img src="screenshots/menu-help.jpg" alt="The page Help: report a problem, status and logs"><br><sub>The page Help: report a problem, status and logs</sub></td>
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

A plate with cut corners does something at once, an arrow › opens something, a switch is on or off (half = some of what
it covers is on). The bottom row shows the keys for the device you use:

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

Some of the thousands of NPC styles land in the wrong tab, and some look the same as another style. The page Styles
fixes that in game: **Sort styles into the right tabs**, **Find styles that look the same** and **Export my
sorting**, to send your sorting in so it becomes the default for every player. How it works, step by step:
[Help sort the styles](#help-sorting).

### Switches

Everything else is in `bin\plugins\ExtendedShops\ExtendedShops.ini`, section `[ExtendedShops]`. `1` = on, `0` = off.
Changes in the ini are read at the next game start.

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
| `own_range_tabs` | empty | With `all_styles_everywhere` `1`: the tabs that keep their own range per shop all the same, by comma, for example `barber.dreads,studio.torso`. Set on the menu's page Shops |
| `cross_character` | 1 | Jason's styles in Lucia's shops and the other way round. Some styles are made for one body and can look wrong |
| `missing_tabs` | 1 | With `cross_character`: a shop also gets the tabs only the other character's shop has |
| `partner_tab` | 1 | With `missing_tabs`: the other character's styles go into an extra tab per row (**Jason** / **Lucia**) instead of being mixed in |
| `npc_styles` | 1 | NPC styles as extra shop items |
| `npc_clothing` | 1 | Clothing only NPCs wear on the clothing stores' racks of its kind, for the lead whose body it fits (uniforms and work clothes at the thrift stores). Where a rack has its own range (`all_styles_everywhere` `0` or `own_range_tabs`) a store sells the pieces that fit its style. Off by itself while Wardrobe Studio is loaded |
| `clothing_sort_by_cut` | 1 | On a rack the colors and prints of one cut of the NPC clothing stand side by side |
| `clothing_colours_in_tile` | 1 | A cut of the NPC clothing is one tile on a rack; V (controller: View) steps through its colors and prints (Page Up / Page Down step back and forth) |
| `clothing_look_tabs` | 0 | The racks with the most NPC clothing get tabs: All (the store's own pieces, then every cut), then Casual, Sport, Swim, Going Out, Work, Street and Story, after the NPCs that wear the pieces. Takes a game restart |
| `npc_tab` | 1 | NPC hairstyles (barber: Short, Medium, Long, Dreads) and NPC nails (nail salon) get tabs of their own; `0` puts them into *Special* and the salon's own tabs |
| `hair_own_body` | 0 (1 with Immersive) | `1`: the barbers list only the NPC hairstyles made for the body you play: men's for Jason, women's for Lucia. Counts from the next visit to a barber (Shops > Only hair for this body) |
| `hair_variant_tiles` | 1 | NPC hairstyles with the same 3D model are one tile; V (controller: View) steps through its variants (in the one-row view D-pad up / down). `0`: every hairstyle a tile of its own. Needs a game restart |
| `hair_variant_native` | 1 | With `hair_variant_tiles`: the variant tiles use the game's own variant groups, as in the tattoo studio |
| `hair_variants_tab` | 1 | NPC hairstyles that use the 3D model of a game hairstyle go into a **Variants** tab behind the NPC tab. Needs `npc_tab` and a game restart |
| `npc_kind_tabs` | 1 | NPC hair colours and make-up (barber), NPC tattoos of each body zone and NPC piercings (tattoo studio) get tabs of their own; `0` mixes them into the game's tabs |
| `npc_list_tabs` | 1 | With `npc_kind_tabs`: Facial Hair Color and Grillz get two tabs, the game's own items and the NPC styles |
| `npc_brows` | 1 | the brows and lashes of all NPCs in the barbers' Brows and Lashes tabs (the game itself lets no one choose brows); `0` leaves them out |
| `npc_body_tattoos` | 1 | NPC tattoos below the head as well; `0`: only head and neck |
| `other_studio_zones` | 1 | An NPC tattoo of a kind only the other character's studio sells still goes into the right zone tab |
| `piercing_metal` | 1 | NPC piercings, which come without a metal (black in the studio), are silver |
| `compare_hair` | 0 | For sorting out duplicates: NPC hairstyle tabs sorted by 3D model, tiles named with their group. Needs a game restart |
| `prices` | 1 | An NPC style costs what the shop item it is based on costs, NPC clothing what the stores' own pieces of its kind cost, from the cheapest to the dearest. 0: both are free. The game's own items keep their prices |
| `price_range` | 0 | Experimental. With prices on, an NPC style costs what one fixed game style of the same kind costs, so prices differ |
| `npc_outfits` | 1 | Loads one outfit of an NPC model when one of its styles is shown in a shop or worn, so the style is there. `0`: only the face tattoos' outfits |
| `face_tattoos` | 1 | Keeps the outfits of nine NPC models loaded that hold the gang face tattoos |
| `list_outfits_body_tattoos` | 0 | In test: NPC body tattoos in a studio list also load their NPC outfits (about 400 models) |
| `preload_npc_outfits` | 0 | `1` loads every NPC outfit (about 500) right after the game start instead of when needed. Not recommended |
| `npc_tiles_always` | 1 | The shop menus list every NPC style from the start, also while its NPC outfit is not loaded yet; the outfit is loaded when the tile is shown |
| `book_npc_styles` | 1 | A bought NPC style goes into the inventory like a real one |
| `play_as_body` | 1 | A lead that plays as another character takes its body shape and height too, and the clothes are fitted to that body; 0: only its face and skin |
| `play_as_met_only` | 0 (1 with Immersive) | A lead can only play as characters you have already met in this save; the list grows with the story, and a message names each new one (**You met a new playable character**). 0: every character |
| `redress_after_load` | 1 | The mod remembers bought NPC styles itself and puts them back on after loading a save |
| `remove_entry` | 1 | Menu entries that take the mod's styles off the current character again, one at the barbers (tiles for hairstyles, beards, make-up with brows) and three in the tattoo studios (tattoos, piercings, grillz) |
| `remove_all_tiles` | 1 | With `remove_entry`: **Remove Mod Tattoos** and **Remove Mod Piercings** get a second tile that takes off every tattoo or piercing, the game's own too (they stay in your inventory) |
| `remove_nails_entry` | 1 | With `remove_entry` on, the nail salon gets such an entry too (a tab with one tile) |
| `remove_alert` | 0 | In test: the message after a removal is the game's alert screen with a button instead of a message card |
| `logo` | 1 | Tiles of NPC styles show `logo.png` |
| `mod_symbol` | 0 | Lays `symbol.png` over the logo's bottom right corner |
| `tile_numbers` | 1 | Tiles of the mod's styles show their place in the tab at the top left (drawn on `logo.png`) |
| `shop_grid` | 3 | The tiles of barbers, tattoo studios and clothing stores: `3` a grid of 3 x 3 that scrolls down, `0` one row like in the game; the wardrobe always has the one row; takes a game restart (Shops > Shop tiles) |
| `game_tabs_first` | 0 | The mod's tabs stand behind all of the game's in every shop's row, instead of starting in second place; takes a game restart (Shops > Game's tabs first) |
| `random_beard` | 0 | Random look also gives Jason a random beard with a random colour |
| `start_message` | 1 | A message a few seconds after loading that says the mod is loaded (not on the first start, when the setup opens) |
| `ready_message` | 1 | With `preload_npc_outfits=1`: a second message once all NPC styles are loaded |
| `developer` | 0 | For development: extra log lines and a menu action that writes data for the generators in `tools/` |
| `groups` | all | Kinds of styles to open: `Hair,FacialHair,Brows,Makeup,Nails,Tattoos,Grills,Piercings` |

</details>

<details>
<summary><b>More keys</b> (the mod's menu sets most of them)</summary>

| Key | Default | Meaning |
|---|:---:|---|
| `menu_key_mod`, `menu_key_vk` | 3, 77 | The keyboard combo that opens the mod menu anywhere in the game: the keys to hold (0 Ctrl + Shift, 1 Ctrl + Alt, 2 Shift + Alt, 3 Ctrl, 4 Alt, 5 off) and the key to press (77 = M; a letter or F1 to F12) |
| `menu_pad` | right | The controller button that opens the mod menu while `[Random] pad_hold` (R3) is held: `right`, `left`, `up`, `y`, `x` or `none` |
| `notifications` | 2 | How many messages the mod shows: 0 none, 1 problems only, 2 problems and actions. A message that fitted styles are off is always a box to close with OK |
| `shop_notices` | 1 | Messages show in the mod's own small window; `0`: the game's hint box |
| `notice_corner` | 0 | Corner of that window: 0 top right, 1 top left, 2 bottom right, 3 bottom left |
| `menu_sound_volume` | 20 | The mod menu plays the game's own menu sounds (open, close, move, tabs, pick, back); `0` switches them off. Where the game's sounds can't be reached the mod plays its own short tones at this volume (0 to 100) |
| `menu_shade` | 1 | How dark the mod menu's sides are over the game: `0` light, `1` normal, `2` dark (Settings > Menu shade) |
| `check_updates` | 1 | Asks GitHub whether a newer release exists: at game start a newer one is offered in a popup (Start update, Later, Open changelog), later in the game only a small message points to Settings > Updates |
| `update_check_minutes` | 30 | How often the check runs again while you play (0 = only at game start) |
| `auto_update` | 0 | 1: a newer release's Setup is downloaded at game start and checked against GitHub's SHA-256. It is installed only when you pick **Install when the game closes** (mod menu > Settings > Updates) |
| `pause_icon` | 1 | The ExtendedShops row in the pause menu shows the mod's logo |
| `tattoo_hair` | 1 | The Head & Neck previews of the mod's tattoos and piercings can tie the hair back |
| `logo_size` | 100 | Size of the logo on the tiles, in percent |
| `npc_outfit_keep_seconds`, `npc_outfits_max` | 90, 60 | How long an NPC outfit stays loaded after its styles were last shown, and how many at most |

Section `[Random]` holds what the random look panel sets (style, loop time, sound volume, categories, the controller
buttons), and `[Convert] game_folder=` names the game folder for fitting NPC styles. Should the mod not find it by itself, starting the
fitting asks you to pick it in a folder window and keeps it here. `[Convert] fitting=` is `on` or `off` (the switch
Fit NPC styles; an ini of an earlier version is moved over once: on when any of its kinds `convert_hair`, ... was on).
`[Convert] fit_mode=` is `as_needed` (On demand: styles worn or looked at are fitted then) or `all` (All in advance:
every style in the background, again after an update that improves the fitting). `[Convert] close_up_copies=done` is
the mod's own note that styles fitted by 1.2.1 have their close-up copies.
`[Random] keys_off=` lists the keys switched off on the Controls page (for example `panel_hide,tie_hair`); the random
look's controller combo is off with `pad_toggle=none`. `[Convert] report_key_mod=` and `report_key_vk=` are the combo that
reports a wrong style in a shop, counted like `menu_key_mod` and `menu_key_vk` (0 and 67 = Ctrl + Shift + C).

</details>

### Texts

Section `[Texts]`. The names of the mod's tabs, menu entries and tiles and a few messages can be changed here, for
example to give the mod another name. A text you change here stays as you wrote it in every language.

**Language:** the menu's page **Settings > Language** (`language` in the ini) sets the language of the mod's menu,
messages, panels and shop tabs: Automatic (the default: the game's language), English, German or French. The names in the
shops change at the next game start; the names of NPC styles, the logs and the Setup stay English.

**Your language is missing?** **Settings > Translate the mod yourself** makes a file with every text and opens its folder;
what you translate shows in the game at once. How it works and how to send it in: [Translating](translating.md).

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
transparent, at most 512 × 512). A changed file is used from the next game start, and updates leave your own
picture alone (delete it to get the mod's back with the next install). The logo's source and generator are
in [`assets/logo`](../assets/logo).

### Files

All in `bin\plugins\ExtendedShops\`. At the top only the settings, the main log and the setup's files; the rest is in
folders (since 1.1.0; the first start of 1.1.0 moves the files of earlier versions there, nothing is deleted).
**Help > Open the mod folder** in the mod's window opens it.

<details>
<summary><b>All files</b></summary>

| File | Purpose |
|---|---|
| `ExtendedShops.ini` | Settings |
| `ExtendedShops.log`, `ExtendedShops.previous.log` | Log of this and the last session: its header, the mod's core and every warning and error. **Please attach it to bug reports.** |
| folder `logs\` | One log per part of the mod (`shop`, `styles`, `random`, `convert`, `fit`, `ui`, `update`, `dev`, `reload`, `install`), `summary.txt` (counts and codes of the session), `install_check.txt` (the result of the install check, as on the menu's Help page), `archive\` (older logs, deleted after 14 days). See [Logs](#logs) |
| folder `data\` | What you made: `KeptStyles.txt` (NPC styles you bought, per character, for putting them back on after loading), `play_as.txt` (the character each lead plays as), `play_as_names.txt` (the names the game gives the characters you have seen, for "only characters you have met"), `category_fixes.txt` and `copy_check.txt` (your sorting from the Styles page), `TattooCameras.txt` (the cameras you picked for NPC tattoos), `RandomLookBackup.txt` and `UnderwearBackup.txt` (your own look while the random look or underwear mode is on, so it comes back even after a crash), `UnderwearLook.txt` (the underwear sets for the random look), `install_check_seen.txt` (the clashing mods the install check has already told you about), `stats.txt` (the play stats on the menu's Start page) |
| folder `converter\` | The converter that fits styles to your body: `esconvert.exe`, `ExtendedShops Converter.exe` (fits them without the game), `convert_models.txt` (the models it converts), `game_folder.txt` (the game folder, for the converter window), `converted.txt`, `convert_*.txt` (what it fitted, its progress and errors), `convert_tidy.request` (after a finished run: unlisted fitted files are deleted at the next start), `reported_styles.txt` (styles you reported as looking wrong), `body_fit_running.txt`, `body_fit_paused.txt` and `body_fit_unclear_ends.txt` (the crash guard: converted styles in use, switched off after a crash, sessions that ended unseen) and the folder `converted\` with the fitted files and `copies\` with the copies of styles for the other body |
| folder `languages\` | Your own translations (`es.po`) and `ExtendedShops.pot`, the file to translate from. Made by **Settings > Translate the mod yourself** |
| folder `cache\` | What the mod learned from the game while you played (`catalog.txt` with shop lists and items, `hair_kit_models.txt`, `pictures\` with the style pictures, ...). Made again when deleted |
| folder `reports\` | Written for you to read or send: `ExtendedShops_report_<time>.zip` and `ExtendedShops_worn_styles.txt` from the Help page, `exports\ExtendedShops_sorting_<time>.txt` from the Styles page |
| folder `update\` | The in-game update: the downloaded setup, its install log and `backup-<version>\` (your files before the update) |
| folder `dev\` | Only with `developer=1`: dumps and tables of the developer tools |
| `before-1.1.0\` in a folder | Only when the update to 1.1.0 found a file twice (the old one at the top and a newer one in its folder): the old one is kept there. Nothing in it is used; delete it when everything works |
| `logo.png`, `symbol.png` | Tile picture and symbol |
| `installed.txt`, `Uninstall ExtendedShops.exe` | From the setup program: the list of installed files and the uninstaller |

</details>

<a name="logs"></a>

### Logs

<p align="center">
  <img src="screenshots/menu-help.jpg" alt="The page Help: what the mod is doing, the newest log lines and the log files" width="100%"><br>
  <sub>The page Help: what the mod is doing, the newest log lines and the log files</sub>
</p>

`ExtendedShops.log` holds the header (version, runner, game, character, settings), the core and every warning and
error of all parts. Each part writes its own file in `logs\`: `shop`, `styles`, `random`, `convert`, `fit`, `ui`,
`update`, `dev`, `reload` (hot reloads) and `install` (the install check). `logs\summary.txt` counts the lines and codes of each session and says how
it ended; it is written when the game closes, a second after any warning or error, and at a crash, with the place
where it crashed. A crash it could not see is named at the next start.

Every line has the same columns: `time | level | area | code | text | key=value`. Levels are `ERROR`, `WARN`,
`INFO` (always written) and `DEBUG`, `TRACE` (only with `developer=1`). Every warning and error has a fixed code such as
`CONV-E01`; [the log codes](notes/log-codes.md) list them with their meaning and likely cause. The same line many times in a row
is written once, followed by `same as above xN`. Logs rotate by themselves: a full file (4 MB for `ExtendedShops.log`, 2 MB for a
part) goes to `logs\archive\`, the last session's files are kept as `.previous.log` and go to the archive at the next
start, and archived files are deleted after 14 days or when the archive grows above 64 MB (oldest first). After an
update the first start also removes log files of earlier versions that nothing writes any more. The mod's menu shows them on
the page **Help**. Section `[Log]` of the ini: `level` (`info`, `warn`, `error`), `debug_areas` / `trace_areas` (with
`developer=1`: `all` or a list such as `styles,convert`), `archive_days`, `archive_mb`.

<a name="help-sorting"></a>

<img src="images/readme/section-sorting.jpg" alt="Help sort the styles" width="100%">

The mod files thousands of NPC styles into the shop tabs by itself, from the game's data. Some land in the wrong tab
(a medium hairstyle among the short ones, an earring among the nose piercings), and some look exactly like another
style. You can fix both in game in a few minutes, and when you send in your sorting, it becomes the default for every
player. Nothing is bought, and your own look comes back when you stop.

### Start

1. Open the mod's menu (pause menu → **ExtendedShops**, or vise-menu).
2. Go to the page **Styles** in the page bar on the left (D-pad / arrow keys left, then down).
3. Pick a tool and press <kbd>A</kbd> / <kbd>✕</kbd> / <kbd>Enter</kbd>. The menu closes, the camera turns to your
   character's face and the tool's panel opens. Every style is put on your character in turn.

<p align="center">
  <img src="screenshots/menu-styles.jpg" alt="The page Styles of the mod's menu, with the two tools on the right" width="100%"><br>
  <sub>The page Styles of the mod's menu, with the two tools on the right</sub>
</p>

The panel always lists its buttons at the bottom, for the controller or keyboard you use.

### Sort styles into the right tabs

The panel is called **Sort styles**. It shows one tab of one list at a time: the list on top (for example
*Hairstyles*), the tab open now in capitals (for example *SHORT*), then the style your character wears ("Style 3 of
120") and every tab of the list. The cursor starts on the tab the style is in now (`filed here`).

1. Look at the style. Turn the camera with <kbd>X</kbd> / <kbd>□</kbd> / <kbd>Del</kbd> (front, left, back, right),
   for example to see a ponytail or a bun.
2. Is it in the right tab? Press <kbd>A</kbd> / <kbd>✕</kbd> / <kbd>Enter</kbd>: the next style goes on.
3. Wrong tab? Pick the right one with up / down, then <kbd>A</kbd> / <kbd>✕</kbd> / <kbd>Enter</kbd>. The line under
   the list says in plain words what belongs in the tab you picked. The style is moved and the next one goes on.
4. When a tab is done, open the next one with <kbd>LB</kbd> <kbd>RB</kbd> / <kbd>L1</kbd> <kbd>R1</kbd> /
   <kbd>PgUp</kbd> <kbd>PgDn</kbd>. After the last tab of a list comes the next list.
5. Stop with <kbd>B</kbd> / <kbd>○</kbd> / <kbd>Esc</kbd>. Next time it opens on the tab you left.

<p align="center">
  <img src="screenshots/sort-styles.jpg" alt="The Sort styles panel with a hairstyle on the character" width="100%"><br>
  <sub>The Sort styles panel with a hairstyle on the character</sub>
</p>

Other buttons: left / right shows another style without moving anything; <kbd>Y</kbd> / <kbd>△</kbd> /
<kbd>Space</kbd> plays through the tab by itself (again to pause). Moving a style back to the tab marked `mod's own`
undoes your change.

| List | Tabs and what belongs in them |
|---|---|
| **Hairstyles** | **Short**: above the ears · **Medium**: down to the chin or shoulders · **Long**: past the shoulders · **Braids**: cornrows, box braids, French braids, pigtails · **Buns**: tied up into a knot on the head (also half bun, top knot) · **Ponytails**: tied back into one tail · **Dreads**: dreadlocks · **Afro**: big round natural curls (also afro puffs) · **Mohawk**: a strip of hair in the middle, the sides shaved or short |
| **Hair colours** | **Blonde**: golden or yellow · **Brown**: light to dark · **Black** · **Platinum**: very light, silver-white · **Bleach Blonde**: bleached, light yellowish white · **Red & Fantasy**: red, ginger and unnatural colours (blue, pink, green ...) · **Other**: grey, mixed, two-tone |
| **Beards** | **Beard**: on chin and cheeks (also stubble, goatee) · **Moustache**: hair above the upper lip only |
| **Piercings** | **Set**: several piercings in one style · **Earring**: lobe or upper ear · **Nose** · **Lips**: in or around the lips · **Brows**: in the eyebrow · **Other**: none of these |
| **Moustache colours**, **Beard colours** | **Black**, **Brown**, **Blonde**, **Red** (also ginger), **Grey & White** (also silver), **Green**, **Blue**, **Other** (pink, purple, mixed). They all start in **Not sorted**: the game's data has no colour name for them |

How to decide:
- Sort by what you see on your character, not by the style's name.
- A style that fits two tabs goes where a player would look for it first: long braids under **Braids**, a long
  ponytail under **Ponytails**.
- Not sure? Press <kbd>A</kbd> on the tab it is in and go on. A wrong move does more harm than none.

Your moves are saved at once in `data\category_fixes.txt`. The shops show them **after a game restart**.

### Find styles that look the same

The panel is called **Find copies**. Some NPC styles have the same game data as another style; most look the same,
a few do not (the look can come from somewhere else). Styles whose data proves the same look (336 hair and beard
colours and hairstyles) are already out of the mod; the groups here are the ones only your eyes can decide. The tool shows them group by group: **D** groups (styles with
the same data), **H** groups (a hairstyle of the game and the NPC hairstyles made from the same 3D model) and **U1**
/ **U2** (moustache and beard colours that no shop sells).

1. Switch through the styles of the group with left / right. <kbd>Y</kbd> / <kbd>△</kbd> / <kbd>Space</kbd> plays the
   group round and round.
2. All the same? Press <kbd>A</kbd> / <kbd>✕</kbd> / <kbd>Enter</kbd> (**Yes, the same**).
   Any difference, even only the colour or a detail at the back? Press <kbd>X</kbd> / <kbd>□</kbd> / <kbd>Del</kbd>
   (**No, they differ**).
3. Up / down goes to the next or previous group.
4. Stop with <kbd>B</kbd> / <kbd>○</kbd> / <kbd>Esc</kbd>. Next time it goes on where you stopped.

<p align="center">
  <img src="screenshots/find-copies.jpg" alt="The Find copies panel with a group of hairstyles" width="100%"><br>
  <sub>The Find copies panel with a group of hairstyles</sub>
</p>

In **U1** and **U2** each row is one colour: mark every colour that looks different from the rest with <kbd>X</kbd> /
<kbd>□</kbd> / <kbd>Del</kbd> (**Outlier**, again to undo), then press <kbd>A</kbd> / <kbd>✕</kbd> / <kbd>Enter</kbd>
(**All others same**). <kbd>LB</kbd> <kbd>RB</kbd> / <kbd>L1</kbd> <kbd>R1</kbd> / <kbd>PgUp</kbd> <kbd>PgDn</kbd>
moves the style shown one place up or down, so that similar styles stand side by side.

Your answers are saved in `data\copy_check.txt`. Of a group you called the same, the shops list only the
first style **from the next game start**, in every tab (a style of the game always stays). The Styles page
shows how far you got ("12 of 485 groups checked").

### Send in your sorting

1. On the Styles page press **Export my sorting**. It writes both lists into one file,
   `plugins\ExtendedShops\reports\exports\ExtendedShops_sorting_<date>_<time>.txt`, and opens the folder with the file marked.
   The file holds only the styles' keys and names, your answers and the mod's version, nothing about you or your PC.
2. [Open a new issue on GitHub](https://github.com/iMex6K/ExtendedShops/issues/new) (a free GitHub account is
   needed), title it *Sorting export*, drag the file into the text box and submit. Add a line if a style caught your
   eye (one that looks broken goes into a [bug report](#found-a-bug) instead).
3. With the next update, your sorting is in the mod for everyone. A style you moved yourself keeps your choice, also
   after updates.

The mod sends nothing by itself. All buttons and details of both tools: [copy-check.md](copy-check.md).

<a name="protagonist-swap"></a>

<img src="images/readme/section-protagonist-swap.jpg" alt="Protagonist Swap" width="100%">

The page [Play as](#play-as) lets you play as someone else without another mod. If you prefer **Protagonist Swap**, both
work together with the settings below. Play as rests while it is loaded.

### Set it up

In Protagonist Swap's F5 menu, under the character:

1. Set **Body** to **Lucia's own** (or Jason's own). With **Body: theirs**, Protagonist Swap skips the game's wardrobe,
   barber and shops, so you can't buy or preview anything there.
2. Set **Wardrobe** to **On**. With Off it keeps its own outfit on and the shops' previews don't show.
3. Save, then load that save under **Load Game** (Continue would load the autosave). The wardrobe and the shops work for
   the new character only after that. Do this whenever you pick another character or change Body. Since its version 3.0
   Protagonist Swap says this is needed only after changing Body.

### What happens to your styles

Bought styles belong to Jason or Lucia, whoever you play: they go onto the character you pick and stay on through saving
and loading. The barber's remove tiles give the character their own hairstyle, beard and make-up back. If the character
has a face of their own, ExtendedShops [fits the styles](#fitted-to-your-body) to it.

<p align="center">
  <img src="images/shots/other-mods-raul.jpg" alt="Raul from Protagonist Swap with an NPC hair colour" width="49%">
  <img src="images/shots/other-mods-vicki.jpg" alt="Vicki from Protagonist Swap with an NPC hairstyle" width="49%"><br>
  <sub>Raul and Vicki from Protagonist Swap with styles bought in ExtendedShops</sub>
</p>

### Limits

These come from Protagonist Swap, not from ExtendedShops:

- Picking characters quickly in the F5 menu can crash the game. Wait about a second after each pick.
- Not every character works everywhere. With some (Raul, for example) the tattoo studio's previews show the plain look,
  without bought styles or grillz.

<a name="modmee"></a>

<img src="images/readme/section-modmee.jpg" alt="Modmee" width="100%">

**Modmee Character Editor** isn't fully supported yet. Modmee keeps putting its own saved look back on, so a style you buy
while it dresses you can come off again. ExtendedShops has a [mod API](#mod-api) for this: once Modmee reads the bought
styles from it, they stay on. That is up to Modmee's developer.

- **No hairstyle previews at the barber** with a Modmee character on Lucia? Add the line `dress_gate=0` to Modmee's
  `modmee.ini`. Without it, Modmee replaces every outfit the game puts on the shop's preview copy.
- **Characters with a face of their own:** ExtendedShops [fits the styles](#fitted-to-your-body) to that face.
- **[Play as](#play-as)** rests while Modmee is loaded.

<a name="other-mods"></a>

<img src="images/readme/section-other-mods.jpg" alt="Other mods" width="100%">

Most mods run next to ExtendedShops without any setup. The setup's overview and the menu page **Help** name mods that are
known to get in the way.

- **Character editors, trainers and wardrobe mods:** a look another mod gives you stays. ExtendedShops puts its styles on
  only at fixed moments (after loading a save, after a character switch, when you buy one) and doesn't check in between.
  - Where the other mod's look leaves a spot empty, your bought style stays on.
  - Where it puts something of its own, that spot belongs to the other mod from then on, also after loading.
  - You still own the style. Put it on or buy it in a shop again and ExtendedShops looks after the spot again.
- **Wardrobe Studio:** [NPC clothing](#npc-clothing) is off while it is loaded; hair, beards, tattoos and all other
  styles work as usual. NPC clothing you bought before can disappear from your save if Wardrobe Studio doesn't have the
  same piece. Keep an older save if you want to go back.
- **Protagonist Swap** and **Modmee** have chapters of their own: [Protagonist Swap](#protagonist-swap),
  [Modmee](#modmee).
- **Mods that hook the same game functions**, such as the text lookup, are chained, not replaced.
- **vise-menu** is optional. Its <kbd>F4</kbd> menu has an entry for the mod's menu too.

<a name="troubleshooting"></a>

<img src="images/readme/section-troubleshooting.jpg" alt="Troubleshooting" width="100%">

### The mod doesn't start

1. Open `vise.log` in the runner's `bin` folder (on Vodka, next to `vodka.exe`). It lists the plugins VISE loaded.
2. **No `vise.log`?** VISE isn't installed in this runner. Run the setup again and let it install VISE.
3. **`ExtendedShops.asi` isn't in the list?** The mod is in another folder. It belongs in `plugins` next to `vise.ini`.
4. **It is in the list, but nothing happens?** Check the game build. The mod only works on 1.0.2.1.

### The setup doesn't find your runner

Press **Add folder** and pick the folder with the runner's program, on Vodka the one with `vodka.exe`. AmericasLauncher
keeps its runners in `%LOCALAPPDATA%\AmericasLauncher\sources\`; a Vodka it built itself is further down, in
`target\release`.

### ExtendedShops is missing from the pause menu

Open the menu with <kbd>Ctrl</kbd> + <kbd>M</kbd> or <kbd>R3</kbd> + D-pad right. The pause menu row needs VISE 0.7.1 or
newer.

### Shops and styles

| What you see | What to do |
|---|---|
| A tab is empty or short | Give it a few seconds: NPC styles load when the shop shows them. Then close the menu and open it again |
| No NPC clothing in a store | The pieces hang among the store's own, on the [rack of their kind](#npc-clothing-racks). Check that **NPC clothing** is on (menu page **Shops**) and that Wardrobe Studio isn't loaded |
| A shop has only some of the styles | Each shop has its own range in the preset Immersive. Turn on **Everything in every shop** on the page **Shops** |
| A style floats or sits wrong | Check that **Fit NPC styles** is on; the preset Lite turns it off. If it still sits wrong, report it in the shop with <kbd>Ctrl</kbd> + <kbd>Shift</kbd> + <kbd>C</kbd> or <kbd>R3</kbd> + D-pad down. It is then fitted again with more care |

### Your character

| What you see | What to do |
|---|---|
| A bought style is gone | Another mod probably put something in its place, and that spot now belongs to the other mod. You still own the style: put it on in a shop again |
| Fitted styles are off after a crash | The game crashed while loading one. Menu page **Fit NPC styles** → **Use fitted styles again** |
| Jason or Lucia is invisible or has no head | Wait a few seconds after loading. If nothing changes, use **Repair invisible character** on the menu page **Help**, then save |
| Styles are missing after you removed the mod | The game can't show NPC styles without it. Install the mod again, or see [Uninstalling](#uninstalling) for the right order |

### Get a save back

1. Close the game and open `%LOCALAPPDATA%\ExtendedShops\Save backups`.
2. Pick the folder of your runner's saves, then the one with the date you want. `from.txt` in it says where the saves came
   from.
3. Copy the saves back to that place. Keep a copy of what is there now.

Still stuck? Look at the [known issues](#known-issues), then [report it](#found-a-bug).

<a name="known-issues"></a>

<img src="images/readme/section-known-issues.jpg" alt="Known issues" width="100%">

- **A few styles still sit wrong.** Hair can float or clip, or a grill is off its place. Nearly all NPC styles and
  styles of the other character fit Jason and Lucia by now; please [report](#found-a-bug) the ones that don't.
- **Some NPC clothing looks wrong.** With over 27,800 pieces we couldn't look at every one: a piece can hide part of the
  body or not show at all. Take it off in the changing room or at the wardrobe. Please [report](#found-a-bug) what you
  find, best as a list: collect a few pieces with their names and send them in one report, not one report per piece.
- **"Remove all styles of the mod" can leave NPC clothing on.** The mod swaps it for clothes of the game you own. Where
  you own none, the NPC piece stays on. Put on something from the game there and save before you uninstall.
- **Play as and NPC clothing switch off next to some mods:** Play as while Protagonist Swap or Modmee is loaded, NPC
  clothing while Wardrobe Studio is loaded. Both come back once the other mod is gone.
- **Some saves from 1.2.1 show no character or don't load.** We don't know the cause yet. If Jason or Lucia has no head,
  the mod puts head, eyes and body back a few seconds after loading. You can also do it by hand: menu page **Help** →
  **Repair invisible character**. Save afterwards. If a save doesn't load at all, keep the setup's save backup and send
  a [bug report](#found-a-bug) with the logs.
- **Protagonist Swap has two problems of its own.** Picking characters quickly in its F5 menu can crash the game, so
  wait about a second after each pick. And with some characters (Raul, for example) the previews in the tattoo studio
  show the plain look, without bought styles or grillz.

<a name="found-a-bug"></a>

<img src="images/readme/section-bug.jpg" alt="Found a bug?" width="100%">

> [!TIP]
> Look at [Troubleshooting](#troubleshooting) and the [known issues](#known-issues) first.

### From the mod's menu

<p align="center">
  <img src="screenshots/menu-help.jpg" alt="The page Help with Report a problem on GitHub" width="100%"><br>
  <sub>The page Help with Report a problem on GitHub</sub>
</p>

1. Open the menu page **Help** and press **Report a problem on GitHub**. The mod packs a zip, opens its folder and opens
   the bug report form in your browser, with version, runner and start filled in.
2. Drag the zip into the form, or paste it with <kbd>Ctrl</kbd> + <kbd>V</kbd>.
3. Write what you did, what happened and what you expected. Add a screenshot if it is about something you see. Submit.

The mod sends nothing by itself, and you need a GitHub account.

<details>
<summary><b>What is in the zip</b></summary>

The file is `plugins\ExtendedShops\reports\ExtendedShops_report_<time>.zip`. It holds:

- `report.txt`: version, runner, settings, worn styles and the end of `vise.log`
- the logs of this and the last session, `summary.txt` and `install_check.txt`; older sessions are left out

Your Windows user name in paths and the computer name are replaced by `<user>` and `<pc>`.

</details>

### By hand

[Open an issue](https://github.com/iMex6K/ExtendedShops/issues/new?template=bug_report.yml) and add:

1. `ExtendedShops.log` and the folder `logs` from `bin\plugins\ExtendedShops\`, and `bin\vise.log`. After a crash also
   the `.previous.log` files, because the next start begins new logs.
2. The mod's version (first line of the log) and the other mods and scripts you use.
3. What you did, what you expected, and a screenshot if it is about something you see.

<a name="for-modders"></a>

<img src="images/readme/section-modders.jpg" alt="For modders" width="100%">

How the mod works inside, what we found out about the game and how to build it.

### How it works

The shops ask the game a few questions through natives: which items does this list hold, is this item sold here, is
it unlocked. ExtendedShops hooks those natives, lets the game answer first and then turns a "no" into a "yes" for
style items, or hands back a longer list.

**NPC styles** are styles (kits) no shop sells. In this game an item's key is its kit hash, so an item with an NPC
kit's hash as key shows that NPC style, if the item database accepts it. The mod makes it accept it in two ways:

1. Every ITEMDATABASE, INVENTORY and UNLOCK native that gets an NPC style's key is answered for a real item of the
   same kind (the template) instead, and item info handed back names the NPC key again.
2. At game start, before a saved game is loaded, the mod copies the template's entries in the game's item tables for
   every NPC style, with the key changed. From then on the inventory books, saves and dresses an NPC style like a
   real one.

**NPC outfits:** many NPC styles only exist in the game's kit store while an NPC that wears them is around. Loading the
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
| `vise_clothing.cpp` | Lets VISE's hook for clothing of other mods stand behind the mod's own on the item lookup |
| `item_texts.cpp`, `item_marks.cpp` | Names, badge and source line of the mod's items |
| `category_fixes.cpp` | Kinds corrected by hand (`data\category_fixes.txt`, made with Sort styles, [copy-check.md](copy-check.md), and the shipped `generated/default_category_fixes.hpp` from `tools/gen_default_category_fixes.py`): which tab of a row lists an NPC style |
| `hair_bodies.cpp` | The body each NPC hairstyle is made for (`generated/hair_bodies.hpp` from `tools/gen_hair_bodies.py`), for the switch `hair_own_body` |
| `style_copies.cpp` | Copies left out of the shops: the proven ones (`generated/proven_copies.hpp` from `tools/gen_identical_styles.py`, [styles/proven_copies.md](styles/proven_copies.md)) and the groups marked the same in `data\copy_check.txt`; a kept copy counts as its original |
| `list_coverage.cpp` | Developer check: which NPC styles the shop lists held this session (`reports\shop_coverage.txt`, [list-coverage.md](list-coverage.md)) |
| `shop_tabs.cpp`, `mod_actions.hpp` | Own tabs and the Remove Mod Styles entry |
| `remove_prompt.cpp` | The barber's Remove Makeup per make-up tab, the plain look on the tile after it, no leftover prompt on other tiles |
| `kept_styles.cpp` | Remembers bought NPC styles and puts them back on after loading; its tick drives the units below |
| `kept_styles_dressing.cpp`, `kept_styles_booking.cpp`, `kept_styles_npc_dressing.cpp`, `kept_styles_load_steps.cpp`, `kept_styles_character_steps.cpp`, `kept_styles_settings.cpp` | Dressing the character with the kept styles, booking them into the game's inventory, dressing an NPC for the developer tests, the tick's steps around loads and for the other character and the shop, the settings the rest of the mod sets |
| `kept_styles_purchase.cpp`, `kept_styles_removal.cpp`, `kept_styles_garments_off.cpp`, `kept_styles_tied_hair.cpp` | What a shop previews and sells, taking styles off again, hair tied back in the tattoo studio |
| `kept_styles_random.cpp`, `kept_styles_random_panel.cpp`, `kept_styles_look_backup.cpp`, `kept_styles_underwear.cpp`, `kept_styles_face_camera.cpp`, `kept_styles_copy_check.cpp` | The random look: rolling, its controls and panel, the look before it, underwear only, the face camera, the copy check of styles with identical data and Fix categories |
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
- **Stable.** Version 1.0 keeps working in every later ExtendedShops; new things only ever come at the end.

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

That is all a mod needs. The rest of this chapter explains each part.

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

1. Ask `es_api_get()` when you need it. `NULL`: ExtendedShops is not there, do what you always did.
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

<img src="images/readme/section-credits.jpg" alt="Credits and license" width="100%">

Made by iMex6K, built with the help of Claude. Thanks to the authors of VISE, MinHook and gta6-runtime-hashes. See [`THIRD_PARTY_NOTICES.md`](THIRD_PARTY_NOTICES.md).

Source available, not open source. Licensed under the [PolyForm Strict License 1.0.0](../LICENSE): free to use, the source is there to read, but it may
not be changed, reused or uploaded elsewhere without the author's written permission. What that means in plain words:
[Terms of use](TERMS.md). Versions up to and including 1.1.2 were published under the GNU General Public License v3.0,
which still applies to those copies.

<a name="copyright-and-notes"></a>

- **No game files included.** The download contains no models, textures or other files from GTA VI. Every style,
  name and picture you see in the shops comes from your own copy of the game at runtime.
- The screenshots show content of GTA VI, © Rockstar Games / Take-Two Interactive. GTA and Grand Theft Auto are
  trademarks of Take-Two Interactive. This project is not affiliated with or endorsed by them.
- Made for single player.
- The logo is the project's own artwork, drawn with the Anton font (SIL Open Font License).

<p align="right"><a href="#top">Back to top ↑</a></p>
