# mod-scholomance (local only, not for the core)

Scholomance's C++ lives here and nowhere else:
its files are gone from the core, with their lines in `src/scripts/CMakeLists.txt` and
`ScriptLoader.cpp`; the module registers their scripts under the names the world database gives.
After the second move map 289 has no C++ outside this module, and the module registers 19 script names (Gandling, the six room
bosses, Jandice and her illusion, Ras, the three corpse and projection NPCs, the brazier, Blackwood, the Viewing Room
door, Vectus, the Scholomance Students and the instance). `boss_kormok.cpp` is never registered: ScriptLoader had only
a commented call, no row names it, and Kormok runs on EventAI.

Taken from the core:

- `src/scripts/dungeons/scholomance/boss_darkmaster_gandling.cpp`
- `src/scripts/dungeons/scholomance/boss_doctor_theolen_krastinov.cpp`
- `src/scripts/dungeons/scholomance/boss_illucia_barov.cpp`
- `src/scripts/dungeons/scholomance/boss_instructor_malicia.cpp`
- `src/scripts/dungeons/scholomance/boss_lord_alexei_barov.cpp`
- `src/scripts/dungeons/scholomance/boss_lorekeeper_polkelt.cpp`
- `src/scripts/dungeons/scholomance/boss_ras_frostwhisper.cpp`
- `src/scripts/dungeons/scholomance/boss_the_ravenian.cpp`
- `src/scripts/dungeons/scholomance/scholo_trash.cpp`
- `src/scripts/dungeons/scholomance/boss_jandice_barov.cpp`
- `src/scripts/dungeons/scholomance/scholomance_herald_blackwood_door.cpp`

The second move
took the last four files of the folder, by `git mv`, inside `namespace mod_scholomance` (the header too, inside its
include guard); the first move lines above stay as history:

- `src/scripts/dungeons/scholomance/instance_scholomance.cpp` (the instance, map 289)
- `src/scripts/dungeons/scholomance/boss_vectus.cpp` (Vectus and the Viewing Room students)
- `src/scripts/dungeons/scholomance/boss_kormok.cpp` (never registered, see above)
- `src/scripts/dungeons/scholomance/scholomance.h`

## The switch

- **loaded**: its C++ runs, as before;
- **unloaded** (`module unload mod-scholomance` on a running server, or `mod-scholomance.Enable = 0` for the next
  start): the names find no script, and the core gives the creatures their `ai_name`.

## Module off

With the module unloaded map 289 gets a `GenericInstanceData` (64 slots, no hooks) and the rows. Lost with the C++:

- Darkmaster Gandling's summon after the six room bosses, and with it the end boss;
- the room gates that shut behind a player sent by his Shadow Portal, and their reopening;
- Kirtonos's gate, and the brazier's reset on a wipe;
- the Viewing Room door staying open after a reload;
- Vectus's fight and the Dawn's Gambit transformation of the students (quest 4771 still completes, by its spell).

The save layout loads both ways. The full list, covered and not covered, is `docs/am2-scholomance-module-move-spec.md`
("What module off means for the map").

Split out of the core by script; the remaining files were moved by hand.
