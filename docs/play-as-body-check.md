# Play-as body check (developer tool)

Does a lead that plays as a character really get the body that character has in the game? Runs only with
`developer=1`. Code: `src/styles/kept_styles_body_check.cpp`, the comparison in `src/styles/body_compare.hpp` (with a
unit test).

Drop `play_as_body.request` beside `ExtendedShops.ini` while in the world, no shop menu open; it is read and deleted.
It holds one of these:

- `all` (or nothing): every character of the played lead's body on the PLAY AS page, about 15 to 20 s each
- `some 25`: 25 of them, spread over the list
- 64-bit model hashes, e.g. `95FDE9269319160E`

Each character is picked the way the page does it. When the look is on and has been quiet for 3 s, three new hidden
peds of the character are made (peds of one character differ among themselves, by their clothes for example) and the
lead is compared with each four times, 0.7 s apart; only what is off against all of them counts, and what differs only for a moment (breathing,
blinking) does not count. `dev\play_as_body.txt` and `logs\styles.log` (`dev: body check:`) get one line each:

```
SAME | Cal | 0123456789ABCDEF | 208 controls compared, 0 off, 4 off against one ped alone, 0 left from the lead; height +0.0000; body parts: all drawn
```

- `off`: body controls (the shape of face and body) more than 0.05 away from the character's, up to 40, each
  with the lead's value, the one read from the character at the pick and its ped's now (`none`: no such control. A `none` for the
  lead with the learnt value equal to the character's was nearly all that was left on 2026-12-23: the lead's look lists only
  the controls of the parts it wears, so most likely the character's clothes bring them); `off against one ped alone`: the count
  before the other peds were looked at; `left from the lead`: controls only the lead's own body has (told, not counted as a fault)
- `height`: the lead's height factor minus the character's; more than 0.003 counts
- `body parts`: head, eyes, torso and legs of the character that the lead's look does not draw
- `NOT READ`: the pick was not taken, the look did not come, or a ped could not be read: nothing is known

It compares the game's numbers, not the picture on screen: look at a few characters yourself as well. At the end the
lead plays as whoever it played before. Do not save the game while it runs. A character switch ends it.
