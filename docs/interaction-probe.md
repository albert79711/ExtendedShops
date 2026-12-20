# Interaction probe (developer tool)

Research for opening a style shop without the press at the chair, and later for a shop or a stand of the mod's own.
The [shop open probe](shop-open-probe.md) showed that a barber or studio opens through an interaction option that the
shop's own script registers on its staff or chair entity (`_REGISTER_INTERACTION_GROUP`, `_ADD_INTERACTION_OPTION`
named `63364687`, `_REGISTER_INTERACTION_ON_TRIGGERED`); the engine calls the script back when the player holds the
key. This probe tries whether the mod can set that option off itself.

Only with `developer=1` (the wide trace's hooks must be on, which `[Developer] purchase_trace`, on by default with
it, does). Walk to a barber or studio so its script registers the option, then drop a file
`interaction_probe.request` beside `ExtendedShops.ini`. Its first word picks what is tried, `grant`, `hold`, `group`
or `all` (the default: all three in turn, 4 s each); a second word may name an option id in hex. Within a second the
file is read and deleted, and `logs\shop.log` gets Debug lines:

```
dev: interaction probe: seen group 1640A name 40D33625 on entity 2F01 at 1.8 m
dev: interaction probe: seen option 3950D name 63364687 in group 1640A, ready 1, disabled 0, active 0, completed 0
dev: interaction probe: trying all on option 3950D (name 63364687, group 1640A, entity 2F01 at 1.8 m)
dev: interaction probe: _GRANT_INTERACTION(3950D) called
dev: interaction probe: option 3950D: ready 1, disabled 0, active 0, completed 0
dev: interaction probe: _HOLD_INTERACTION(3950D) called
...
dev: interaction probe: the shop's menu is open: it opened without the press
```

or `over: the shop's menu did not open`. When the menu opens, the wide trace's black box of the last 15 s is written
as well (title "shop open black box"). `_HOLD_INTERACTION` is cleared with `_HOLD_INTERACTION_CLEAR` after its 4 s.
Try once right at the chair and once from a few metres away. Removed once answered; what it shows goes into
`docs/notes/shops.md`.
