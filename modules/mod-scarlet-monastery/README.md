# mod-scarlet-monastery (local only, not for the core)

Scarlet Monastery's C++ lives here and nowhere else (EPIC10's AM1, `handoff/manager-091`, and AM2):
its files are gone from the core, with their lines in `src/scripts/CMakeLists.txt` and
`ScriptLoader.cpp`; the module registers their scripts under the names the world database gives.
It registers 10 names. Map 189 has no built C++ outside it.

Taken from the core:

- `src/scripts/dungeons/scarlet_monastery/boss_arcanist_doan.cpp`
- `src/scripts/dungeons/scarlet_monastery/boss_bloodmage_thalnos.cpp`
- `src/scripts/dungeons/scarlet_monastery/boss_herod.cpp`
- `src/scripts/dungeons/scarlet_monastery/boss_high_inquisitor_fairbanks.cpp`
- `src/scripts/dungeons/scarlet_monastery/boss_houndmaster_loksey.cpp`
- `src/scripts/dungeons/scarlet_monastery/boss_interrogator_vishas.cpp`
- `src/scripts/dungeons/scarlet_monastery/boss_scorn.cpp`

AM2 (1181dev, base `5711d689`) took the last four files of the folder:

- `src/scripts/dungeons/scarlet_monastery/scarlet_monastery.h`
- `src/scripts/dungeons/scarlet_monastery/instance_scarlet_monastery.cpp` (the Mograine and Whitemane stages, the Ashbringer event)
- `src/scripts/dungeons/scarlet_monastery/boss_azshir_the_sleepless.cpp`
- `src/scripts/dungeons/scarlet_monastery/boss_headless_horseman.cpp`

`boss_azshir_the_sleepless.cpp` and `boss_headless_horseman.cpp` are never registered: ScriptLoader had only a
commented call for Azshir and nothing for the Headless Horseman, no row names either, and Azshir runs on EventAI.
They moved as they are, and neither `AddSC_*` is declared or called.

## The switch

- **loaded**: its C++ runs, as before;
- **unloaded** (`module unload mod-scarlet-monastery` on a running server, or `mod-scarlet-monastery.Enable = 0` for the next
  start): the names find no script, and the core gives the creatures their `ai_name`.

## Module off

With the module unloaded map 189 gets a `GenericInstanceData` and the rows. Lost with the C++:

- the High Inquisitor's Door 104600 never opens, and Whitemane never comes to raise Mograine. Mograine cannot die,
  and quests 1048 and 1053 cannot be finished;
- the Cathedral's assist pull, and the reset that respawns a dead partner and shuts the door;
- the Ashbringer event.

The C++ saves nothing, so a save loads both ways. The full list, covered and not covered, is
`docs/am2-scarlet-monastery-module-move-spec.md` ("What module off means for the map") and
`docs/am2-scarlet-monastery-module-off-findings.md` in the trt repo.

Made by trt's `scripts/am1_modules.py` (AM1); the AM2 move was by hand, from `docs/am2-scarlet-monastery-module-move-spec.md`.
