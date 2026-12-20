# Make-up mark probe (developer)

`[Developer] makeup_mark_probe` (only with `developer=1`) shows which kept make-up the game marks worn in the
inventory when the mod dresses the player. The inventory has one worn mark for all make-ups, and that mark is the
tick on the make-up tiles.

| Value | Effect |
|---|---|
| 0 | Off (default). The newest NPC make-up goes into the look last with its worn mark taken off first (the game marks the last make-up that was not marked yet); after the dressing it is marked worn again if it lost the mark. |
| 1 | The newest NPC make-up goes into the look last; no mark is taken off or set. |
| 2 | The newest NPC make-up goes into the look first; no mark is taken off or set. |

Read `logs\styles.log`: `dev: dressing step: styles (...)` gives the order, the next
`kept styles of model ... (style:count, w = worn there)` line the make-up marked `w`.
