# Shop trigger probe (developer tool)

Research for opening a shop without the press and without walking there, and later for a shop or a stand of the
mod's own. The [shop open probe](shop-open-probe.md) showed that a shop opens when the engine calls the shop script's
delegate, registered on an interaction option (`_REGISTER_INTERACTION_ON_TRIGGERED`); calling `_GRANT_INTERACTION`,
`_HOLD_INTERACTION` or `_GRANT_INTERACTION_GROUP` on that option does not set it off. This probe looks for the code that
does, and for how the game starts a shop's own script when the player comes near (a location instance begun by GUID).

Only with `developer=1` (the wide trace's hooks must be on, which `[Developer] purchase_trace`, on by default with
it, does). Drop an empty file `shop_trigger_probe.request` beside `ExtendedShops.ini` while away from the shop; it is
read within a second and arms the probe for 15 minutes. Then walk into a shop and open it with the key as usual.
`logs\shop.log` gets Debug lines, at most 12 per native and arming:

```
dev: shop trigger probe: armed for 15 minutes (...)
dev: shop trigger probe: SCRIPT::_TRY_BEGIN_SCRIPT_INSTANCE_FOR_GUID(466816F79A19103F, ...) -> 8, stack +4A965A0 +..., arg 2 points to ..., arg 3 points to ...
dev: shop trigger probe: PLAYER::_REGISTER_INTERACTION_ON_TRIGGERED(200009F0A, 283E83B50) -> 0, stack ..., arg 1 points to ...
dev: shop trigger probe: PLAYER::_INHIBIT_INTERACTION_GROUP(...) -> 0, stack +... +...
```

The stack lists return addresses as offsets in the game image (`+RVA`), other modules as plain addresses. The
stack at `_INHIBIT_INTERACTION_GROUP`, `_ANNOUNCE_ACTIVITY_START` and `_ON_SHOP_MENU_TOGGLED` shows the path from the
key through the interaction system into the script; the 64 bytes behind pointer arguments show the delegate and the
location instance's data. Removed once answered; what it shows goes into `docs/notes/shops.md`.
