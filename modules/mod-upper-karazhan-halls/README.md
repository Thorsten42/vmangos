# mod-upper-karazhan-halls (local only, not for the core)

Upper Karazhan Halls' creature C++ lives here and nowhere else (EPIC10's AM1, `handoff/manager-091`):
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

AM2 (1181dev `09db853e`) moved the spell and aura scripts in too, so map 814 has no built C++ outside the module:

- `src/scripts/dungeons/upper_karazhan_halls/upper_karazhan_halls_spells.cpp` (now in `namespace mod_upper_karazhan_halls`):
  Arcane Overload, Ley-Line Disturbance, Lunar Shift, Flock of Ravens, Owl Gaze, Redemption, Pawns' Advance, Kruul's Call and
  Mark, Rift Feedback, Overflowing Hatred, Form Rift Elemental. Their script names are unchanged, because
  `spell_template.script_name` binds them.
- `spell_arcane_bomb` (spell 51099, Anomalus's Arcane Bomb), from `src/scripts/spells/spell_special.cpp`: it belongs to this
  dungeon alone and was cast only by Arcane Overload's removal.

The module registers 26 names, from eight AddSC functions.

## Module off

The spell and aura hooks are gone with the C++, and no rows fire in their place yet: Arcane Overload's removal casts neither
Arcane Dampening nor Arcane Bomb; Ley-Line Disturbance summons no Affinity and no Berserk follows; Lunar Shift and Owl Gaze
never swap the moons and Flock of Ravens summons no ravens; Redemption does not raise the Pawn and Pawns' Advance leaves the
Pawn's damage flat; Kruul's Infernal is not rooted and has no Inferno Effect, and Mark of the Highlord casts no Shadow Nova;
Form Rift Elemental and Overflowing Hatred do nothing; Rift Feedback runs as plain spell damage (24 000 on a Curse of the Rift
holder too, resistances and absorbs apply). See trt's `docs/am2-last-two-dungeons-spec.md`, section 2.

## The switch

- **loaded**: its C++ runs, as before;
- **unloaded** (`module unload mod-upper-karazhan-halls` on a running server, or
  `mod-upper-karazhan-halls.Enable = 0` for the next start): the names find no script, and the core gives
  the creatures their `ai_name` -- D6's `upper_karazhan_halls_as_rows.sql` makes it EventAI, with their rows.

Made for trt A17 after `scripts/am1_modules.py`'s shape.
