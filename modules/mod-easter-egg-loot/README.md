# mod-easter-egg-loot (local only, not for the core)

The easter eggs' C++ lives here and nowhere else (EPIC10's AM2, B297): its file is gone from the
core, with its lines in `src/scripts/CMakeLists.txt` and `ScriptLoader.cpp`; the module registers
its two scripts under the names the world database gives (`item_easter_egg`, `npc_egg_hunter`).

Taken from the core:

- `src/scripts/miscellaneous/easter_egg_loot.cpp` -- the egg's use spell (the weighted loot roll)
  and the egg hunter's refund gossip.

What stays in the core, on purpose: the per-character loot table `playerEggLoot`, `currentEggId`
and `LoadPlayerEggLoot()` (declared in `Player.h`, defined in `World.cpp`). The core loads them at
start and `Player.cpp` refunds from them when a hardcore character dies, and a core cannot link to a
module. The module's scripts fill and read the same table through the core's exports.

## The switch

- **loaded**: its C++ runs, as before;
- **unloaded** (`module unload mod-easter-egg-loot` on a running server, or `mod-easter-egg-loot.Enable = 0`
  for the next start): the names find no script.

## Module off

The server without it: the egg item has no scripted loot roll, so no loot drops from an easter egg, and
the egg hunter NPC has no refund gossip. Eggs already looted stay in `character_egg_loot` and the
hardcore death refund still counts them; the core is untouched.
