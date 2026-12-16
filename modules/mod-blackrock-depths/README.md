# mod-blackrock-depths (local only, not for the core)

Blackrock Depths's C++ lives here and nowhere else (EPIC10's AM1, `handoff/manager-091`, and AM2,
`docs/a12-module-move-spec.md`): the whole folder `src/scripts/dungeons/blackrock_depths/` is gone from the core, with
its lines in `src/scripts/CMakeLists.txt` and `ScriptLoader.cpp`; the module registers every script under the names
the world database gives. No core file includes a Blackrock Depths header.

Taken from the core:

- `src/scripts/dungeons/blackrock_depths/arena_challenge_ai.cpp`
- `src/scripts/dungeons/blackrock_depths/blackrock_depths_objects.cpp`
- `src/scripts/dungeons/blackrock_depths/boss_anubshiah.cpp`
- `src/scripts/dungeons/blackrock_depths/boss_emperor_dagran_thaurissan.cpp`
- `src/scripts/dungeons/blackrock_depths/boss_general_angerforge.cpp`
- `src/scripts/dungeons/blackrock_depths/boss_gorosh_the_dervish.cpp`
- `src/scripts/dungeons/blackrock_depths/boss_grizzle.cpp`
- `src/scripts/dungeons/blackrock_depths/boss_high_interrogator_gerstahn.cpp`
- `src/scripts/dungeons/blackrock_depths/boss_magmus.cpp`
- `src/scripts/dungeons/blackrock_depths/boss_tomb_of_seven.cpp`
- `src/scripts/dungeons/blackrock_depths/blackrock_depths.cpp` (Grimstone and the Ring of Law, the Grim Guzzler, the jail
  break, the other NPCs and objects; `AddSC_blackrock_depths`)
- `src/scripts/dungeons/blackrock_depths/instance_blackrock_depths.cpp` (`AddSC_instance_blackrock_depths`)
- `src/scripts/dungeons/blackrock_depths/blackrock_depths.h` (the shared enums, at file scope)

The moved code is wrapped in `namespace mod_blackrock_depths`. Every script keeps its name, so a module loaded runs
the C++ and a module unloaded leaves the creatures, objects and the map to their rows.

## The switch

- **loaded**: its C++ runs, as before;
- **unloaded** (`module unload mod-blackrock-depths` on a running server, or `mod-blackrock-depths.Enable = 0` for the next
  start): the names find no script, and the core gives the creatures their `ai_name`.

### Module off on map 230

With the module unloaded `instance_blackrock_depths` is not registered, so `Map::CreateInstanceData` gives the map a
`GenericInstanceData` (64 slots, saved positionally). The A12 rows still write and read their counters there (slots
0-10, 31-34, 38-41; the Grim Guzzler's event number 100 is past the 64 and is refused); the instance script's doors, gates and chest, its events and timers, Grimstone and the Ring of
Law are gone with it. A save made with the module on has the instance script's own order (20 values), so only its
first eleven values (slots 0-10) mean the same to `GenericInstanceData`; the rest of a save is read at the wrong slots.

Moved by hand (AM2); the AM1 files were made by trt's `scripts/am1_modules.py`.
