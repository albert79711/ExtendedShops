# Inventory test (developer)

Only with `developer=1`. An empty file `inventory_test.request` beside the ini starts it while the player stands
outside a shop menu. Kit keys in the file (hex, separated by spaces or lines) name the character's own mod styles
to put back at the end; without them the mod's list at the start counts. It answers whether the mod's systems can put a bought NPC style on, keep it in the save's
inventory and take it off again, for every kind of style.

1. One NPC style of each kind the character does not own (hair, beard, brows, make-up, nails, tattoo, grill,
   piercing) is bought the way a kept random look is: onto the mod's list, booked into the inventory, dressed.
2. From 15 s on, every 5 s, each style is checked: inventory count, worn mark, on the player, on the mod's list.
   The results are written once all are right, or after a minute.
3. Every remove tile of the shops is used, as if bought, one every 4 s. From 10 s on the styles are checked again (count 0, not on
   the player, not on the list), written once all are right or after 40 s.
4. The character's own mod styles the tiles took along are bought back; 20 s later the log says how many of those
   the player wore before are on again.

Log lines (`styles.log`): `inventory test: ...`, the last one `inventory test: done, <n> checks OK, <m> WRONG`.
Do not save during the test: the test styles are bought for real until step 3.
