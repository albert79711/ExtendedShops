<a name="top"></a>

<p align="center">
  <img src="docs/images/readme/banner.jpg?v=2" alt="ExtendedShops for GTA VI: every style, every shop" width="100%">
</p>

<h3 align="center">Every hairstyle, tattoo, piercing, make-up, nail style and grill of GTA VI, and the clothes of its NPCs,<br>in the game's own shops, fitted to Jason and Lucia. No trainer menu.</h3>

<p align="center">
  <a href="https://github.com/iMex6K/ExtendedShops/releases"><img src="docs/images/readme/download.png" alt="Download" width="310"></a>
  <a href="https://imex6k.github.io/ExtendedShops/"><img src="docs/images/readme/website.png" alt="Website" width="310"></a>
</p>

<p align="center">
  <a href="https://github.com/iMex6K/ExtendedShops/releases/latest"><img src="https://img.shields.io/github/v/release/iMex6K/ExtendedShops?style=for-the-badge&label=release&color=db2777" alt="Latest release"></a>
  <a href="https://github.com/iMex6K/ExtendedShops/actions/workflows/build.yml"><img src="https://img.shields.io/github/actions/workflow/status/iMex6K/ExtendedShops/build.yml?branch=main&style=for-the-badge&label=build" alt="Build status"></a>
  <a href="https://github.com/iMex6K/ExtendedShops/stargazers"><img src="https://img.shields.io/github/stars/iMex6K/ExtendedShops?style=for-the-badge&color=ffd678" alt="Stars"></a>
  <a href="docs/TERMS.md"><img src="https://img.shields.io/badge/license-PolyForm%20Strict%201.0.0-8a5cff?style=for-the-badge" alt="License: PolyForm Strict 1.0.0, source available"></a>
  <br>
  <img src="https://img.shields.io/badge/GTA%20VI-1.0.2.1-1f1f2e?style=for-the-badge" alt="GTA VI 1.0.2.1">
  <img src="https://img.shields.io/badge/tested%20on-LarpCity%20%7C%20Vodka-1f1f2e?style=for-the-badge" alt="Tested on LarpCity and Vodka">
  <a href="https://github.com/letilav0/VISE"><img src="https://img.shields.io/badge/VISE-0.7.1-1f1f2e?style=for-the-badge" alt="VISE 0.7.1"></a>
</p>

<p align="center"><b>
  <a href="#install">Install</a> ·
  <a href="#features">Features</a> ·
  <a href="#screenshots">Screenshots</a> ·
  <a href="#known-issues">Known issues</a> ·
  <a href="#upcoming">Upcoming</a> ·
  <a href="#found-a-bug">Report a bug</a> ·
  <a href="https://imex6k.github.io/ExtendedShops/">Website</a> ·
  <a href="https://github.com/iMex6K/ExtendedShops/wiki">Wiki</a> ·
  <a href="docs/README.de.md">Deutsch</a>
</b></p>

<a name="features"></a>

<p align="center">
  <img src="docs/images/readme/features.jpg?v=8" alt="5,000+ NPC styles · 27,900+ pieces of NPC clothing · Play as others · Every style in every shop · Jason and Lucia · Fitted to your body · Random look · Your rules · Feels like the original · Off again any time" width="100%">
</p>

<p align="center">
  <img src="docs/screenshots/random-panel.jpg" alt="The random look panel" width="100%"><br>
  <sub>The random look: a new look at the press of a button, with its own panel</sub>
</p>

**New in this version**

