# Look-as probe (developer tool)

Research for "play as another character": can Jason's or Lucia's own ped take another character's face, body shape
and size while it stays the lead (character, weapons, wheel, saves)? Runs only with `developer=1`. Code:
`src/styles/kept_styles_look_as.cpp`.

1. `look_as.request` beside the ini, a line `model <hex>` (the character's 64-bit model hash): the character is
   spawned 2.5 m in front of the player (with the word `hidden`: not drawn, held 5 m under the player); after 4 s
   `dev\look_as.txt` holds both peds' kits (with category), body controls and bones (in the ped's space).
   `logs\styles.log`: `dev: look as: ...` with how far the skeletons differ. A second later
   `dev\look_as_fields.txt` lists every field of the ped object (and of the blocks its pointers lead to) that stays
   the same in each ped over that second but differs between the lead and the character, the size factor of both
   (+0x5C / +0x6C, the place Modmee showed) and the places holding each ped's size value. Code: `src/dev/ped_fields.cpp`.
   With `size F` in `look_as.request` the character's model data (ped+0x20 -> +0x1CC) gets the size F after the
   first reading and the character is spawned once more: the second reading's size factor shows whether a new ped
   takes its size from its model data. The old value goes back at the stop.
   `look_as_size.request` then gives each such place on the lead 1.15 x its value for half a second and logs whether
   the size factor followed (the place the game takes the size from) and whether the game wrote the place back.
   With the word `deep` it first searches two pointers away from the lead (ped -> block -> block, about 2 ms a tick)
   for places holding its size (or size minus one) and tests those instead.
   `look_as_size_hold.request` (`factor F`, default 1.06; `seconds S`, default 60; `direct`) then holds that size on
   the lead for a walk test: the found places get F x their value (written again if the game puts them back); with
   `direct`, or when no place was found, the ped's own size fields are written every tick; `once` writes them once and only watches whether the
   game puts them back (the log counts the writes); `source` writes the size once to the ped's fields and to
   the place the game sets it anew from (ped+0x38 -> +0x6C / +0x7C) and then only watches; `place <hex> <hex>` adds
   a place to hold by hand (offset in the ped, offset in the block its pointer leads to). At the end, a stop or a
   reload the old values go back.
2. `look_as_apply.request`: `kits <hex> ...` puts these kits of the character on the lead (the lead's kit of the same
   category comes out), `controls` writes all the character's body controls to the lead and keeps them so,
   `seconds N` (default 20) how long. Every 5 s a line compares the lead's bones with the character's. Several
   apply requests in a row are fine.
3. `look_as_stop.request`: the lead's look from before goes back on and the character is deleted.

A character switch or a load ends the probe without putting the look back.

`look_as_links.request` (any time, no character needed): which of the last 32 looks the game built belong to the
lead's ped. The ped object and the blocks its pointers lead to are searched for a look's address, and each look for the
ped's address or one of those blocks, and each look's kit list is compared with the kits the ped wears (`look links:`
lines; 2026-12-18: no pointer links, the lead's look lists 40 of its 42 kits). For the clothing copies of a big-body character: they may
go only into the lead's look, not into those of NPCs with the lead's body.

`look_as_body.request`: `fit fb1` (or `mb1`) fits the garments the lead wears to that body in the background
(esconvert `--reskin-list`, a busy notice; the copies go to `converter\converted\body\` and are listed in
`body_copies.txt` there); `kit <hex> fb1` lets every look that lists that kit (the character's head kit on the lead) draw
them from its next build, `off` ends that.

`look_as_body.request` with `held <item> ...` says which of the named catalog items (clothes, hex hashes) the
lead's inventory holds and wears; `wear <item> ...` also asks the game to put the held ones on (other garments to
fit, without the wardrobe).

Body zones in big-body looks: `show <layer hex> ...` (`show` alone ends it) lets no garment hide those layers (the
body layer is `B4D9D470`); `zones <n> ...` hides zones n of the body under every garment that hides some of it,
`zones -<n> ...` lets no garment hide zone n (zone 0 cannot be named so); `zones` alone ends both. Each part's body
zones, as the garment has them and as drawn on the big body, are in fit.log ("dev: copies: part model ... hides
zones"), once per list. The lead's garments are drawn by the map of the lead's zones onto the big body (the line
`zones fb1 ...` in `body_copies.txt`, from esconvert).

## Handing a character to the feature

`look_as_keep.request` with the character's name in it (state Dumped, the character spawned with `hidden`): the
feature (`styles/kept_styles_play_as.cpp`) reads the character's face and body kits, body controls and height, keeps
them in `data\play_as.txt` and puts them on with the mod's next dressing; the probe ends and deletes its character.
From then on the look comes back at every dressing of the mod (load, character switch). `look_as_leave.request`
gives the lead its own face and body back.

Who a lead plays as belongs to the save: the mod keeps the character's model per lead in VISE's save data (blob
`ExtendedShops.play_as`, VISE 0.5.2 or newer; on an older VISE a pick is refused with a message), which goes into the
next save made. A save loaded later plays each lead as it says; a save without the blob plays them as themselves.
`data\play_as.txt` keeps what the mod learnt of every character played (kits, controls, the lead's own kits), so a
save can name any of them. The game's stored outfit of the lead (what the save keeps of the look) gets the game's
kits in place of the mod's own kits (`fit/copies_hooks.cpp`, "looks copied into an outfit collection"), so a save
made while playing as someone loads with the lead's own face, body and clothes without the mod.

The feature rests while Modmee or Protagonist Swap is loaded (`protagonist-swap.dll`, or a `winmm.dll` with
`protagonist-swap.ini` beside it); the PLAY AS page names the mod. On a test machine with Modmee,
`[Developer] play_as_beside_modmee=1` (with `developer=1`) lets it work all the same. Beside Protagonist Swap it always
rests: both changed the clothes shop's preview look at once and the game crashed (2026-12-19).

## The PLAY AS page (before the release)

`[Developer] play_as_page=1` shows the PLAY AS page in the mod menu (after Start; read at game start or hot reload,
works without `developer=1`). It lists the played lead first, then the characters of the lead's body (met ones by
name, the others as "? ? ?"; a Search row filters the met ones: typed letters on the keyboard, first letters
with left / right on a controller), and on the right what changes, with the switch `play_as_body`. Picking a character
closes the menu; once no dressing, shop menu or test ped is busy, `styles/kept_styles_play_as_pick.cpp` spawns that
character hidden under the lead, reads its look 4 s later (up to four tries, 2 s apart) through the same
`play_as_keep` as `look_as_keep.request`, and deletes it. The lead's own row gives the lead its own face and body
back. The page stays hidden until the feature is released.
