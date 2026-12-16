# mod-stormwind-vaults (local only, not for the core)

Stormwind Vaults's C++ lives here and nowhere else (EPIC10's AM1, `handoff/manager-091`, and AM2):
its files are gone from the core, with their lines in `src/scripts/CMakeLists.txt` and
`ScriptLoader.cpp`; the module registers their scripts under the names the world database gives.
After AM2 the core has no built C++ of map 35 left. An older, never-built copy is still under
`src/scripts/events/vault/` (no CMakeLists line since the Initial Upload), and the module does not take it.
The module registers 9 names (8 AddSC functions).

Taken from the core:

- `src/scripts/dungeons/stormwind_vaults/boss_arctiras.cpp`
- `src/scripts/dungeons/stormwind_vaults/boss_aszosh_grimflame.cpp`
- `src/scripts/dungeons/stormwind_vaults/boss_black_bride.cpp`
- `src/scripts/dungeons/stormwind_vaults/boss_nazorna.cpp`
- `src/scripts/dungeons/stormwind_vaults/boss_thamgrarr.cpp`

AM2 (1181dev, base `df6d9df1`) took the last three, wrapped in `namespace mod_stormwind_vaults`:

- `src/scripts/dungeons/stormwind_vaults/boss_damian_the_ripper.cpp`
- `src/scripts/dungeons/stormwind_vaults/boss_volkan_cruelblade.cpp`
- `src/scripts/dungeons/stormwind_vaults/instance_stormwind_vaults.cpp` (the instance and the rat trap)

## The switch

- **loaded**: its C++ runs, as before;
- **unloaded** (`module unload mod-stormwind-vaults` on a running server, or `mod-stormwind-vaults.Enable = 0` for the next
  start): the names find no script, and the core gives the creatures their `ai_name`.

## Module off

With the module unloaded, map 35 gets a `GenericInstanceData` and the rows. Lost with the C++:

- the Vault Door: it never opens, so Arc'tiras and quests 40427/41139 ("Ending Arc'Tiras") are out of reach;
- the rat trap's ambush, with its portcullises;
- Damian's and Volkan's fights (no `ai_name`, no rows: the default AI);
- the Maddened Vault Guards' aggro lines.

Nothing is saved either way, so a save loads both ways. The full list, covered and not covered, is in the trt
repo: the spec section "What module off means for the map" in `docs/am2-stormwind-vaults-module-move-spec.md`
and `docs/am2-stormwind-vaults-module-off-findings.md`.

Made by trt's `scripts/am1_modules.py`.
