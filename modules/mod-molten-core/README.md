# mod-molten-core (local only, not for the core)

Molten Core's C++ lives here and nowhere else (EPIC10's AM1, `handoff/manager-091`):
its files are gone from the core, with their lines in `src/scripts/CMakeLists.txt` and
`ScriptLoader.cpp`; the module registers their scripts under the names the world database gives.
After AM2 map 409 has no C++ outside this module, and the module registers 25 script names.

Taken from the core:

- `src/scripts/dungeons/molten_core/boss_garr.cpp`
- `src/scripts/dungeons/molten_core/boss_gehennas.cpp`
- `src/scripts/dungeons/molten_core/boss_golemagg.cpp`
- `src/scripts/dungeons/molten_core/boss_lucifron.cpp`
- `src/scripts/dungeons/molten_core/boss_magmadar.cpp`
- `src/scripts/dungeons/molten_core/boss_shazzrah.cpp`
- `src/scripts/dungeons/molten_core/boss_sulfuron_harbinger.cpp`
- `src/scripts/dungeons/molten_core/molten_core.cpp`
- `src/scripts/dungeons/molten_core/boss_incindis.cpp`
- `src/scripts/dungeons/molten_core/molten_core_runes.cpp`
- `src/scripts/dungeons/molten_core/boss_majordomo_executus.cpp`

AM2 (branch `trt/am2-molten-core` 13070480, cut from 1181dev `d85f4df8`, merged as `24e42550`) took the last six files of the folder, by `git mv`, inside
`namespace mod_molten_core` (the header too, inside its include guard); the AM1 lines above stay as history:

- `src/scripts/dungeons/molten_core/boss_baron_geddon.cpp`
- `src/scripts/dungeons/molten_core/boss_ragnaros.cpp`
- `src/scripts/dungeons/molten_core/boss_thane.cpp` (with `npc_image_of_sorcerer_thane`)
- `src/scripts/dungeons/molten_core/boss_twin_golems.cpp`
- `src/scripts/dungeons/molten_core/instance_molten_core.cpp` (the instance, map 409)
- `src/scripts/dungeons/molten_core/molten_core.h`

## The switch

- **loaded**: its C++ runs, as before;
- **unloaded** (`module unload mod-molten-core` on a running server, or `mod-molten-core.Enable = 0` for the next
  start): the names find no script, and the core gives the creatures their `ai_name`.

## Module off

With the module unloaded map 409 gets a `GenericInstanceData` (64 slots, no hooks) and A27's rows. Lost with the
C++:

- Ragnaros's fight: the rows summon him, but he is never attackable;
- Baron Geddon's, Sorcerer-Thane's and the twins' mechanics;
- the Cache of the Firelord after Majordomo;
- the clean-up of dead bosses' trash;
- the Firelord/Annihilator swap and the lava spawn cap;
- the raid-entry block during a boss fight;
- the runes' re-douse on load.

The save layout does not carry the runes across a switch (the C++ saves them at positions 10-16, the rows at
slots 16-22). The full list, covered and not covered, is `docs/am2-molten-core-module-move-spec.md` ("What module
off means for the map") and `docs/am2-molten-core-module-off-findings.md` in the trt repo.

Made by trt's `scripts/am1_modules.py` (AM1); the AM2 move was by hand, from `docs/am2-molten-core-module-move-spec.md`.
