# mod-blackrock-spire (local only, not for the core)

Blackrock Spire's C++ lives here and nowhere else (EPIC10's AM1, `handoff/manager-091`; AM2 moved the last three core files in):
its files are gone from the core, with their lines in `src/scripts/CMakeLists.txt` and
`ScriptLoader.cpp`; the module registers their scripts under the names the world database gives.

Taken from the core:

- `src/scripts/dungeons/blackrock_spire/boss_halycon.cpp`
- `src/scripts/dungeons/blackrock_spire/boss_highlord_omokk.cpp`
- `src/scripts/dungeons/blackrock_spire/boss_overlord_wyrmthalak.cpp`
- `src/scripts/dungeons/blackrock_spire/boss_quartermaster_zigris.cpp`
- `src/scripts/dungeons/blackrock_spire/boss_shadow_hunter_voshgajin.cpp`
- `src/scripts/dungeons/blackrock_spire/boss_the_beast.cpp`
- `src/scripts/dungeons/blackrock_spire/boss_warmaster_voone.cpp`
- `src/scripts/dungeons/blackrock_spire/ubrs_trash.cpp`
- `src/scripts/dungeons/blackrock_spire/boss_pyroguard_emberseer.cpp`
- `src/scripts/dungeons/blackrock_spire/instance_blackrock_spire.cpp`
- `src/scripts/dungeons/blackrock_spire/boss_urok.cpp`

AM2 (1181dev `c97ab809`) moved the last three files, so map 229 has no built C++ outside the module:

- `src/scripts/dungeons/blackrock_spire/blackrock_spire.h` (the header, now wrapped in `namespace mod_blackrock_spire`; the module no longer includes a core path)
- `src/scripts/dungeons/blackrock_spire/blackrock_spire_rookery_egg.cpp` (the Freeze Rookery Egg spell script `spell_ubrs_freeze_rookery_egg`, registered)
- `src/scripts/dungeons/blackrock_spire/boss_mother_smolderweb.cpp` (compiled, **never registered**: the core's ScriptLoader had only a commented call, no row names it, Mother Smolderweb runs on EventAI)

The module registers 21 names, from twelve AddSC functions (`AddSC_boss_mothersmolderweb` is neither declared nor called).

## Module off

Map 229 gets a `GenericInstanceData` and A18's rows (since AM1's third pass). Lost with the C++ are the instance's events
where no row covers them and, new with AM2, the egg freeze: the Eggscilloscopes' spell no longer uses the Rookery Egg as a
button, and the engine's own open-lock effect runs instead. See trt's `docs/am2-blackrock-spire-module-move-spec.md` and
`docs/am2-blackrock-spire-module-off-findings.md`.

## The switch

- **loaded**: its C++ runs, as before;
- **unloaded** (`module unload mod-blackrock-spire` on a running server, or `mod-blackrock-spire.Enable = 0` for the next
  start): the names find no script, and the core gives the creatures their `ai_name`.

Made by trt's `scripts/am1_modules.py`.
