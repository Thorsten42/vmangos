# mod-stormwrought-ruins (local only, not for the core)

Stormwrought Ruins's C++ lives here and nowhere else (EPIC10's AM1, `handoff/manager-091`):
its files are gone from the core, with their lines in `src/scripts/CMakeLists.txt` and
`ScriptLoader.cpp`; the module registers their scripts under the names the world database gives.

Taken from the core:

- `src/scripts/dungeons/stormwrought_ruins/boss_chieftain_stormsong.cpp`
- `src/scripts/dungeons/stormwrought_ruins/boss_dagar_the_glutton.cpp`
- `src/scripts/dungeons/stormwrought_ruins/boss_deathlord_tidebane.cpp`
- `src/scripts/dungeons/stormwrought_ruins/boss_duke_balor_iv.cpp`
- `src/scripts/dungeons/stormwrought_ruins/boss_eldermaw_the_primordial.cpp`
- `src/scripts/dungeons/stormwrought_ruins/boss_ighalfor.cpp`
- `src/scripts/dungeons/stormwrought_ruins/boss_lady_drazare.cpp`
- `src/scripts/dungeons/stormwrought_ruins/boss_librarian_theodorus.cpp`
- `src/scripts/dungeons/stormwrought_ruins/boss_mycellakos.cpp`
- `src/scripts/dungeons/stormwrought_ruins/boss_oronok_torn_heart.cpp`
- `src/scripts/dungeons/stormwrought_ruins/boss_subjugator_halthas_shadecrest.cpp`
- `src/scripts/dungeons/stormwrought_ruins/instance_stormwrought_ruins.cpp`
- `src/scripts/dungeons/stormwrought_ruins/stormwrought_ruins.h`

AM2 (1181dev `09db853e`) moved the last core file in, so map 818 has no built C++ outside the module:

- `src/scripts/dungeons/stormwrought_ruins/stormwrought_ruins_spells.cpp` (now in `namespace mod_stormwrought_ruins`): the aura
  script `spell_drazares_embrace`, 44053 expiring into 44052. Its script name is unchanged, because `spell_template.script_name`
  binds it.

The module registers 15 names, from 13 AddSC functions.

## Module off

Drazare's Embrace has no hook: Lady Drazare's 44053 fades with nothing, no 44052 (no knockback, no 100 damage). See trt's
`docs/am2-last-two-dungeons-spec.md`, section 2.

## The switch

- **loaded**: its C++ runs, as before;
- **unloaded** (`module unload mod-stormwrought-ruins` on a running server, or `mod-stormwrought-ruins.Enable = 0` for the next
  start): the names find no script, and the core gives the creatures their `ai_name`.

Made by trt's `scripts/am1_modules.py`.