- **NPC clothing** in the clothing stores: over 27,900 different pieces, about 14,000 for each of the two
  ([where to find what](https://github.com/iMex6K/ExtendedShops/wiki/NPC-clothing-racks))
- **Play as** one of more than 100 story characters: their face and body, your clothes, styles, money and save
- **A new menu** with your character in the middle, a page for what each shop sells and keys you can change
- **Shop tiles as a 3 x 3 grid** and real names such as "Wavy Lob" instead of "NPC Hairstyle 17"
- **Brows and lashes** of all NPCs at the barber, 32 two-tone grillz in the tattoo studio
- **Styles fitted on demand**, in a few seconds, instead of all at once

Everything else: [changelog](docs/CHANGELOG.md).

<a name="install"></a>

<img src="docs/images/readme/section-installation.jpg" alt="Installation" width="100%">

> [!WARNING]
> **Back up your saves first.** The mod should not harm them, but you never know. The setup does it for you: it
> copies your saves into `%LOCALAPPDATA%\ExtendedShops\Save backups` before it installs. With the zip, copy them
> somewhere safe yourself.

1. **Download** `ExtendedShops-Setup-<version>.exe` from the [Releases page](https://github.com/iMex6K/ExtendedShops/releases).
2. **Run it.** It finds your runner (LarpCity, Vodka or another larp fork), installs [VISE](https://github.com/letilav0/VISE) if you want
   and adds an uninstaller. It backs up your saves first and checks the folder afterwards.
3. **Start the game** and pick a preset. Then walk into any barber, tattoo studio, nail salon or clothing store.

**Needs:** GTA VI build 1.0.2.1 on a larp-based runner (tested: LarpCity v1.2.6 / CNF, Vodka 0.4.14) and VISE 0.7.1 or
newer. On other game builds the mod does nothing.

<a name="virus-scanner"></a>
> [!NOTE]
> **Virus scanner warning?** A few scanners flag the setup with heuristic hits (no known malware), because it carries
> programs inside, writes into your runner folder and is not code-signed. The source and the build are public, the
> release page shows each file's SHA-256, the release notes link the VirusTotal results, and the zip installs the same
> files by hand.
> [Details](https://github.com/iMex6K/ExtendedShops/wiki/Installation#install).

<details>
<summary><b>Install by hand, update, uninstall</b></summary>

- **By hand:** copy the release's `bin` folder into your runner's `bin` folder (the one with `vise.ini`; on Vodka the
  folder with `vodka.exe`). [File list](https://github.com/iMex6K/ExtendedShops/wiki/Installation#install)
- **Update:** the mod tells you at game start when a new release is out: **Start update** downloads it, checks it
  and installs it. Or run the setup: it offers its newest version itself. Your settings stay. New styles need a game
  restart.
- **Uninstall:** first, in the mod's menu, **Styles → Remove all styles of the mod** for Jason and Lucia (NPC
  clothing comes off too), and save. Then run **Uninstall ExtendedShops** (Windows *Installed apps*). [More](https://github.com/iMex6K/ExtendedShops/wiki/Installation#uninstalling)

</details>

<a name="your-choice"></a>

<img src="docs/images/readme/section-choice.jpg" alt="Your choice" width="100%">

On the first start you pick how you want to play. Change it any time in the mod's menu: pause menu →
**ExtendedShops**, <kbd>Ctrl</kbd> + <kbd>M</kbd> or <kbd>R3</kbd> + D-pad right. Its pages are Start, Play as, Shops,
Settings, Controls, Fit NPC styles, Styles and Help.

| Preset | In short |
|---|---|
| **Immersive** | Like the original game: each shop has its own range, styles cost money, only your character's styles, play only as characters you have met |
| **Complete** (recommended) | Everything in every shop, both characters' styles, styles cost money |
| **Lite** | Everything in every shop, free, styles are not fitted to your body: no extra disk space, more styles sit wrong |
| **Custom** | Walks you through every setting |

Every setting and ini switch: [Settings in the wiki](https://github.com/iMex6K/ExtendedShops/wiki/Settings).

<a name="screenshots"></a>

<img src="docs/images/readme/section-screenshots.jpg" alt="Screenshots" width="100%">

<table>
  <tr>
    <td width="50%"><img src="docs/screenshots/npc-clothing.jpg" alt="NPC clothing on a T-shirt rack, here with Jason playing as Karim"><br><sub>NPC clothing on a T-shirt rack, here with Jason playing as Karim</sub></td>
    <td width="50%"><img src="docs/screenshots/play-as.jpg" alt="The page Play as: Jason with the face and body of another character"><br><sub>The page Play as: Jason with the face and body of another character</sub></td>
  </tr>
  <tr>
    <td width="50%"><img src="docs/screenshots/shop-grid.jpg" alt="NPC hairstyles at the barber in the 3 x 3 grid"><br><sub>NPC hairstyles at the barber in the 3 x 3 grid</sub></td>
    <td width="50%"><img src="docs/screenshots/menu-shops.jpg" alt="The page Shops: everything in every shop, or each shop its own range"><br><sub>The page Shops: everything in every shop, or each shop its own range</sub></td>
  </tr>
  <tr>
    <td width="50%"><img src="docs/screenshots/barber-npc-tab.jpg" alt="NPC hairstyles by length at the barber, tiles with the mod's logo"><br><sub>NPC hairstyles by length at the barber, tiles with the mod's logo</sub></td>
    <td width="50%"><img src="docs/screenshots/partner-tab.jpg" alt="Jason's hairstyles in Lucia's barber, in a tab of their own"><br><sub>Jason's hairstyles in Lucia's barber, in a tab of their own</sub></td>
  </tr>
  <tr>
    <td width="50%"><img src="docs/screenshots/hair-variants.jpg" alt="One tile, several variants: V (controller: View) switches between them"><br><sub>One tile, several variants: V (controller: View) switches between them</sub></td>
    <td width="50%"><img src="docs/screenshots/tattoo-camera.jpg" alt="An NPC neck tattoo with the camera panel"><br><sub>An NPC neck tattoo with the camera panel</sub></td>
  </tr>
  <tr>
    <td width="50%"><img src="docs/screenshots/remove-tiles.jpg" alt="Remove Mod Tattoos in the tattoo studio, with its two tiles"><br><sub>Remove Mod Tattoos in the tattoo studio, with its two tiles</sub></td>
    <td width="50%"><img src="docs/screenshots/nails.jpg" alt="NPC nails in the nail salon"><br><sub>NPC nails in the nail salon</sub></td>
  </tr>
  <tr>
    <td width="50%"><img src="docs/screenshots/piercings.jpg" alt="NPC piercings"><br><sub>NPC piercings</sub></td>
    <td width="50%"><img src="docs/screenshots/grillz.jpg" alt="Grillz in the tattoo studio, with the mod's tiles"><br><sub>Grillz in the tattoo studio, with the mod's tiles</sub></td>
  </tr>
</table>

<sub>The pictures with one row of tiles were taken before the 3 x 3 grid; the setting Shop tiles brings the row back.
Some names on them have changed since.</sub>

<a name="other-mods"></a>
> [!TIP]
> **Play as someone else:** the mod's own page **Play as** does it without another mod. It rests while Protagonist Swap
> or Modmee is loaded. **Protagonist Swap:** in its F5 menu set **Body: Lucia's own** and **Wardrobe: On** under the character, then save and load
> once. With Body: theirs it leaves out the game's shops. Wait about a second between two picks in its menu, quick
> picks can crash the game in Protagonist Swap. **Modmee Character Editor:** support is expected and depends
> on Modmee's developer. [Protagonist Swap](https://github.com/iMex6K/ExtendedShops/wiki/Protagonist-Swap) · [Modmee](https://github.com/iMex6K/ExtendedShops/wiki/Modmee) in the wiki

<a name="known-issues"></a>

<img src="docs/images/readme/section-known-issues.jpg" alt="Known issues" width="100%">

- **Single styles still look wrong.** The mod fits the NPC styles and the other character's styles to Jason and Lucia,
  and nearly all look right now. A few single ones still don't: hair can float or clip, or a grill sits in the wrong
  place.
- **Single pieces of NPC clothing can look wrong.** There are thousands of them and not each one was looked at: a piece
  can hide a part of the body or not show at all. Take it off again in the changing room or the wardrobe and
  [report it](#found-a-bug) with its name.
- **"Remove all styles of the mod" can leave NPC clothing on.** It puts clothes of the game you own in its place; where
  you own none, the NPC piece stays. Put something of the game on there before you uninstall the mod, then save.
- **Play as, NPC clothing and other mods:** Play as is off while Protagonist Swap or Modmee is loaded, and NPC clothing
  is off while Wardrobe Studio is loaded. Both come back once the other mod is gone.
- **Saves of 1.2.1 that show no character or don't load.** A few players reported this and the cause is not found yet.
  A Jason or Lucia without a head is given head, eyes and body again a few seconds after a load; **Repair invisible
  character** on the menu page **Help** does it by hand. Save the game afterwards. For a save that doesn't load, keep the
  setup's save backup and send a [bug report](#found-a-bug) with the logs.
- **Protagonist Swap: the game can crash when you pick characters quickly in its F5 menu.** This comes from
  Protagonist Swap, not from ExtendedShops (the game stops while Protagonist Swap is still loading the last pick). Wait
  about a second, until the character has changed, before you pick the next one.
- **Protagonist Swap is unfinished: not every character works everywhere, for example in the tattoo studio.** With
  some of Jason's characters (e.g. Raul) the studio's previews show the character's plain look, without bought styles
  or grillz, and switching tiles looks odd. Protagonist Swap puts its own look over the studio's previews there; this
  has nothing to do with ExtendedShops.

<a name="upcoming"></a>

<img src="docs/images/readme/section-upcoming.jpg" alt="Upcoming features" width="100%">

NPC clothing and playing as other characters, planned here before, are in the mod now.

- **Nothing announced right now.** What would you like to see next? Suggest it with the
  [feature request form](https://github.com/iMex6K/ExtendedShops/issues/new?template=feature_request.yml).

<a name="found-a-bug"></a>

<img src="docs/images/readme/section-bug.jpg" alt="Found a bug?" width="100%">

In the mod's menu, **Help → Report a problem on GitHub** packs your settings and the logs into a zip in
`plugins\ExtendedShops\reports\` (your Windows user name and computer name are taken out) and opens the
[bug report form](https://github.com/iMex6K/ExtendedShops/issues/new?template=bug_report.yml) in your browser with
version, runner and start filled in. Drag the zip into the form (it is also on the clipboard for Ctrl+V), with a
screenshot if it is about something you see. The mod sends nothing; you need a GitHub account.
[What else helps](https://github.com/iMex6K/ExtendedShops/wiki/Report-a-bug)

---

<a name="wiki"></a>
### More in the wiki

| | |
|---|---|
| **[Installation](https://github.com/iMex6K/ExtendedShops/wiki/Installation)** | Requirements, install by hand, update, uninstall |
| **[Presets](https://github.com/iMex6K/ExtendedShops/wiki/Presets)** | The four presets compared |
| **[Features](https://github.com/iMex6K/ExtendedShops/wiki/Features)** | Shops, NPC styles, NPC clothing, Play as, fitting, random look, removing styles |
| **[NPC clothing](https://github.com/iMex6K/ExtendedShops/wiki/NPC-clothing-racks)** | Every rack with NPC clothing and the stores that have it |
| **[Screenshots](https://github.com/iMex6K/ExtendedShops/wiki/Screenshots)** | What it looks like in the shops |
| **[Settings](https://github.com/iMex6K/ExtendedShops/wiki/Settings)** | The mod's menu page by page, every ini switch, texts, files, logs |
| **[Help sort the styles](https://github.com/iMex6K/ExtendedShops/wiki/Help-sort-styles)** | Put styles into the right tabs, find copies, send in your sorting |
| **[Protagonist Swap](https://github.com/iMex6K/ExtendedShops/wiki/Protagonist-Swap)** | The mod Protagonist Swap beside ExtendedShops: settings, pictures, limits |
| **[Modmee](https://github.com/iMex6K/ExtendedShops/wiki/Modmee)** | Modmee Character Editor: support, previews, faces |
| **[Other mods](https://github.com/iMex6K/ExtendedShops/wiki/Other-mods)** | Character editors, trainers, vise-menu |
| **[For modders](https://github.com/iMex6K/ExtendedShops/wiki/For-modders)** | How it works, [modding notes](docs/modding-notes.md), [mod API](https://github.com/iMex6K/ExtendedShops/wiki/Mod-API), [all styles](docs/styles), building |

<sub>Made by iMex6K, built with the help of Claude. Source available, not open source: [PolyForm Strict 1.0.0](LICENSE), free to play, source to read, no re-uploads or changed copies; [terms of use](docs/TERMS.md) ([Deutsch](docs/TERMS.de.md)) · [Third-party notices](docs/THIRD_PARTY_NOTICES.md).
Single-player mod. No game files included: every style comes from your own copy of the game at runtime. Not
affiliated with or endorsed by Rockstar Games or Take-Two. GTA and Grand Theft Auto are trademarks of Take-Two
Interactive.</sub>

