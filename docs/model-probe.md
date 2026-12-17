# Model probe (developer tool)

ExtendedShops fits its styles to Jason's and Lucia's own heads. Mods that swap the player can change that in three
ways, and the mod has to learn which one it meets before it can fit its styles to another head or body:

1. **The same lead model with another look**: Protagonist Swap's default mode, Menyoo "Wear", or a mod that only
   changes Jason's or Lucia's face. The model is still Jason's or Lucia's; another head part is worn.
2. **Another model that plays a lead's character**: Protagonist Swap "Body: theirs". The model and skeleton are the
   other character's, the played character (and its inventory) is still Jason or Lucia.
3. **A whole other ped**: Menyoo "Become". Another model, and the game may not name a lead at all.

The probe runs only with `developer=1`, reads and never changes anything. Code: `src/dev/model_probe.cpp`; the
central body check it prepares is `src/game/played_body.hpp`.

## What it writes

Once a second it reads the player ped, its model, `PED::IS_PED_HUMAN` / `PED::IS_PED_MALE`, the played and the
partner character (`PLAYER::_GET_PLAYER_CHARACTER_HASH`, `_GET_PARTNER_PLAYER_CHARACTER_HASH`), whether a style shop
is open, and the kits and loose parts the ped wears. When one of them changed, a block goes to
`plugins\ExtendedShops\dev\model_probe.txt` and one line to `logs\dev.log` (`dev: model probe: ...`). At most 300
blocks a session.

```
== 07:31:12  other kits
ped 0000...:0000...  model 3F959856 (Lucia)  human 1 male 0  shop closed
character D058819F (Lucia)  partner 072B3FF4 (Jason)
stored outfit: collection ... character ... outfit ...
kind: a lead's own model (a look or head swap shows in the kits below)
body controls 184 (hash=value, * changed since the last block, + new):
  0A1B2C3D=0.250 ...
kits 31 (+ came since the last block, - went, = stayed):
  + kit 1A2B3C4D category 5E6F7A8B models 0123456789ABCDEF ...
  - kit ...
loose parts 4: 11223344 55667788+
```

- `kind` sorts the reading into the three swaps above by whether model and played character name the same lead.
- `+` / `-` are the kits that came and went since the last block: after a look swap they are the swapped head, hair
  and body parts. `models` are the kit's part models (hashes of the files), the converter's starting point for a
  new head.

## A test round

1. `developer=1` in the ini, the swap mod installed.
2. Load a save as Jason and as Lucia without a swap (the reference blocks).
3. For each swap mode: swap, wait two seconds, open a barber and a tattoo studio, leave, swap back.
4. Send `dev\model_probe.txt` and `logs\dev.log`.

## Head files and face morphs

A mod that changes only Jason's or Lucia's face can replace the head's file under the game's own name. The kits then
show the same hashes as without it, so once a session the probe also walks the game's folder (six levels, at most
200,000 entries, a few hundred a tick) and lists every loose file whose name holds `head`, `face`, `player_story`,
`player_zero` or `player_one`, with its size, in a block `== loose files of the game folder ...`. The converter will
read a head from such a file and key its results by the file's content, not its name.

Shop and shader files named `*interface*` are left out. The walk covers the runner's folder and, where the game's
image is a module of its own, the game's folder.

## Body controls

A story character's face on the lead's head is not another head file: the head kit keeps the shared base head
(`head_fr1_base_000_m_full` for Lucia and the women, its `mr1` twin for Jason) and the face comes from other skin
and face parts plus the ped's body controls, shape values keyed by hash (about 150 to 190 a ped). Every block lists
them (`body controls N (hash=value ...)`, `*` changed, `+` new) and a clear change of one of them is a reason for a
block (`other body controls`). The game sets a few of them anew every frame, so changes under 0.01 do not count.
`body controls: not found` means the ped, its body or the code at the looked-up address was not found (another game
build). How they are found: `ped_body_controls` in `src/game/game_calls.cpp`.

The controls move the face's bones. On the first reading and whenever the controls change, the probe also writes the
skeleton to `dev\model_probe_bones.txt`: on the first reading every bone, later only the bones that stand away from
their file's rest values (rotation, position and size, rest | now). That difference is the played face's shape, the
converter's input for a face other than the lead's own; an animation (breathing, blinking) adds small changes. The
pose list is several skeleton pieces one after another (body first, then pieces such as hair or clothes); each bone
is named by its name hash from its piece. With another face from a look mod about 200 bone sizes change; back on the
lead's own face they are exactly as before.

Once the body controls stay the same for a second after a change (a face mod takes about a second to set a face),
the probe writes the settled face to `dev\played_face.txt` (the latest) and `dev\played_face_<head kit>.txt` (one
per head): every bone of the body piece by name hash, with its rotation, position and size in the ped's space. That
is the input the converter will deform the shared base head with.
