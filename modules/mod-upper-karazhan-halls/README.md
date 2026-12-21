# mod-upper-karazhan-halls (local only, not for the core)

Upper Karazhan Halls' creature C++ lives here and nowhere else:
its files are gone from the core, with their lines in `src/scripts/CMakeLists.txt` and
`ScriptLoader.cpp`; the module registers their scripts under the names the world database gives.

Taken from the core:

- `src/scripts/dungeons/upper_karazhan_halls/boss_anomalus.cpp`
- `src/scripts/dungeons/upper_karazhan_halls/boss_echo_of_medivh.cpp`
- `src/scripts/dungeons/upper_karazhan_halls/boss_incantagos.cpp`
- `src/scripts/dungeons/upper_karazhan_halls/boss_keeper_gnarlmoon.cpp`
- `src/scripts/dungeons/upper_karazhan_halls/boss_kings_council.cpp`
- `src/scripts/dungeons/upper_karazhan_halls/boss_kruul.cpp`
- `src/scripts/dungeons/upper_karazhan_halls/boss_sanv_tasdal.cpp`

The spell and aura scripts live here too, so map 814 has no built C++ outside the module:

- `src/scripts/dungeons/upper_karazhan_halls/upper_karazhan_halls_spells.cpp` (now in `namespace mod_upper_karazhan_halls`):
  Arcane Overload, Ley-Line Disturbance, Lunar Shift, Flock of Ravens, Owl Gaze, Redemption, Pawns' Advance, Kruul's Call and
  Mark, Rift Feedback, Overflowing Hatred, Form Rift Elemental. Their script names are unchanged, because
  `spell_template.script_name` binds them.
- `spell_arcane_bomb` (spell 51099, Anomalus's Arcane Bomb), from `src/scripts/spells/spell_special.cpp`: it belongs to this
  dungeon alone and was cast only by Arcane Overload's removal.

The module registers 26 names, from eight AddSC functions.

## Module off

With the module off the spell and aura hooks are gone with the C++, and the world database's rows
(`spell_scripts`, `aura_event_script`, the creatures' EventAI and generic scripts, from
`sql/d6/upper_karazhan_halls_as_rows.sql` and the world updates) do their work: the creatures run on their `ai_name` and the
spells' effects come from the rows instead of the hooks.

## The switch

- **loaded**: its C++ runs, as before;
- **unloaded** (`module unload mod-upper-karazhan-halls` on a running server, or
  `mod-upper-karazhan-halls.Enable = 0` for the next start): the names find no script, and the core gives
  the creatures their `ai_name` -- the `upper_karazhan_halls_as_rows.sql` package file makes it EventAI, with their rows.

Made after the shape of `scripts/split_modules.py`.
