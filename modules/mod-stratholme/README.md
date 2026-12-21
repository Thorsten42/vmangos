# mod-stratholme (local only, not for the core)

Stratholme's C++ lives here and nowhere else:
its files are gone from the core, with their lines in `src/scripts/CMakeLists.txt` and
`ScriptLoader.cpp`; the module registers their scripts under the names the world database gives.
After the second move map 329 has no C++ outside this module.

Taken from the core:

- `src/scripts/dungeons/stratholme/boss_atiesh.cpp`
- `src/scripts/dungeons/stratholme/boss_cannon_master_willey.cpp`
- `src/scripts/dungeons/stratholme/boss_magistrate_barthilas.cpp`
- `src/scripts/dungeons/stratholme/boss_maleki_the_pallid.cpp`
- `src/scripts/dungeons/stratholme/boss_nerubenkan.cpp`
- `src/scripts/dungeons/stratholme/boss_postmaster_malown.cpp`
- `src/scripts/dungeons/stratholme/boss_ramstein_the_gorger.cpp`
- `src/scripts/dungeons/stratholme/boss_timmy_the_cruel.cpp`
- `src/scripts/dungeons/stratholme/stratholme.cpp`
- `src/scripts/dungeons/stratholme/boss_dathrohan_balnazzar.cpp`

The second move took the last six files of the folder, by `git mv`, inside
`namespace mod_stratholme` (the header too, inside its include guard); the first move lines above stay as history:

- `src/scripts/dungeons/stratholme/boss_baroness_anastari.cpp`
- `src/scripts/dungeons/stratholme/boss_order_of_silver_hand.cpp`
- `src/scripts/dungeons/stratholme/boss_sc_attunement.cpp` (with `duplicate_dathrohan_balnazzar`, `npc_horsemen_spirit`; `npc_scarlet_spirit` was dropped, no row names it)
- `src/scripts/dungeons/stratholme/instance_stratholme.cpp` (the instance, map 329)
- `src/scripts/dungeons/stratholme/stratholme_aurius_phantoms.cpp` (`npc_Aurius`, `spell_haunting_phantoms`)
- `src/scripts/dungeons/stratholme/stratholme.h`

The module registers 24 script names (24 `Name =` lines, from 14 AddSC functions). `boss_order_of_silver_hand.cpp`
was never registered (the core's `ScriptLoader.cpp` had no line for its `AddSC_boss_order_of_silver_hand`, nor did the
loader here, and no row names `boss_silver_hand_bosses`); SH2 item 15 removed it.

## The switch

The world picks the mode when it starts, not a switch on a running world:

- **on** (`mod-stratholme.Enable = 1`, the default): its C++ runs, and the rows stay idle (the map's rows wait for the
  rows' store, condition 63 reversed);
- **off** (`mod-stratholme.Enable = 0`, `conf/mod-stratholme.conf`): nothing is registered, the names find no script, and
  the creatures run their `ai_name` rows.

The core's `module unload mod-stratholme` still removes the scripts on a running server, but an instance made before
keeps its C++ instance script until it is made again, so its rows keep waiting: it is no test of the rows mode.

## Module off

A new instance of map 329 gets a `GenericInstanceData` and the tier-2 rows (`sql/d6/stratholme_as_rows.sql`). Their deviations from the C++
are the numbered header of that file; the save layout loads both ways.

Split out of the core by script; the remaining files were moved by hand.

## Source

- Origin: Tortoise WoW core (modules/ folder), copied.
- Author as named in the file headers: Nolin (copyright line "2021-2022 Nolin").
- Files carrying these headers (1): `src/boss_sc_attunement.cpp`.
- The headers are kept exactly as found in the source. The files are distributed under GPL-2.0 as part of this derived work (see the NOTICE file in the repository root).
