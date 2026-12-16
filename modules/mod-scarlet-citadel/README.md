# mod-scarlet-citadel (local only, not for the core)

Scarlet Citadel's C++ lives here and nowhere else (EPIC10's AM1, `handoff/manager-091`, then AM2 for the rest):
its files are gone from the core, with their lines in `src/scripts/CMakeLists.txt` and
`ScriptLoader.cpp` (the whole Scarlet Citadel folder under `src/scripts/dungeons` left the core, so the module holds
the whole of map 45's C++); the module registers their scripts under the names the world database gives.

Taken from the core:

- `src/scripts/dungeons/scarlet_citadel/boss_abbendis.cpp`
- `src/scripts/dungeons/scarlet_citadel/boss_abbendis.hpp`
- `src/scripts/dungeons/scarlet_citadel/trashmobs_scarlet_citadel.cpp`
- `src/scripts/dungeons/scarlet_citadel/trashmobs_scarlet_citadel.hpp`
- `src/scripts/dungeons/scarlet_citadel/trashbosses_scarlet_citadel.cpp`
- `src/scripts/dungeons/scarlet_citadel/trashbosses_scarlet_citadel.hpp`
- `src/scripts/dungeons/scarlet_citadel/boss_daelus.cpp`
- `src/scripts/dungeons/scarlet_citadel/boss_daelus.hpp`
- `src/scripts/dungeons/scarlet_citadel/boss_mariella.cpp`
- `src/scripts/dungeons/scarlet_citadel/boss_mariella.hpp`
- AM2, `git mv` from 1181dev `2e58020c` into the namespace `mod_scarlet_citadel` (the header too, because class
  `instance_scarlet_citadel` has eight members defined out of class in `instance_scarlet_citadel.cpp`), four files:
  `scarlet_citadel.h`, `instance_scarlet_citadel.cpp` (the instance), `boss_ardaeus.cpp` and `boss_ardaeus.hpp` (Grand
  Sorcerer Ardaeus, his sun and the 11 echoes, 13 script names). The loader calls `AddSC_boss_ardaeus` and
  `AddSC_instance_scarlet_citadel` after the five AM1 ones; the module registers 29 script names in all (15 before).

## The switch

- **loaded**: its C++ runs, as before;
- **unloaded** (`module unload mod-scarlet-citadel` on a running server, or `mod-scarlet-citadel.Enable = 0` for the next
  start): the names find no script, and the core gives the creatures their `ai_name`.

## Module off

With the module unloaded the map (45) has no instance script; the core gives it a `GenericInstanceData` and the bosses
run the A21 rows. The doors, `IsEncounterInProgress` and Ardaeus's unattackable state are lost with the C++ (Ardaeus
becomes attackable and killable); the save layout is compatible both ways. The full list, covered and not covered, is
`docs/am2-sc-module-move-spec.md` ("What module off means for the map") and `docs/am2-sc-module-off-findings.md` in
the trt repo.

Made by trt's `scripts/am1_modules.py` (AM1); the AM2 move was by hand, from `docs/am2-sc-module-move-spec.md`.
