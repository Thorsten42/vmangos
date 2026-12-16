# mod-razorfen-downs (local only, not for the core)

Razorfen Downs's C++ lives here and nowhere else (EPIC10's AM1, `handoff/manager-091`; AM2 moved the last core files in):
its files are gone from the core, with their lines in `src/scripts/CMakeLists.txt` and
`ScriptLoader.cpp`; the module registers their scripts under the names the world database gives.

Taken from the core:

- `src/scripts/dungeons/razorfen_downs/instance_razorfen_downs.cpp`
- `src/scripts/dungeons/razorfen_downs/razorfen_downs.cpp`

AM2 (1181dev `afb9377c`) moved the last core files, so the map has no built C++ outside the module:

- `src/scripts/dungeons/razorfen_downs/razorfen_downs_escort.cpp` (Belnistrasz's escort and the Idol ritual; registered)
- `src/scripts/dungeons/razorfen_downs/razorfen_downs.h` (the header, now wrapped in `namespace mod_razorfen_downs`; the module no longer includes a core path)

The module registers 8 names.

## Module off

Lost with the C++ is Belnistrasz's escort and the ritual of quest 3525 "Extinguishing the Idol": it can never be completed, and Plaguemaw is never seen. See trt's `docs/am2-last-eight-module-move-spec.md` and `docs/am2-last-eight-module-off-findings.md`.

## The switch

- **loaded**: its C++ runs, as before;
- **unloaded** (`module unload mod-razorfen-downs` on a running server, or `mod-razorfen-downs.Enable = 0` for the next
  start): the names find no script, and the core gives the creatures their `ai_name`.

Made by trt's `scripts/am1_modules.py`.
