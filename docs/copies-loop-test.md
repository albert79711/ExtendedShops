# Per-character copies: the loop test (developer)

Only with `developer=1`. A file `copies_loop.request` beside the ini starts it:

```
8 10
hair A0803A27 513687E8
beard 7B5B5658
brows 00B91C72
```

The first line is the seconds per round (up to 600) and the number of rounds; every other line a kind (any word, for the log)
and its kits (hex). Before the first round four NPCs (female and male in turn) appear in a half circle in front of the player (they
stand still: their reactions are switched off), and the other character is put beside the player (`dev/test_peds.cpp`). Round r puts the r-th kit of every line (from the start again when a line is shorter) on the
player, the other character and those NPCs (NPCs nearby when spawning failed), one after another through a copy of their look. After
the seconds of the round the log (`styles` area) says per ped which kits are worn:
`copies loop: round 3 of 10: Lucia (model 3F959856): hair A0803A27 on; beard 7B5B5658 on;`. At the end both
characters get the look they had before; the spawned NPCs are deleted.

Whether each body draws its own version is seen in game; the copies' own counts are the Debug line
`copies: kits swapped in looks ...` every 10 s.
