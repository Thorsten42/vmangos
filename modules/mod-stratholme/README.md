# mod-stratholme (local only, not for the core)

Stratholme's C++ lives here and nowhere else (EPIC10's AM1, `handoff/manager-091`, then AM2):
its files are gone from the core, with their lines in `src/scripts/CMakeLists.txt` and
`ScriptLoader.cpp`; the module registers their scripts under the names the world database gives.
After AM2 map 329 has no C++ outside this module.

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

AM2 (1181dev, base commit `23401f60`) took the last six files of the folder, by `git mv`, inside
`namespace mod_stratholme` (the header too, inside its include guard); the AM1 lines above stay as history:

- `src/scripts/dungeons/stratholme/boss_baroness_anastari.cpp`
- `src/scripts/dungeons/stratholme/boss_order_of_silver_hand.cpp`
- `src/scripts/dungeons/stratholme/boss_sc_attunement.cpp` (with `duplicate_dathrohan_balnazzar`, `npc_horsemen_spirit`; B234 dropped `npc_scarlet_spirit`, no row names it)
- `src/scripts/dungeons/stratholme/instance_stratholme.cpp` (the instance, map 329)
- `src/scripts/dungeons/stratholme/stratholme_aurius_phantoms.cpp` (`npc_Aurius`, `spell_haunting_phantoms`)
- `src/scripts/dungeons/stratholme/stratholme.h`

The module registers 26 script names (27 `Name =` lines). `boss_order_of_silver_hand.cpp` is never registered:
the core's `ScriptLoader.cpp` had no line for its `AddSC_boss_order_of_silver_hand`, and the loader here has none
either, so its `boss_silver_hand_bosses` is dead, as it was in the core.

## The switch

- **loaded**: its C++ runs, as before;
- **unloaded** (`module unload mod-stratholme` on a running server, or `mod-stratholme.Enable = 0` for the next
  start): the names find no script, and the core gives the creatures their `ai_name`.

## Module off

With the module unloaded map 329 gets a `GenericInstanceData` (64 slots, no hooks) and the rows (A22 and the older
world rows). Lost with the C++: the ziggurat doors, the crystals' count and the slaughterhouse portcullises,
Ramstein's summon and everything after him (the Baron's gate and selectability), the Baron run with Ysida and
quest 8945, Postmaster Malown, the rat traps, the Unforgiven, Aurius's quest 5125, the Haunting Phantoms ticks,
Anastari's possession, and the Scarlet Citadel attunement chest. The save layout loads both ways. The full list,
covered and not covered, is `docs/am2-stratholme-module-move-spec.md` ("What module off means for the map") and
`docs/am2-stratholme-module-off-findings.md` in the trt repo.

Made by trt's `scripts/am1_modules.py` (AM1); the AM2 move was by hand, from `docs/am2-stratholme-module-move-spec.md`.
