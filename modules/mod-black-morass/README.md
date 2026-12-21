# mod-black-morass (local only, not for the core)

Black Morass's C++ lives here and nowhere else (a later step moved the last core files in):
its files are gone from the core, with their lines in `src/scripts/CMakeLists.txt` and
`ScriptLoader.cpp`; the module registers their scripts under the names the world database gives.

Taken from the core:

- `src/scripts/dungeons/black_morass/black_morass.h`
- `src/scripts/dungeons/black_morass/black_morass_trash.cpp`
- `src/scripts/dungeons/black_morass/black_morass_trash.hpp`
- `src/scripts/dungeons/black_morass/boss_chronormu.cpp`
- `src/scripts/dungeons/black_morass/boss_chronormu.hpp`
- `src/scripts/dungeons/black_morass/boss_gerastrasz.cpp`
- `src/scripts/dungeons/black_morass/boss_gerastrasz.hpp`
- `src/scripts/dungeons/black_morass/instance_black_morass.cpp`

The second move moved the last core files, so the map has no built C++ outside the module:

- `src/scripts/dungeons/black_morass/black_morass_neto.cpp` (Neto, the Logistical Officer, on map 269 and on map 1; registered)

The module registers 20 names.

## Module off

The switch now also covers Neto on map 1. Lost with the C++ are his gossip and teleport into the Black Morass, and the show he runs on map 1: he has no menu and stands still.

## The switch

- **loaded**: its C++ runs, as before;
- **unloaded** (`module unload mod-black-morass` on a running server, or `mod-black-morass.Enable = 0` for the next
  start): the names find no script, and the core gives the creatures their `ai_name`.

Split out of the core by script.

## Source

- Origin: Tortoise WoW core (modules/ folder), copied.
- Author as named in the file headers: Nolin (copyright line "2021-2022 Nolin").
- Files carrying these headers (9): `src/black_morass.h`, `src/black_morass_neto.cpp`, `src/black_morass_trash.cpp`, `src/black_morass_trash.hpp`, `src/boss_chronormu.cpp`, `src/boss_chronormu.hpp`, `src/boss_gerastrasz.cpp`, `src/boss_gerastrasz.hpp`, `src/instance_black_morass.cpp`.
- The headers are kept exactly as found in the source. The files are distributed under GPL-2.0 as part of this derived work (see the NOTICE file in the repository root).
