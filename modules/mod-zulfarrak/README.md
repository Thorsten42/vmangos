# mod-zulfarrak (local only, not for the core)

Zulfarrak's C++ lives here and nowhere else (EPIC10's AM1, `handoff/manager-091`; AM2 moved the last core files in):
its files are gone from the core, with their lines in `src/scripts/CMakeLists.txt` and
`ScriptLoader.cpp`; the module registers their scripts under the names the world database gives.

Taken from the core:

- `src/scripts/dungeons/zulfarrak/zulfarrak.cpp`
- `src/scripts/dungeons/zulfarrak/instance_zulfarrak.cpp`
- `src/scripts/dungeons/zulfarrak/farraki_arena.cpp`

AM2 (1181dev `afb9377c`) moved the last core files, so the map has no built C++ outside the module:

- `src/scripts/dungeons/zulfarrak/zulfarrak_tablet_ward.cpp` (the Ward of Zum'rah and the Tablet of Theka; registered)
- `src/scripts/dungeons/zulfarrak/zulfarrak.h` (the header, now wrapped in `namespace mod_zulfarrak`; the module no longer includes a core path)

The module registers 11 names.

## Module off

Lost with the C++ are the ward's pulse (the totem casts its skeleton spell once, not every 5 s) and the tablet (quest 2936 "The Spider God" is not marked explored, so it cannot be turned in). See trt's `docs/am2-last-eight-module-move-spec.md` and `docs/am2-last-eight-module-off-findings.md`.

## The switch

- **loaded**: its C++ runs, as before;
- **unloaded** (`module unload mod-zulfarrak` on a running server, or `mod-zulfarrak.Enable = 0` for the next
  start): the names find no script, and the core gives the creatures their `ai_name`.

Made by trt's `scripts/am1_modules.py`.
