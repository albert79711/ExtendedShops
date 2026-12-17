# Skin probe (developer research)

Only with `developer=1`. The question: does an NPC's skin (freckles, moles, marks) come with its head kit while the
lead keeps their own face shape? A head kit (category `378AD10C`) holds the shared base head; the face's shape comes
from the ped's body controls, which the head kit sets when it goes on (docs/notes/dressing.md).

## Start

A file `skin_probe.request` beside the ini:

```
seconds 12
1A2B3C4D
5E6F7A8B
```

- Head kits in hex, one after the other. With none, every head kit in the kit store drawn on the lead's base head
  (the leads' own heads left out).
- `seconds N` (3 to 600, default 12): how long each head is worn.
- It starts once no shop menu (tattoo studio included) was open for 10 s; `skin_probe_stop.request` ends it early, and so does opening a shop menu.

Each head goes on through a copy of the look (the worn head taken out; the ped is checked for it for up to 4 s), a notice says `Skin probe n/N: head ...`.
Once the controls stood still for a second, the controls the head changed are written back to the lead's own values
and written again whenever the game puts the head's values back. At the end the look from before goes back on.
A hot reload in the middle hands the heads over; the next copy puts the own head back.

While it runs, the face sets (`fit/face_sets.cpp`) and the look swap dressing leave the head alone.

## Log

Lines `dev: skin probe: ...` in the styles log: per head how many controls differ from the own face, how many bones
stand over 1 mm off the own face before and 1.5 s after the write, and how often the values had to be written again.
