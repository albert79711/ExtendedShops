# Shop list coverage (developer tool)

Not for players and not part of any release: it only runs with `developer=1` in `ExtendedShops.ini`. It answers
two questions: does every NPC style the mod knows stand in a shop list, and is a list the same every time the shop
is opened.

## How to use it
Open the shops and tabs you want checked (barbers, both tattoo studios, the nail salon; every NPC tab). A few
seconds after the last list was put together, `shop_coverage.txt` beside the ini is written anew; the first write
of a session moves the last session's file to `shop_coverage.previous.txt`. It holds:

- per kind (NPC Beard, NPC Beard Color, NPC Tattoo (body) ...): how many styles the mod knows, how many a list held
  this session, how many none held, and how many are in the game's kit store at that moment;
- per list (shop key, node key): how many NPC styles it held the first and the last time, the fewest, the most and
  how often it was put together. `NOT THE SAME EVERY TIME` marks a list whose number changed;
- every style no list held, with the reason: an ini switch (`npc_brows=0`, `npc_body_tattoos=0`), no list of its
  kind opened yet, or "lists of its kind were opened, none held it" (a real gap: tell the thread that keeps the shop
  lists).

A hairstyle counts as listed when its own tile or the tile of its 3D-model group was in a list.

## Where it lives
`src/shop/list_coverage.cpp`; the lists report to it through `report_listed_styles` in
`src/shop/native_hooks_lists.cpp` (normal lists, the hair group nodes and the mod's own NPC tabs).
