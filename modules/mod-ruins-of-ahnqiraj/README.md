# mod-ruins-of-ahnqiraj (local only, not for the core)

Ruins Of Ahnqiraj's C++ lives here and nowhere else (EPIC10's AM1, `handoff/manager-091`, then AM2 for the rest):
its files are gone from the core, with their lines in `src/scripts/CMakeLists.txt` and
`ScriptLoader.cpp` (the whole Ruins of Ahn'Qiraj folder under `src/scripts/dungeons` left the core, so the module holds
the whole of map 509's C++); the module registers their scripts under the names the world database gives.

Taken from the core:

- `src/scripts/dungeons/ruins_of_ahnqiraj/boss_kurinnaxx.cpp`
- `src/scripts/dungeons/ruins_of_ahnqiraj/boss_moam.cpp`
- `src/scripts/dungeons/ruins_of_ahnqiraj/ruins_of_ahnqiraj_trash.cpp`
- `src/scripts/dungeons/ruins_of_ahnqiraj/ruins_of_ahnqiraj_guardian_tornado.cpp`
- AM2, `git mv` from 1181dev `23df7444` into the namespace `mod_ruins_of_ahnqiraj` (the header too, because class
  `instance_ruins_of_ahnqiraj` has 19 members defined out of class in `instance_ruins_of_ahnqiraj.cpp`), seven files:
  `ruins_of_ahnqiraj.h`, `instance_ruins_of_ahnqiraj.cpp` (the instance), `boss_ayamiss.cpp`, `boss_buru.cpp`,
  `boss_ossirian.cpp` (with his crystal), `ruins_of_ahnqiraj.cpp` (the Flesh Hunter and the spell scripts
  `spell_aq20_drain_mana` and `spell_rajaxx_thundercrash`) and `npc_sandstalker.cpp`. The loader calls
  `AddSC_boss_ayamiss`, `AddSC_boss_buru`, `AddSC_boss_ossirian`, `AddSC_ruins_of_ahnqiraj` and
  `AddSC_instance_ruins_of_ahnqiraj` after the four AM1 ones; the module registers 23 script names in all (13 before).
  `npc_sandstalker.cpp` is never registered: its `AddSC_npc_sandstalker` has been declared and called nowhere since
  818b3861 (the core never called it either), so it moves as dead code and the loader neither declares nor calls it.

## The switch

- **loaded**: its C++ runs, as before;
- **unloaded** (`module unload mod-ruins-of-ahnqiraj` on a running server, or `mod-ruins-of-ahnqiraj.Enable = 0` for the next
  start): the names find no script, and the core gives the creatures their `ai_name`.

## Module off

With the module unloaded the map (509) has no instance script; the core gives it a `GenericInstanceData` and the
creatures run the A24 rows. Lost with the C++: General Andorov's squad (the five `spawn_flags` 2 spawns only the
instance loads: no escort, no Cenarion Circle reputation, no vendor), gate 176149 (the entrance never closes),
Rajaxx's wave logic (the evade reset, the 4-day respawns), Ossirian's crystals, weaknesses and tornadoes (bare melee),
Buru's eggs, Ayamiss's larvae and swarmers, the Flesh Hunter's Consume/Split, `IsEncounterInProgress` (509 has no
`instance_data_slot` rows) and the two spell scripts (Drain Mana 25676/25754, Thundercrash 25599). The save layout
loads both ways (slot index = type for 0-6). The full list, covered and not covered, is
`docs/am2-aq20-module-move-spec.md` ("What module off means for the map") and `docs/am2-aq20-module-off-findings.md`
in the trt repo.

Made by trt's `scripts/am1_modules.py` (AM1); the AM2 move was by hand, from `docs/am2-aq20-module-move-spec.md`.
