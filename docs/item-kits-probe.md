# Item kits probe (developer tool)

Some game shop items put on a kit that the mod also lists as an NPC style: Pencil Mustache `013D77F8` puts on
`9CE0FB76` ("NPC Beard 196"). The shops then offered the same look twice. The shops leave such an NPC style out
(`game_item_of_kit`, `src/shop/style_copies.cpp`); the probe finds every such pair for that table.

Only with `developer=1`. Drop an empty file `item_kits.request` beside `ExtendedShops.ini` while in the world; within
two seconds it is read and deleted, and the dev log gets one line per pair and a summary:

```
dev: item kits: game item 013D77F8 puts on NPC style 9CE0FB76
dev: item kits: 1300 shop items asked, 3 put on an NPC style
```

The walk asks eight shop items per tick. Removed once the table is complete.
