# Make-up mark probe (developer)

`[Developer] makeup_mark_probe` (only with `developer=1`) shows which kept make-up the game marks worn in the
inventory when the mod dresses the player. The inventory has one worn mark for all make-ups, and that mark is the
tick on the make-up tiles.

| Value | Effect |
|---|---|
| 0 | Off (default). After each own dressing the newest NPC make-up is marked worn again. |
| 1 | The newest NPC make-up goes into the look last; nothing is marked afterwards. |
| 2 | The newest NPC make-up goes into the look first; nothing is marked afterwards. |

Read `logs\styles.log`: `dev: dressing step: styles (...)` gives the order, the next
`kept styles of model ... (style:count, w = worn there)` line the make-up marked `w`.
