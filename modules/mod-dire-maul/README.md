# mod-dire-maul (local only, not for the core)

Dire Maul's C++ lives here and nowhere else:
its files are gone from the core, with their lines in `src/scripts/CMakeLists.txt` and
`ScriptLoader.cpp`; the module registers their scripts under the names the world database gives.

Taken from the core:

- `src/scripts/dungeons/dire_maul/boss_gordok_king.cpp`
- `src/scripts/dungeons/dire_maul/boss_immol_thar.cpp`
- `src/scripts/dungeons/dire_maul/boss_tendris_warpwood.cpp`
- `src/scripts/dungeons/dire_maul/boss_zevrim.cpp`
- `src/scripts/dungeons/dire_maul/npc_ecorcefer.cpp`
- `src/scripts/dungeons/dire_maul/npc_pusillin.cpp`
- `src/scripts/dungeons/dire_maul/dire_maul.h`
- `src/scripts/dungeons/dire_maul/dreadsteed_ritual.cpp`
- `src/scripts/dungeons/dire_maul/instance_dire_maul.cpp`
- `src/scripts/miscellaneous/npc_j_eevee.cpp` and `src/scripts/events/event_dreadsteed.h` (now `npc_j_eevee.h`) -- J'eevee: her Dire Maul dreadsteed AI and her Scholomance Imp Delivery AI, one script name `npc_j_eevee`; with the module off she has no script on either map

## The switch

- **loaded**: its C++ runs, as before;
- **unloaded** (`module unload mod-dire-maul` on a running server, or `mod-dire-maul.Enable = 0` for the next
  start): the names find no script, and the core gives the creatures their `ai_name`.

Split out of the core by script.

## Source

- Origin: Tortoise WoW core (modules/ folder); the same scripts exist in vmangos/core (src/scripts/), originally from the Nostalrius project.
- Author as named in the file headers: Nostalrius (copyright lines "2009 - 2010" and "2009 - 2011") ; file authors ("Auteur"): Alita, Daemon, Daemon, Chakor.
- Files carrying these headers (8): `src/boss_immol_thar.cpp`, `src/boss_tendris_warpwood.cpp`, `src/boss_zevrim.cpp`, `src/dire_maul.h`, `src/dreadsteed_ritual.cpp`, `src/instance_dire_maul.cpp`, `src/npc_ecorcefer.cpp`, `src/npc_pusillin.cpp`.
- The headers are kept exactly as found in the source. The files are distributed under GPL-2.0 as part of this derived work (see the NOTICE file in the repository root).
