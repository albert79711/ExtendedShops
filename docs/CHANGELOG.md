# Changelog

All notable changes for players are documented in this file.

Each version lists its highlights, then the changes by area and the bug fixes. This project adheres to
[Semantic Versioning](https://semver.org/spec/v2.0.0.html). Every released version has a matching entry under
[Releases](https://github.com/iMex6K/ExtendedShops/releases). Test builds between releases (`1.1.0-dev.N`) get no
entry of their own: what they change waits under [Unreleased] for the next release.

## [Unreleased]

### Bug Fixes

- **Shops**
  - <details><summary>Fixed the 3 x 3 grid showing up in shops the mod does not change, such as the car mod shop</summary>
    <sub><i>Up and Down moved between the tiles there instead of changing the paint type. Only barbers, tattoo studios,
    nail salons and clothing stores have the grid now, every other shop looks and plays like in the game.</i></sub>
    </details>
- **Barber and Tattoo Studio**
  - <details><summary>Fixed Jason or Lucia wearing pieces made for the other one, such as an earring at the throat</summary>
    <sub><i>A piece that is not fitted to the body comes off. If you bought it, it goes on as soon as it is
    fitted.</i></sub>
    </details>
  - <details><summary>Fixed chest tattoos that kept coming off</summary>
    <sub><i>The game never shows a full chest tattoo together with one on the left or right side of the chest. The one
    bought last is worn now.</i></sub>
    </details>
  - Fixed five of the game's make-ups showing Lucia's eyebrows and lashes on Jason
  - Fixed a worn beard shown as not worn after sleeping or loading
- **Clothing Stores**
  - Fixed an NPC mask being off after loading a game
  - Fixed moments in which Jason or Lucia could stand there without clothes
  - Removed Nudist Crop Top 3, which was never visible

## [1.3.2] - 2026-12-25

### Highlights

- About 1,000 more NPC tattoos in the tattoo studios
- Fixed a crash some seconds after putting on an NPC mask
- Fixed beards that changed, got lost or left a dark layer on the face
- Lucia keeps her own toenails when the mod's styles are removed
- Fixed NPC clothing that was invisible or without its colours

Restart needed: yes

### General

- <details><summary>Smaller logs, with a new switch Debug logs on the page Help</summary>
  <sub><i>Off by default: only the start, warnings and errors are written. Turn it on before you reproduce a problem for
  a bug report.</i></sub>
  </details>

### Shops

- <details><summary>About 1,000 more NPC tattoos in the tattoo studios</summary>
  <sub><i>Tattoos on spots only NPCs have (upper and lower arms, thighs, sides of the back, face and more) had no tab and
  were left out. They now stand in the tab of the closest spot. Tattoos on the right wrist moved from the torso to the
  right arm, and the numbers in some tattoo names change.</i></sub>
  </details>

### Bug Fixes

- **Barber and Tattoo Studio**
  - <details><summary>Fixed Lucia's own toenails missing after the mod's styles are removed</summary>
    <sub><i>Her own toenails stood among the NPC nails and were removed with them. They are no longer sold as an NPC
    style. If they are already missing, they come back after the next load. If you reinstalled the mod since, use Remove
    all styles of the mod once.</i></sub>
    </details>
  - Fixed nails meant for Lucia staying on Jason's hands
  - <details><summary>Fixed a dark layer staying on the face after a beard was changed or removed</summary>
    <sub><i>Some of the game's beards bring stubble, side whiskers or chin hair of their own. They now go with the
    beard.</i></sub>
    </details>
  - <details><summary>Fixed a beard of Jason's, or its dark shadow, staying on Lucia's face</summary>
    <sub><i>It comes off by itself when Jason owns that beard and Lucia does not.</i></sub>
    </details>
  - Fixed one of the game's beards turning into an NPC beard after a load
  - Fixed a bought beard being lost when an NPC moustache was worn, and the other way round
  - Fixed Remove Mod Hairstyles taking beards and make-up off, also when it was only looked at
  - Fixed Clean Shaven missing while one of the game's beards is worn
  - Fixed the Remove Polish button missing on NPC nails
  - Fixed Remove Mod Piercings putting the piercings back on when the studio closes
- **Clothing Stores**
  - <details><summary>Fixed a crash some seconds after putting on an NPC mask</summary>
    <sub><i>158 of the NPC masks could cause it.</i></sub>
    </details>
  - Fixed some NPC masks not going on in the item wheel while an NPC ear piercing is worn
  - <details><summary>Fixed NPC clothing that was invisible or without its colours</summary>
    <sub><i>For example Lucia's Hiking Sneakers, and many T-shirts, polo shirts and brogues.</i></sub>
    </details>
- **Stability**
  - Fixed a possible crash shortly after loading a save with NPC clothing on
- **Other Mods**
  - Fixed ExtendedShops keeping out the purchase check that VISE 0.9.9 and newer adds for clothing of other mods

## [1.3.1] - 2026-12-24

### Highlights

- NPC clothing you wear comes back complete after a load
- NPC clothing and tattoos no longer appear late after a load
- Body sliders of Kerosene, Heavy Weight and Modmee work again
- Saved outfits keep their clothes, also NPC clothing and after a restart
- Hood and zip can be changed in the wardrobe again
- 18 more NPC pieces that the stores already sell removed

Restart needed: yes

### General

- <details><summary>Saved styles are restored after a power cut</summary>
  <sub><i>The mod keeps a copy of its own files (bought NPC styles, Play as characters, play stats, your sorting) from
  the last start. If a power cut or a Windows crash leaves one of them empty, the copy is put back.</i></sub>
  </details>

### Clothing Stores

- <details><summary>Removed 18 pieces of NPC clothing that the stores already sell themselves</summary>
  <sub><i>For example the Eris Basics Track Shorts or the Los Santos Pounders Pants. If you bought one of them, you keep
  it.</i></sub>
  </details>

### Updates and Setup

- <details><summary>Setup shows a note about other mod loaders</summary>
  <sub><i>If ViceHook, Kerosene, LuzHook, VIper or ScriptHook VI is in the runner folder, the Overview shows a note:
  ExtendedShops is only tested with VISE. The note does not stop the install.</i></sub>
  </details>

### Bug Fixes

- **General**
  - Fixed the game sometimes standing still while a save loads
- **Clothing and Wardrobe**
  - Fixed saved outfits being emptied when the wardrobe is opened
  - <details><summary>Fixed saved outfits losing NPC clothing after a game restart</summary>
    <sub><i>Every save now remembers what your saved outfits hold. An outfit that already lost pieces has to be saved
    once more in the wardrobe.</i></sub>
    </details>
  - <details><summary>Fixed worn NPC clothing missing after a load when several pieces were worn</summary>
    <sub><i>Only the piece put on last was sure to come back; the game filled the rest with its own clothes. Every save
    now remembers all pieces you wear. Put them on once more with this version, then save.</i></sub>
    </details>
  - Fixed bought NPC clothing appearing late after a load or a character switch
  - Fixed NPC clothing that was not loaded yet missing from a saved outfit when you put it on
  - Fixed the game putting on clothes after a load where you wore or saved none, for example no top
  - Fixed NPC clothing losing how it was worn after a load, for example with or without a belt
  - Fixed NPC clothing being put on again after you put it on and took it off in the same visit
  - Fixed hood and zip not changing with Up and Down in the wardrobe
  - Fixed an older NPC jacket coming back in place of the jacket picked last
  - Fixed some bought NPC tops not being put on
  - Fixed a purchase in a clothing store doing nothing shortly after a load
- **Barber and Tattoo Studio**
  - Fixed tattoos that came and went or appeared late after a load
  - Fixed an NPC piercing coming off shortly after the start of the game
  - Fixed five of the game's make-ups (such as Subtle Natural) showing no eyebrows
  - Fixed the headband of your own hairstyle missing after you removed an NPC hairstyle
  - Fixed NPC grillz that needed two presses to take off after a load
  - Fixed shoes covering the toenails in the nail salon
  - <details><summary>Fixed NPCs such as Mia wearing piercings the game hides</summary>
    <sub><i>Some NPC piercing sets now also show fewer pieces on Jason and Lucia, as on the NPCs.</i></sub>
    </details>
- **Other Mods**
  - Fixed the body sliders of Kerosene, Heavy Weight and Modmee being switched off by ExtendedShops 1.3.0
  - Fixed the mod API not being available to other mods
- **Play as**
  - Fixed clothes not being fitted when the game's folder path contains an umlaut or another special character
- **Setup and Converter**
  - Fixed the converter window not scrolling
  - Fixed screenshots in the Setup being cut off

## [1.3.0] - 2026-12-23

### Highlights

- NPC clothing in the clothing stores: over 27,800 different pieces
- Play as: over 200 characters of the story, with their face and body
- New mod menu: opens anywhere with Ctrl+M or R3 + D-pad right, in English, German or French
- Shop tiles in a 3 x 3 grid, everything in every shop or only what you pick
- NPC styles with real names, brows and lashes of all NPCs, two-tone grillz
- NPC styles fitted on demand, less stutter in shops, automatic repair for an invisible Jason or Lucia

Restart needed: yes

### Fitting NPC Styles

- <details><summary>NPC styles are fitted as you need them</summary>
  <sub><i>Fitting adjusts NPC hair, beards, piercings and grillz to Jason's or Lucia's head. Clothes are not affected.
  The menu page Conversion is now called Fit NPC styles and has two settings. Fit NPC styles turns fitting on or off.
  When to fit has two options: On demand (default) fits a style when you wear it or look at it in a shop, All in
  advance fits every style once. The update sets On demand for all players. Fitting stays on if any kind was on
  before. The settings for kinds, faces, the game folder and "Use the game's own model for this body first" have been
  removed; the mod now handles them automatically. The buttons Fit all again and Delete fitted files remain.</i></sub>
  </details>
- <details><summary>Styles can be fitted without the game running</summary>
  <sub><i>Optional. The last page of the Setup has the same two settings and, with All in advance, the button Fit all
  now. To open the page later, start ExtendedShops Converter.exe or esconvert.exe in the mod's converter folder. If
  you start the game before fitting has finished, it continues in the game.</i></sub>
  </details>
- <details><summary>Worn and looked-at styles are fitted first</summary>
  <sub><i>Fitting all pauses while you are in a shop. The game's message shows a spinner and the time left.</i></sub>
  </details>
- <details><summary>Styles are fitted to faces from other mods</summary>
  <sub><i>With On demand, the styles you wear or look at are fitted; with All in advance, all of them. The Setup and
  the converter also fit styles to these faces.</i></sub>
  </details>
- <details><summary>Fitting asks for the game folder if it is not found</summary>
  <sub><i>You choose the game folder in a folder window.</i></sub>
  </details>
- <details><summary>Fitted styles no longer change NPCs nearby</summary>
  <sub><i>Each character uses their own copy of a fitted style.</i></sub>
  </details>
- <details><summary>Fewer crashes switch fitted styles off</summary>
  <sub><i>Fitted styles are now only switched off after a crash while a fitted style loads, or after two sessions in a
  row that did not end normally and for which no cause was found. The mod shows a message. You can switch them on
  again on the page Fit NPC styles.</i></sub>
  </details>

### Shops

- <details><summary>Shop tiles as a grid</summary>
  <sub><i>Barbers, tattoo studios and clothing stores show their tiles in a grid of 3 columns and 3 rows that scrolls
  down, instead of one long row. Arrow keys move between tiles in all four directions. A hairstyle tile with variants
  steps through them with V (controller: View), shown with the game's key symbol after its name. Setting "Shop
  tiles": 3 x 3 grid or One row like in the game; takes a game restart.</i></sub>
  </details>
- <details><summary>Color and variant key works with a directly connected DualSense</summary>
  <sub><i>The mod's other controller shortcuts still need a controller that Windows shows as an Xbox controller, for
  example through Steam.</i></sub>
  </details>
- <details><summary>Setting to put the game's own tabs first</summary>
  <sub><i>If "Game's tabs first" on the Shops page is on, the mod's tabs come after all of the game's tabs. If it is
  off (default), they start in second place. Requires a game restart.</i></sub>
  </details>
- <details><summary>Clothing stores sell NPC clothing</summary>
  <sub><i>Clothing stores now sell clothes, shoes, hats and accessories that only NPCs wear in the original game. They
  are on the racks with the store's own pieces of the same kind and only for the character whose body they fit. Kinds
  without a rack of their own, such as bags, gloves, socks, ties, helmets and costumes, are on the rack of a similar
  kind. The guide's page "Where to find NPC clothing" lists every rack and its stores. All colors of a piece share one
  tile. A color wheel in the corner of the tile means that more colors are available; V (controller: View) switches
  between them. Bought pieces are saved with your game and are available in the wardrobe, on a shelf named
  "ExtendedShops" in each group, and in changing rooms. Prices are within the price range of the store's own pieces of
  the same kind: clothes of wealthy NPCs cost close to the highest price, work clothes close to the lowest. With "NPC
  styles have prices" off (preset Lite), NPC clothing is free. If the stores have their own range, each store only
  sells pieces that match its style; "Everything" on the menu page Shops makes every store sell all of them. NPC
  shirts, T-shirts, sweatshirts and hoodies are worn without a tank top and are replaced when you put on another top.
  The setting "NPC clothing" turns NPC clothing on or off. It is disabled while Wardrobe Studio is loaded.</i></sub>
  </details>
- <details><summary>Not all NPC clothing has been checked: please report display errors</summary>
  <sub><i>Not all of the 27,800 pieces have been checked in the game. Please collect several pieces with their names
  in one report.</i></sub>
  </details>
- <details><summary>NPC styles and clothes have real names</summary>
  <sub><i>Names such as "NPC Hairstyle 17" have been replaced. The new names describe the item or the NPC that wears
  it: "Wavy Lob", "Curly Goatee", "Office Loafers", "Raul's Shirt", "Tourist Lipstick". Items with the same name get a
  number. NPC clothes no longer carry the name of the game piece they copy.</i></sub>
  </details>
- <details><summary>Tiles of the mod's styles show their number in the tab</summary>
  <sub><i>The number at the top left of a tile is its position in the tab. It matches the game's count above the
  tiles. The setting "Numbers on the tiles" turns it on or off. The logo now fills the whole tile.</i></sub>
  </details>
- <details><summary>Added the brows and lashes of all NPCs at the barber</summary>
  <sub><i>At the barber: the make-up tab Brow Makeup is now Brows, and the Brows and Lashes tabs hold them beside the
  brow and lash make-ups. One brows and one lashes are worn at a time; those made for Lucia show Jason's own on him
  and the other way round.</i></sub>
  </details>
- <details><summary>Added a setting to only show NPC hairstyles for your character's body</summary>
  <sub><i>New setting "Only hair for this body" on the menu page Shops: the barber lists only the NPC hairstyles made
  for men (Jason) or women (Lucia). On in the preset Immersive, also after an update if you play with it; off in the
  others.</i></sub>
  </details>
- <details><summary>Added two-tone grillz in 8 colour combinations</summary>
  <sub><i>Gold with coloured stones, and white with gold stones, for two designs per character in the studio.</i></sub>
  </details>
- <details><summary>NPC grillz shown with the grill camera, colours per character</summary>
  <sub><i>NPC grillz show the open mouth with the grill camera. Grill colours list only the designs of the character
  played. Every grill shows its own name and its set. NPC Grillz 12 is gone (same as
  Beige Bejeweled).</i></sub>
  </details>
- <details><summary>Notices while a style loads or is not fitted yet</summary>
  <sub><i>A notice with a spinner while an NPC style loads for its preview; a short notice on styles not yet fitted
  to the body or face you wear.</i></sub>
  </details>
- Pencil Mustache, Half Horseshoe Mustache and Horseshoe & Growth no longer also offered as NPC beards
- Worn NPC make-up, nails, brows and lashes show "Applied" on their tile
- Random Look: no make-up or women's hairstyles on men and no beard on women unless switched on
- Random Look: men mostly get short or medium hair, seldom long; Hair length is set for men and women separately
- Random Look: categories you switch off stay off after a restart
- NPC brows show their own name and price instead of "Subtle Natural"
- After loading, the make-up tick sits on the NPC make-up bought last
- A facial hair color of the game bought over an NPC one stays on
- <details><summary>Piercing Sets tab lists each set once</summary>
  <sub><i>79 sets were copies of six others.</i></sub>
  </details>
- <details><summary>Fingernails tab lists each look once</summary>
  <sub><i>21 NPC nails were copies of two others and of Cherry Red Gel. A pair you bought keeps its look.</i></sub>
  </details>
- <details><summary>Remove Mod Piercings / Grillz only take off what you wear</summary>
  <sub><i>Pieces you own but do not wear are not changed. Pieces that were taken off can be put on again with
  EQUIP.</i></sub>
  </details>

### Other Mods

- <details><summary>Bought styles stay on after a swap mod changes the character</summary>
  <sub><i>With Protagonist Swap and similar mods, bought styles go back on when Jason or Lucia gets another
  character's look, the styles you wore move to the new character, and the face fitting names the character (e.g.
  "for Raul").</i></sub>
  </details>
- <details><summary>Mod API: other mods can read bought and worn styles</summary>
  <sub><i>Other mods can ask for the names of styles and NPC clothing, what was bought and worn, whether Play as or
  the Random Look runs, whether two items take the same spot, which kit a fitted piece stands for and whether anything
  changed, and can take over a spot the player cleared in their menu (guide: Mod API).</i></sub>
  </details>
- <details><summary>Clothing other mods add through VISE works beside ExtendedShops</summary>
  <sub><i>Needs VISE 0.9.5 or newer.</i></sub>
  </details>

### Mod Menu

- <details><summary>Added a language setting: English, German and French, more languages can be added by players</summary>
  <sub><i>Settings > Language: Automatic (default, the game's language), English, German or French. Covers the menu,
  messages, the random look panel and the mod's shop tabs and tiles (those from the next game start). NPC style names
  stay English. Settings > Translate the mod yourself makes a file with every text; changes show in the game at
  once.</i></sub>
  </details>
- <details><summary>Added Play as: play as another character of the story</summary>
  <sub><i>Choose a character on the menu page Play as: male characters for Jason, female characters for Lucia. Face,
  skin, brows and lashes change, and optionally body shape and height. Clothes, hair, styles, weapons, money, save and
  voice do not change. The choice is saved per save game. Play as is disabled while Protagonist Swap or Modmee is
  loaded.</i></sub>
  </details>
- <details><summary>Preset Immersive: Play as is limited to characters you have met</summary>
  <sub><i>The list grows with the story; a message names each new playable character you meet. Ini switch
  play_as_met_only.</i></sub>
  </details>
- <details><summary>Menu shows the game in the middle, pages on the left</summary>
  <sub><i>Pages in a bar on the left, your character in the middle with the camera held on them, help for each row
  at the bottom right, Roboto for all text. The sides are see-through. In a car the camera goes round the car; in water or
  falling it stays where it was.</i></sub>
  </details>
- <details><summary>Added turning and zooming the view of your character in the menu</summary>
  <sub><i>Z / C or the right stick turn the view round your character, Q / E or the right stick move it nearer or
  further. H or Y / triangle hides the menu for a screenshot.</i></sub>
  </details>
- <details><summary>Added Menu shade setting</summary>
  <sub><i>Settings > Menu shade: light, normal or dark sides.</i></sub>
  </details>
- <details><summary>Pages regrouped into Start, Shops, Settings, Controls, Fit NPC styles, Styles, Help</summary>
  <sub><i>What the shops sell to Shops, Remove styles and Sort & check to Styles, Status, Logs and About to Help.
  Settings holds the update rows and the reset, which now covers the clothing, tile, shade and key settings too.</i></sub>
  </details>
- <details><summary>New page Shops: what is sold everywhere, per shop, category or tab</summary>
  <sub><i>One switch for all shops, one for each kind. LB / RB or Tab opens a single kind of shop with its categories
  and tabs: pink tabs are sold whole in every shop, grey ones as each shop's own range. X / square or R resets the
  open shop. Only what the mod adds; the game's own styles stay as they are.</i></sub>
  </details>
- <details><summary>Key combos are changed by pressing them</summary>
  <sub><i>On the Controls page: select a line, press the new keys. Esc keeps the old ones, Delete switches the combo
  off, a combo already in use is refused. The keys inside the Random look panel moved to a page of their own.</i></sub>
  </details>
- <details><summary>Menu rows show whether they run an action, open a page or switch a setting</summary>
  <sub><i>A button runs an action, an arrow opens a page or list, a switch turns a setting on or off. Two update
  switches became one choice (Off, Tell me, Download), two clothing color switches one (In one tile, Side by side).
  Random look can be started from the page Styles.</i></sub>
  </details>
- <details><summary>Ctrl+M or R3 + D-pad right opens the menu</summary>
  <sub><i>Ctrl+M or R3 + D-pad right; each combo can be switched off on the Controls page. Opening the menu from the
  pause menu closes the pause menu.</i></sub>
  </details>
- <details><summary>Menu is moved with the D-pad only</summary>
  <sub><i>The D-pad moves through rows, columns and the page bar; LB / RB only switch the shop on the page
  Shops.</i></sub>
  </details>
- <details><summary>Start page shows play stats</summary>
  <sub><i>Play time in total and per character, styles bought, random looks, favourite shop.</i></sub>
  </details>
- <details><summary>Menu plays the game's menu sounds</summary>
  <sub><i>The game's own menu sounds; Settings > Menu sounds turns them off.</i></sub>
  </details>
- <details><summary>"New underwear set found" notice removed</summary>
  <sub><i>Sets are still learned in shops. The mod's name in its messages is written like the logo.</i></sub>
  </details>
- <details><summary>Remove all styles of the mod also takes NPC clothing off</summary>
  <sub><i>NPC clothing is replaced with clothes of the game that you own. If you own no matching piece, the NPC piece
  stays on and the mod shows a message. You keep the NPC pieces you bought.</i></sub>
  </details>

### Updates and Setup

- <details><summary>Setup lists other mods and problems before installing</summary>
  <sub><i>The Setup lists other mods in the runner folder and whether they work with ExtendedShops. It also shows
  problems that prevent the installation: game running, no write access, too little disk space.</i></sub>
  </details>
- <details><summary>Setup shows each runner's own save folder</summary>
  <sub><i>Each runner's own save folder (AmericasLauncher, Vodka launcher, VILauncher); Change save folder in every
  row. Rows are shorter; Show details opens the rest.</i></sub>
  </details>
- Setup can update VISE
- <details><summary>Needs VISE 0.9.7 or newer</summary>
  <sub><i>The Setup installs or updates it. With an older VISE the mod still starts but asks at every start to
  update.</i></sub>
  </details>
- Setup checks its own files before installing them
- <details><summary>Setup shows what an update keeps</summary>
  <sub><i>Bought styles, settings and fitted NPC styles stay. Fitting all NPC styles is no longer a step of its own:
  the last page offers it, Done is enough.</i></sub>
  </details>
- <details><summary>Auto-update also updates an old VISE</summary>
  <sub><i>When the game closes, the update installs VISE 0.9.7 or newer too if the runner has an older one.</i></sub>
  </details>
- <details><summary>Uninstaller backs up your saves first</summary>
  <sub><i>It also asks you to close the game first, clears logs and caches, and has an option of its own for the fitted
  NPC styles. Its entry in Windows' Installed apps goes only once everything is removed.</i></sub>
  </details>
- Setup knows Protagonist Swap and Wardrobe Studio
- Setup finds runners installed by AmericasLauncher
- Install check no longer reports ViceHook as a conflict
- Converter checks for free disk space before it starts
- <details><summary>Auto-update shows when it is done</summary>
  <sub><i>A small window at the top of the screen is shown while the update is installed after the game has closed. If
  you start the game before it is done, the update is installed the next time you close the game.</i></sub>
  </details>
- If an installation fails, all previous files are restored
- Updates no longer replace your own logo.png and symbol.png

### Bug Fixes

- **Shops**
  - <details><summary>Fixed bald first preview</summary>
    <sub><i>The first NPC hairstyle looked at in a session or a tab showed bald until the next tile.</i></sub>
    </details>
  - <details><summary>Fixed hairstyle variants getting stuck</summary>
    <sub><i>After a few steps the variant key did nothing, or a tile you came back to showed another variant than its
    name said.</i></sub>
    </details>
  - <details><summary>Fixed a purchase or removal for one lead changing the other</summary>
    <sub><i>With both out together or right after a switch: the old make-up, beard or tattoo came off the wrong lead,
    and tiles read "Applied" for what the other one had bought.</i></sub>
    </details>
  - Fixed clothes bought for the other lead at a clothing store counting for the one you play
  - Fixed stutter while a tab builds its previews
  - <details><summary>Fixed short freezes in shops, after loads and character switches</summary>
    <sub><i>The first shop menu of a session, the first look at a hairstyle, buying a piece of clothing, and the
    moment after a load or a character switch.</i></sub>
    </details>
  - <details><summary>Fixed memory growing while NPC styles are fitted</summary>
    <sub><i>Most with All in advance: the game kept several MB more every few seconds until it was closed.</i></sub>
    </details>
  - <details><summary>Fixed every barber having every NPC hairstyle</summary>
    <sub><i>With "Everything in every shop" off; each barber now has its own part.</i></sub>
    </details>
  - <details><summary>Fixed paid styles not being applied</summary>
    <sub><i>A hairstyle bought while still loading, and some beards of the game's list (e.g. Pencil Mustache, Half
    Horseshoe Mustache).</i></sub>
    </details>
  - <details><summary>Fixed remove tiles taking off or flickering styles</summary>
    <sub><i>Looking at remove tiles without buying no longer leaves you bald or without your bought NPC hairstyle;
    styles no longer flicker while resting on one; the Remove Makeup prompt stays after a purchase.</i></sub>
    </details>
  - <details><summary>Fixed own brows and lashes missing, doubled or flickering</summary>
    <sub><i>Missing after buying and removing a brow or lash style, flickering after a barber visit, doubled with NPC
    make-ups and brows that bring their own, taken away in NPC make-up previews.</i></sub>
    </details>
  - <details><summary>Fixed a white piece showing through Jason's shirt</summary>
    <sub><i>A crop T-shirt under another top showed through it; it now stays off while another top is worn. NPC
    clothing made for the other character's body no longer stays in a look either.</i></sub>
    </details>
  - Fixed the shop title staying empty after the slash on the mod's tabs (for example "PIERCINGS / ")
  - Fixed remove tiles showing "Currently sold out"
  - Fixed Remove Mod Hairstyles costing money
  - Fixed Remove Mod Make-up changing the hair color in its preview
- **Tattoo studio**
  - <details><summary>Fixed tied-back hair popping, flickering or staying on</summary>
    <sub><i>Own hair and beard popping in between Head & Neck tiles, piercings flickering in the Piercings tab, the
    tied hair and beard staying on after standing up or leaving the studio, the panel disappearing when the mod
    updated during a visit.</i></sub>
    </details>
  - Fixed Lucia leaving bald when a kept hairstyle was not in the save
  - Fixed barber hairstyles with a headband showing your NPC hairstyle instead
  - Fixed Remove Mod Tattoos taking a piercing off in its preview
  - Fixed a bought tattoo giving way to the one it replaced after the next load
  - Fixed tiles reading "Applied" while you only looked at them, so buying did nothing
  - Fixed the other character's worn styles reading "Owned" instead of "Applied"
- **Piercings and grillz**
  - <details><summary>Fixed owned NPC piercings and grillz not staying on</summary>
    <sub><i>"Owned" right after the purchase and gone at the next removal; EQUIP not putting them on; putting one on
    taking the other of its slot out of the save.</i></sub>
    </details>
  - <details><summary>Fixed wrong grill names and colours</summary>
    <sub><i>Mod grillz all read "Gold & Pink Bejeweled"; Lucia's Panels, Bejeweled, Window Frame and Canine Panels all
    looked the same gold.</i></sub>
    </details>
  - <details><summary>Fixed piercing sets that showed nothing, and NPC piercings showing black</summary>
    <sub><i>The game never shows an NPC ear lobe piercing and an NPC piercing set together. They now replace each
    other; the replaced one stays owned.</i></sub>
    </details>
  - Fixed the other character's grillz and piercings sitting off close up
  - Fixed a bought piercing coming off when buying clothes
- **Hair**
  - Fixed a moustache color or a beard color being gone after the next load when both were worn
  - Fixed the other character leaving a salon with your character's styles when it served them
  - Fixed the other character's hairstyles with strands of the wrong body or flat pieces floating above the head
- **Fitting styles**
  - Fixed Delete fitted files leaving the files for other faces, other bodies and copies behind
  - Fixed crashes in shops on runners such as CNF
  - Fixed a rare crash while the game shows a menu or list, also outside shops
  - <details><summary>Fixed a crash after very many different hairstyles in one session</summary>
    <sub><i>For example an hour of Random Look. In such a session the hairstyles shown last can keep the game's own
    shape until the next start.</i></sub>
    </details>
  - <details><summary>Fixed Jason or Lucia staying invisible in a save</summary>
    <sub><i>A missing head, eyes and body go back on a few seconds after a load. By hand: "Repair invisible
    character" on the menu page Help. Save afterwards. A look without a head is no longer written into the save.</i></sub>
    </details>
  - Fixed "game folder not found" when the runner sits inside the game folder (e.g. LarpCity)
  - <details><summary>Fixed fitting not finishing</summary>
    <sub><i>The same styles were fitted again at every start; the counter could pass the total; two runs could start
    at once. A fitting that stands still for 15 minutes is started again, also in the converter and for other mods'
    faces.</i></sub>
    </details>
  - Fixed the fitted files' folders growing with every run
  - <details><summary>Fixed parts of the look vanishing when converted styles are off</summary>
    <sub><i>After the crash guard turned converted styles off, a fitted style still in the look or the save was not
    drawn at all; it is now drawn as the game has it.</i></sub>
    </details>
- **Saving**
  - <details><summary>Fixed styles of one save showing up in another</summary>
    <sub><i>Each save now remembers what Jason and Lucia wear. Saves made before this version do so from the next time
    you save.</i></sub>
    </details>
  - <details><summary>Fixed bought styles and own looks getting lost while another program holds the mod's files</summary>
    <sub><i>For example a virus scanner or a backup program. The mod tries again and notes it in its log.</i></sub>
    </details>
- **Other mods**
  - Fixed the ExtendedShops row missing from LarpCity's pause menu
  - Fixed the ExtendedShops icon being on another plugin's row in the pause menu
  - <details><summary>Fixed bought styles coming off</summary>
    <sub><i>When another mod's menu puts an item on (such as glasses), or for the rest of the session once another
    mod changed the look (the setting other_look_mods is gone).</i></sub>
    </details>
  - <details><summary>Slots filled by another mod stay with that mod</summary>
    <sub><i>A spot another mod fills with its own item (hair, beard, make-up ...) stays with that mod, also after
    loading, until you put a style there in a shop.</i></sub>
    </details>
  - <details><summary>Fixed looks of other mods (e.g. Modmee) being changed</summary>
    <sub><i>Their face saved as Jason's or Lucia's own look; Jason naked after switching back from a look that lent
    him its clothes; their make-up and nails taken off in a shop; an NPC's own brows under bought ones; toenail
    previews in the floor when the mod makes you taller.</i></sub>
    </details>
  - Fixed the other character standing by without their hair after the game changed their clothes
  - <details><summary>Fixed remove tiles giving a previous character's hairstyle</summary>
    <sub><i>They gave you the hairstyle of a character played before; now they give the played character their own
    hairstyle, beard and make-up back.</i></sub>
    </details>
- **Random look**
  - <details><summary>Fixed the random look and "Underwear only" going over to the other lead at a switch</summary>
    <sub><i>Both now end when you switch between Jason and Lucia; the look and the clothes from before come back when
    you play that lead again.</i></sub>
    </details>
  - Fixed "Underwear only" sometimes not switching while a look was still loading
  - Fixed a saved random look getting the other character's hairstyle a moment later
  - Fixed a saved random look losing its hair color after switching to the other character
  - Fixed bought tattoos and hairstyles being gone for good after a random look
  - Fixed another owned grill being on after a random look
  - Fixed other lashes being on after a random look
  - Fixed worn lash make-up being gone after only looking at a remove tile
  - Fixed a worn grill or lash make-up being gone after a game start
  - Fixed a bought tattoo going off again when a character has bought very many styles
  - Fixed make-ups lost after a game start when the game was saved during a random look
  - Fixed the keys of the random look, Sort styles and Find copies also opening the phone and the pause menu
  - Fixed Sort styles and Find copies showing codes in names and help lines

## [1.2.1] - 2026-12-16

### Highlights

- Works together with Wardrobe Studio
- NPC styles no longer sold out when another mod adds the same items
- Items of other mods keep their own names

Restart needed: yes

### Bug Fixes

- **Shops**
  - Fixed NPC styles showing "Currently sold out" when another mod adds items with the same IDs (Wardrobe Studio)
  - Fixed items of other mods getting ExtendedShops names

## [1.2.0] - 2026-12-16

### Highlights

- **Converted styles per character:** Jason, Lucia and NPCs can wear the same style at once, each fitted to their own
  body
- **New website:** [imex6k.github.io/ExtendedShops](https://imex6k.github.io/ExtendedShops/)
- **New licence:** PolyForm Strict 1.0.0
- New look for the mod menu, its panels and messages
- 80 new grillz in bright colours
- Fingernails and toenails at the same time, with a camera on the feet in the Toenails tab

Restart needed: yes

### General

- Converted styles now exist once per character:
  - Before: a converted style had one fitted version. When Jason and Lucia (or an NPC) wore the same hairstyle, beard,
    brows or lashes, both got the same version, so it floated or sank on one of them.
  - Now: every body gets its own copy of the style, fitted to it. Jason, Lucia and NPCs can wear the same style at
    the same time and it sits right on each of them.
- The conversion runs once more after the update to make these copies
- New website with features, screenshots, install guide and release notes:
  [imex6k.github.io/ExtendedShops](https://imex6k.github.io/ExtendedShops/)
- From 1.2.0 the mod is under PolyForm Strict 1.0.0: free to play, source to read, no re-uploads or reuse (terms of
  use: `docs/TERMS.md`). Versions up to 1.1.2 were under GPL-3.0
- The log says why bought styles left the character's look and what put them back on
- After a crash, converted styles are switched off only if the game crashed while loading one; the message says what
  happened and how to switch them on again

### Shops

- Added 80 grillz: every grill design of the game in White, Gunmetal, Orange, Pink, Cyan, Lime, Red and Beige
- Remove Makeup at the barber only shows in a make-up tab while that tab has a make-up on, and only removes that one
- After Remove Makeup the tile shows the character without the make-up until you leave the tile
- Fingernails and toenails can be worn at the same time: buying one no longer takes off the other; the game's own nails
  only replace fingernails
- The nail salon's Toenails tab has a camera on the feet, so the toenail colours show while you pick them

### Mod Menu

- The mod menu, the first-start setup and the update window have a new look: logo at the top, titles in marker
  letters, slanted tabs and buttons, cards with cut corners
- The random look panel and the tattoo camera panel have the same new look
- The random look also changes the brows: a chance of its own in the style settings, and Brows under Randomizes
- The random look combines make-up as the barber sells it: lipstick, eyeshadow, eyeliner, blush, brow make-up,
  lashes and other make-up each have their own chance, and the style presets set them
- Messages are coloured by kind: pink for news, teal when something is finished, orange for a problem
- New picture on the mod's shop tiles and a new icon for the mod's row in the pause menu

### Updates and Setup

- The Setup checks GitHub for a newer Setup at the start and offers to update itself
- The Setup and the uninstaller have the look of the mod's page: its logo, titles and buttons
- When the Setup finds no saves, it asks for their folder (type it in or browse) and remembers it for the save backup

### Bug Fixes

- **General**
  - Fixed the automatic loading of the last save at game start failing with "couldn't load" now and then
  - Fixed a short stutter every few seconds while the other character wears mod styles
  - Fixed hitches after loading a save and while the random look rolls hairstyles
- **Shops**
  - Fixed stutter while browsing styles whose look is still loading
  - Fixed a short freeze when looking at a style that NPCs nearby also wear
  - Fixed the hair flickering at the first tile after tying it back or letting it down in the tattoo studio
  - Fixed Remove Makeup at the barber taking off the make-up of another tab (Lipstick, Eyeshadow, ...)
  - Fixed "Remove Makeup" staying in the corner on hairstyle and beard tiles
  - Fixed a style that was removed once and worn again later (such as a hair colour) missing from shop previews
  - Fixed a removed NPC make-up staying in the save
  - Fixed styles staying on when two remove tiles were used one right after the other
  - Fixed two NPC Grillz that were bought and marked worn but never showed on the character
  - Fixed NPCs in the street losing clothes or their head after a visit to the barber
  - Fixed shop previews showing an old hair colour or hairstyle after buying a new one
  - Fixed make-up removed with Remove Mod Make-up showing again on the next tile until the shop closed
  - Fixed the tied-back hair of the tattoo studio, or styles a remove tile preview took off, staying that way when the
    mod updated itself during a shop visit
- **Mod Menu**
  - Fixed the random look taking off the character's own eyebrows
  - Fixed the own eyebrows and lashes coming back only seconds after removing make-up in the mod window

## [1.1.2] - 2026-12-15

### Highlights

- Buying locked and NPC styles works next to mods that use the same game function
- Jason and Lucia keep their own eyebrows and lashes after removing make-up

Restart needed: no

### Bug Fixes

- **Shops**
  - Fixed purchases of locked styles and NPC styles failing, and the Remove tiles not working, when another mod was
    installed that hooks the same game function
  - Fixed Jason and Lucia losing their own eyebrows or lashes for good after a Remove tile in the make-up tabs
  - Fixed the hairstyle going off while looking at another Remove tile at the barber after Remove Mod Styles was
    bought once
- **General**
  - The warning about failed hooks now says what does not work

## [1.1.1] - 2026-12-15

### Highlights

- Smoother tab switching in shops

Restart needed: no

### Bug Fixes

- **Shops**
  - Fixed stutter when switching shop tabs after previewing many hairstyles

## [1.1.0] - 2026-12-15

### Highlights

- **New save system:** styles are saved and loaded like the game's own items
- **Compatible with other mods:** looks from other mods are no longer overridden
- **Better performance:** less stutter after start and load, in shop tabs and previews
- **Help sort styles:** sort NPC styles in the mod menu and send in your export
- **Optimized NPC styles:** about 860 new, 336 duplicates removed
- **Automatic updates** in game

Restart needed: yes

### General

- Bought styles are now stored in the save like the game's own items.
- The mod no longer puts its styles back when another mod or a shop changes your look.
- Less stutter after starting the game, loading a save and in shop tabs.
- Version numbers now follow [Semantic Versioning](https://semver.org).

### Shops

- Added about 860 NPC styles: beards, moustaches, beard and hair colours, make-ups, nails and tattoos.
- Removed 336 NPC styles that looked exactly like another style.
- NPC styles now have a tab per type: hair by length and style, make-up, nails, piercings, beards and colours.
- NPC make-ups can now be combined (lipstick, eyeshadow, eyeliner, blush and more).
- Remove Mod Styles at the barber now has one tile each for hair, beards and make-up.

### Mod Menu

- Added the Sort & check page: move NPC styles to the right tab, mark duplicates, export. Exports sent in become the default in the next update.
- Added the Status, Logs and Install pages.
- Added an Open mod folder button on the About page.
- Report a problem now packs all logs into one zip and opens the GitHub bug form.
- Fewer tabs, two columns, buttons at the top.

### Updates and Setup

- The mod checks for updates at game start and installs them while you play.
- The Setup backs up your saves and finds many more runners.
- The mod folder is sorted into subfolders at the first start. Nothing is lost.
- One log file per part of the mod, an error code for every warning and error, old log files removed.
- Crash reports show what the mod was doing.

### Bug Fixes

- **Controls**
  - Fixed R3 and L3 not working in game while the mod was running (Focus mode L3 + R3 works again).
- **Hair and beards**
  - Fixed Lucia's beards sitting too high, reaching into her neck or showing as a bar over the lip.
  - Fixed floating hair plates and hair strands in the face of the other character.
  - Fixed hair of the other character not sitting on the scalp, also right after buying it.
  - Fixed the braids of NPC Hairstyle 245 hanging in Jason's face.
  - Fixed Jason and Lucia getting the same fitted version of a style.
  - Fixed bald moments after starting the game, loading a save or long previews.
  - Fixed 447 NPC moustache colours missing at the barber.
- **Make-up and grillz**
  - Fixed brow and lash make-ups drawing a line across Jason's cheek.
  - Fixed grillz not sitting over the teeth. Three invisible NPC grillz now show.
- **Shops**
  - Fixed shops buying tiles on their own.
  - Fixed removing a style taking it out of every save instead of only the current one.
  - Fixed hairstyle previews freezing briefly or loading slowly.
  - Fixed hair and beard flickering between tattoo studio tiles.
  - Fixed a Remove Mod Styles preview leaving your hairstyle off without buying.
  - Fixed 26 NPC body tattoos (Alligator, Cherub) missing from every tab.
- **Stability**
  - Fixed crashes when a converted file is missing or after a game update.
  - Fixed conflicts with other look mods such as Modmee.
  - Fixed converted styles switching off after a normal game close.
  - Fixed a style bought just before closing the game being forgotten.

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

[Unreleased]: https://github.com/iMex6K/ExtendedShops/compare/v1.3.2...HEAD
[1.3.2]: https://github.com/iMex6K/ExtendedShops/compare/v1.3.1...v1.3.2
[1.3.1]: https://github.com/iMex6K/ExtendedShops/compare/v1.3.0...v1.3.1
[1.3.0]: https://github.com/iMex6K/ExtendedShops/compare/v1.2.1...v1.3.0
[1.2.1]: https://github.com/iMex6K/ExtendedShops/compare/v1.2.0...v1.2.1
[1.2.0]: https://github.com/iMex6K/ExtendedShops/compare/v1.1.2...v1.2.0
[1.1.2]: https://github.com/iMex6K/ExtendedShops/compare/v1.1.1...v1.1.2
[1.1.1]: https://github.com/iMex6K/ExtendedShops/compare/v1.1.0...v1.1.1
[1.1.0]: https://github.com/iMex6K/ExtendedShops/compare/v1.0.31...v1.1.0
[1.0.31]: https://github.com/iMex6K/ExtendedShops/compare/v1.0.22...v1.0.31
[1.0.22]: https://github.com/iMex6K/ExtendedShops/compare/v1.0.21...v1.0.22
[1.0.21]: https://github.com/iMex6K/ExtendedShops/compare/v1.0.20...v1.0.21
[1.0.20]: https://github.com/iMex6K/ExtendedShops/compare/v1.0.0...v1.0.20
[1.0.0]: https://github.com/iMex6K/ExtendedShops/releases/tag/v1.0.0
