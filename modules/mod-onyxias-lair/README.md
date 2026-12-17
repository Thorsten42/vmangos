# mod-onyxias-lair (local only, not for the core)

Onyxias Lair's C++ lives here and nowhere else (EPIC10's AM1, `handoff/manager-091`; AM2 moved the last core files in):
its files are gone from the core, with their lines in `src/scripts/CMakeLists.txt` and
`ScriptLoader.cpp`; the module registers their scripts under the names the world database gives.

Taken from the core:

- `src/scripts/dungeons/onyxias_lair/instance_onyxia_lair.cpp`
- `src/scripts/dungeons/onyxias_lair/onyxian_whelp.cpp`

AM2 (1181dev `afb9377c`) moved the last core files, so the map has no built C++ outside the module:

- `src/scripts/dungeons/onyxias_lair/boss_onyxia.cpp` (Onyxia; registered)
- `src/scripts/dungeons/onyxias_lair/instance_onyxia_lair.h` (the header, now wrapped in `namespace mod_onyxias_lair`; the module no longer includes a core path)

The module registers 3 names.

## Module off

Lost with the C++ is the whole fight: Onyxia is a plain melee mob with no spells, and nothing writes slot 0, so the raid lock does nothing. See trt's `docs/am2-last-eight-module-move-spec.md` and `docs/am2-last-eight-module-off-findings.md`.

## The switch

- **loaded**: its C++ runs, as before;
- **unloaded** (`module unload mod-onyxias-lair` on a running server, or `mod-onyxias-lair.Enable = 0` for the next
  start): the names find no script, and the core gives the creatures their `ai_name`.

## Axelus spell scripts

`src/axelus_searing_chains.cpp` registers `spell_axelus_searing_chains` and `spell_axelus_searing_chains_aura` (Tortoise
`boss_axelus.cpp:174` and `:228`). The creature AI `broodcommander_axelus` is not in this module; these two names need
only the spell code, so only that was taken.

Blocked: `spell_onyxia_fireball` (Tortoise `boss_onyxia.cpp:1085`) needs
`SpellScript::OnSetTargetDestination(Spell*, Unit* target)` const returning bool (false = no destination is set), which
the core does not have.

Made by trt's `scripts/am1_modules.py`.
