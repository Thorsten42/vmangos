# mod-emerald-sanctum (local only, not for the core)

Emerald Sanctum's C++ lives here and nowhere else (EPIC10's AM1, `handoff/manager-091`; AM2 moved the last four core files in):
its files are gone from the core, with their lines in `src/scripts/CMakeLists.txt` and
`ScriptLoader.cpp`; the module registers their scripts under the names the world database gives.

Taken from the core:

- `src/scripts/dungeons/emerald_sanctum/sanctum_creatures.cpp`

AM2 (1181dev `01ccfb6f`) moved the last four files, so map 807 has no built C++ outside the module:

- `src/scripts/dungeons/emerald_sanctum/emerald_sanctum.h` (the header, now wrapped in `namespace mod_emerald_sanctum`; the module no longer includes a core path)
- `src/scripts/dungeons/emerald_sanctum/instance_emerald_sanctum.cpp` (the instance, registered)
- `src/scripts/dungeons/emerald_sanctum/boss_solnius.cpp` (Solnius and his gossip, registered)
- `src/scripts/dungeons/hateforge_quarry/hateforge_quarry_spells.cpp`, now `emerald_sanctum_spells.cpp`: the dispel counterpart of Solnius's five auras (56508-56516). It returns unless the target is on map 807, so it was Emerald Sanctum's, not Hateforge Quarry's (map 808); it sat in the core under that folder's name (trt A6). Its script name `spell_hateforge_dispel_counterpart` is unchanged, because `spell_template.script_name` binds it.

The module registers 10 names, from four AddSC functions.

## Module off

Map 807 gets a `GenericInstanceData` and A5's rows. Lost with the C++ is the whole Solnius encounter: he keeps faction 35 and no events, his gossip
shows no option, and the raid has no end boss. See trt's `docs/am2-emerald-sanctum-module-move-spec.md` and
`docs/am2-emerald-sanctum-module-off-findings.md`.

## The switch

- **loaded**: its C++ runs, as before;
- **unloaded** (`module unload mod-emerald-sanctum` on a running server, or `mod-emerald-sanctum.Enable = 0` for the next
  start): the names find no script, and the core gives the creatures (Solnius too) their `ai_name`.

Made by trt's `scripts/am1_modules.py`.
