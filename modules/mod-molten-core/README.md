# mod-molten-core (local only, not for the core)

Molten Core's C++ lives here and nowhere else:
its files are gone from the core, with their lines in `src/scripts/CMakeLists.txt` and
`ScriptLoader.cpp`; the module registers their scripts under the names the world database gives.
After the second move map 409 has no C++ outside this module, and the module registers 25 script names.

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

The second move took the last six files of the folder, by `git mv`, inside
`namespace mod_molten_core` (the header too, inside its include guard); the first move lines above stay as history:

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

With the module unloaded map 409 gets a `GenericInstanceData` (64 slots, no hooks) and the Molten Core rows. Lost with the
C++:

- Ragnaros's fight: the rows summon him, but he is never attackable;
- Baron Geddon's, Sorcerer-Thane's and the twins' mechanics;
- the Cache of the Firelord after Majordomo;
- the clean-up of dead bosses' trash;
- the Firelord/Annihilator swap and the lava spawn cap;
- the raid-entry block during a boss fight;
- the runes' re-douse on load.

The save layout does not carry the runes across a switch (the C++ saves them at positions 10-16, the rows at
slots 16-22).

Split out of the core by script; the remaining files were moved by hand.
