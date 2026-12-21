# mod-scarlet-citadel (local only, not for the core)

Scarlet Citadel's C++ lives here and nowhere else:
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
- The second move, `git mv` into the namespace `mod_scarlet_citadel` (the header too, because class
  `instance_scarlet_citadel` has eight members defined out of class in `instance_scarlet_citadel.cpp`), four files:
  `scarlet_citadel.h`, `instance_scarlet_citadel.cpp` (the instance), `boss_ardaeus.cpp` and `boss_ardaeus.hpp` (Grand
  Sorcerer Ardaeus, his sun and the 11 echoes, 13 script names). The loader calls `AddSC_boss_ardaeus` and
  `AddSC_instance_scarlet_citadel` after the five of the first move; the module registers 29 script names in all (15 before).

## The switch

- **loaded**: its C++ runs, as before;
- **unloaded** (`module unload mod-scarlet-citadel` on a running server, or `mod-scarlet-citadel.Enable = 0` for the next
  start): the names find no script, and the core gives the creatures their `ai_name`.

## Module off

With the module unloaded the map (45) has no instance script; the core gives it a `GenericInstanceData` and the bosses
run the rows. The doors, `IsEncounterInProgress` and Ardaeus's unattackable state are lost with the C++ (Ardaeus
becomes attackable and killable); the save layout is compatible both ways.

Split out of the core by script; the remaining files were moved by hand.

## Source

- Origin: Tortoise WoW core (modules/ folder), copied.
- Author as named in the file headers: Nolin (copyright line "2021-2022 Nolin").
- Files carrying these headers (14): `src/boss_abbendis.cpp`, `src/boss_abbendis.hpp`, `src/boss_ardaeus.cpp`, `src/boss_ardaeus.hpp`, `src/boss_daelus.cpp`, `src/boss_daelus.hpp`, `src/boss_mariella.cpp`, `src/boss_mariella.hpp`, `src/instance_scarlet_citadel.cpp`, `src/scarlet_citadel.h`, `src/trashbosses_scarlet_citadel.cpp`, `src/trashbosses_scarlet_citadel.hpp`, `src/trashmobs_scarlet_citadel.cpp`, `src/trashmobs_scarlet_citadel.hpp`.
- The headers are kept exactly as found in the source. The files are distributed under GPL-2.0 as part of this derived work (see the NOTICE file in the repository root).
