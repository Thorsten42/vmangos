# mod-sunken-temple (local only, not for the core)

Sunken Temple's C++ lives here and nowhere else (EPIC10's AM1, `handoff/manager-091`; AM2 moved the last core files in):
its files are gone from the core, with their lines in `src/scripts/CMakeLists.txt` and
`ScriptLoader.cpp`; the module registers their scripts under the names the world database gives.

Taken from the core:

- `src/scripts/dungeons/sunken_temple/sunken_temple.cpp`

AM2 (1181dev `afb9377c`) moved the last core files, so the map has no built C++ outside the module:

- `src/scripts/dungeons/sunken_temple/instance_sunken_temple.cpp` (the instance, registered)
- `src/scripts/dungeons/sunken_temple/sunken_temple.h` (the header, now wrapped in `namespace mod_sunken_temple`; the module no longer includes a core path)

The module registers 4 names.

## Module off

Map 109 gets a `GenericInstanceData`. Lost with the C++ is the instance's logic (the statue order, the hidden spawns, the Jammal'an barrier), and a save written with the module on loads shifted without it. See trt's `docs/am2-last-eight-module-move-spec.md` and `docs/am2-last-eight-module-off-findings.md`.

## The switch

- **loaded**: its C++ runs, as before;
- **unloaded** (`module unload mod-sunken-temple` on a running server, or `mod-sunken-temple.Enable = 0` for the next
  start): the names find no script, and the core gives the creatures their `ai_name`.

Made by trt's `scripts/am1_modules.py`.
