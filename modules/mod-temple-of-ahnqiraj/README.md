# mod-temple-of-ahnqiraj (local only, not for the core)

Temple Of Ahnqiraj's C++ lives here and nowhere else:
its files are gone from the core, with their lines in `src/scripts/CMakeLists.txt` and `ScriptLoader.cpp` (the whole
folder `src/scripts/dungeons/temple_of_ahnqiraj/` left the core); the module registers every script under the names
the world database gives.

Taken from the core:

- `src/scripts/dungeons/temple_of_ahnqiraj/temple_of_ahnqiraj_hatchling.cpp`
- `src/scripts/dungeons/temple_of_ahnqiraj/temple_of_ahnqiraj_huhuran.cpp`
- `src/scripts/dungeons/temple_of_ahnqiraj/temple_of_ahnqiraj_mindslayer.cpp`
- `src/scripts/dungeons/temple_of_ahnqiraj/temple_of_ahnqiraj_ouro_mounds.cpp`
- `src/scripts/dungeons/temple_of_ahnqiraj/temple_of_ahnqiraj_viscidus_globs.cpp`
- The second move, `git mv` into the namespace `mod_temple_of_ahnqiraj` (the header too, as `mod-dire-maul`'s `dire_maul.h`: its
  classes `TwinsIntroDialogue` and `instance_temple_of_ahnqiraj` have members defined out of class in
  `instance_temple_of_ahnqiraj.cpp`), 12 files: `temple_of_ahnqiraj.h`, `instance_temple_of_ahnqiraj.cpp` (the
  instance, `at_temple_ahnqiraj`, `spell_aq40_drain_mana`), `boss_bug_trio.cpp`, `boss_cthun.cpp`, `boss_fankriss.cpp`,
  `boss_huhuran.cpp` (`spell_huhuran_poison_bolt_volley` only), `boss_ouro.cpp`, `boss_sartura.cpp`, `boss_skeram.cpp`,
  `boss_twinemperors.cpp`, `boss_viscidus.cpp`, `mob_anubisath_sentinel.cpp`. The loader calls their 11 `AddSC_*`
  functions after the five of the first move (Ouro's was in the core's Zul'Gurub block); the module registers 36 script names
  in all.

## The switch

- **loaded**: its C++ runs, as before;
- **unloaded** (`module unload mod-temple-of-ahnqiraj` on a running server, or `mod-temple-of-ahnqiraj.Enable = 0` for the next
  start): the names find no script, and the core gives the creatures their `ai_name`.

## Module off

With the module unloaded the map (531) has no instance script; the core gives it a `GenericInstanceData` (64 slots,
saved as written, no `SetData` side effects, no `Update`, no `OnObjectCreate`). No boss has an `ai_name` of its own
(the Temple of Ahnqiraj rows give EventAI to Huhuran and the first move creatures only). What the rows do not say is lost with the C++: the
doors past Skeram (gate 180636, the twins' doors 180634 and 180635 stay shut, so the rest of the temple is
unreachable; the rows' Huhuran writes 3 = 3 but only stores it), the areatrigger script `at_temple_ahnqiraj` (the twins'
intro, Sartura's pull, C'Thun's stomach), the boss states in slots 0-2 and 4-8, the bug trio's death counter (three
`SPECIAL` deaths never reach `DONE`), the trash respawn removals behind done bosses, C'Thun without his Eye, the
whispers, the obsidian chunks, and the two spell scripts. A save made with the module on loads with it off, and the
other way round.

**Viscidus's freeze reset (lab check; re-checked 2026-10-24 against the Tortoise rows line, commit b08ce198, still lost).** The `pEffectAuraDummy` hook of `boss_viscidus`
(`boss_viscidus.cpp:492`) watches effect 1 of Viscidus Freeze 25937 on Viscidus and, when it is removed, calls the
boss AI's `ResetFrozenPhase` (`:360`): the phase goes back from frozen to normal and the frost-hit count to 0, unless he
has already exploded. The C++ phase machine it resets counts frost hits (a slow at 100, a stronger slow at 150, the
freeze at 200; `:78-80`, `:326-355`), casts the freeze, and while he is not in the normal phase his AI skips his
Poison Shock and toxin timers (`:435`); without the reset he would stay out of the normal phase when the freeze wore
off. Module off Viscidus has no such AI, so there is no phase and no hit count to reset: the hook has nothing to
do, and nothing counts frost hits or casts 25937 (no row in the repo names it). What he does instead comes from rows:
`temple_of_ahnqiraj_as_rows.sql` (generator `temple_of_ahnqiraj.py`, which lists "Viscidus's frost and globs"
among what is not rows) has his aggro, home, death and spawn events, Poison Shock, Membrane and Weakness and the toxin
trigger, and nothing for the frost-hit count, the slow, the freeze or the shatter. The AQ40 rows are the two spell
scripts' flags, not this hook.

Split out of the core by script; the remaining files were moved by hand.

## Rebinding after the rows package

The rows package clears the script name of the Master's Eye (15963) for a world without this module, so that EventAI runs there. The module's world SQL (`data/sql/world/2026_12_21_00_masters_eye_script_name.sql`) gives the name back after the package (the installer applies module SQL after the world step); it only fills an empty `script_name`, so it is idempotent. Loaded: the module's script runs; module not selected: the rows run. The names of the other creatures the package clears stay cleared and run as rows.
