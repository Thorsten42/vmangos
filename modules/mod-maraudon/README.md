# mod-maraudon (local only, not for the core)

Maraudon's C++ lives here and nowhere else (EPIC10's AM1, `handoff/manager-091`; AM2 moved the last core files in):
its files are gone from the core, with their lines in `src/scripts/CMakeLists.txt` and
`ScriptLoader.cpp`; the module registers their scripts under the names the world database gives.

Taken from the core:

- `src/scripts/dungeons/maraudon/boss_celebras_the_cursed.cpp`
- `src/scripts/dungeons/maraudon/boss_landslide.cpp`
- `src/scripts/dungeons/maraudon/boss_noxxion.cpp`
- `src/scripts/dungeons/maraudon/boss_princess_theradras.cpp`
- `src/scripts/dungeons/maraudon/instance_maraudon.cpp`
- `src/scripts/dungeons/maraudon/maraudon.h`

AM2 (1181dev `afb9377c`) moved the last core files, so the map has no built C++ outside the module:

- `src/scripts/dungeons/maraudon/celebras_spirit.cpp` (Celebras the Redeemed's escort and the book he reads; registered)

The module registers 7 names.

## Module off

Map 349 gets a `GenericInstanceData`. Lost with the C++ is the escort of quest 7046 "The Scepter of Celebras": Celebras the Redeemed gives the quest and it can never be completed. See trt's `docs/am2-last-eight-module-move-spec.md` and `docs/am2-last-eight-module-off-findings.md`.

## The switch

- **loaded**: its C++ runs, as before;
- **unloaded** (`module unload mod-maraudon` on a running server, or `mod-maraudon.Enable = 0` for the next
  start): the names find no script, and the core gives the creatures their `ai_name`.

Made by trt's `scripts/am1_modules.py`.
