# mod-easter-egg-loot (local only, not for the core)

The easter eggs' C++ lives here and nowhere else (EPIC10's AM2, B297): its file is gone from the
core, with its lines in `src/scripts/CMakeLists.txt` and `ScriptLoader.cpp`; the module registers
its two scripts under the names the world database gives (`item_easter_egg`, `npc_egg_hunter`).

Taken from the core:

- `src/scripts/miscellaneous/easter_egg_loot.cpp` -- the egg's use spell (the weighted loot roll)
  and the egg hunter's refund gossip.

The MCM core has no loot ledger, so the module keeps its own: the per-character table `playerEggLoot` and
`currentEggId` are loaded from `character_egg_loot` when the module registers its scripts, and the shop price
weights come from world `shop_items`. The core's hardcore-death refund from the ledger is not part of the MCM core.

## The switch

- **loaded**: its C++ runs, as before;
- **unloaded** (`module unload mod-easter-egg-loot` on a running server, or `mod-easter-egg-loot.Enable = 0`
  for the next start): the names find no script.

## Module off

The server without it: the egg item has no scripted loot roll, so no loot drops from an easter egg, and
the egg hunter NPC has no refund gossip. Eggs already looted stay in `character_egg_loot` and the
hardcore death refund still counts them; the core is untouched.
