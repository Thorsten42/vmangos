# mod-temple-of-ahnqiraj (local only, not for the core)

Temple Of Ahnqiraj's C++ lives here and nowhere else (EPIC10's AM1, `handoff/manager-091`, then AM2 for the rest):
its files are gone from the core, with their lines in `src/scripts/CMakeLists.txt` and `ScriptLoader.cpp` (the whole
folder `src/scripts/dungeons/temple_of_ahnqiraj/` left the core); the module registers every script under the names
the world database gives.

Taken from the core:

- `src/scripts/dungeons/temple_of_ahnqiraj/temple_of_ahnqiraj_hatchling.cpp`
- `src/scripts/dungeons/temple_of_ahnqiraj/temple_of_ahnqiraj_huhuran.cpp`
- `src/scripts/dungeons/temple_of_ahnqiraj/temple_of_ahnqiraj_mindslayer.cpp`
- `src/scripts/dungeons/temple_of_ahnqiraj/temple_of_ahnqiraj_ouro_mounds.cpp`
- `src/scripts/dungeons/temple_of_ahnqiraj/temple_of_ahnqiraj_viscidus_globs.cpp`
- AM2, `git mv` into the namespace `mod_temple_of_ahnqiraj` (the header too, as `mod-dire-maul`'s `dire_maul.h`: its
  classes `TwinsIntroDialogue` and `instance_temple_of_ahnqiraj` have members defined out of class in
  `instance_temple_of_ahnqiraj.cpp`), 12 files: `temple_of_ahnqiraj.h`, `instance_temple_of_ahnqiraj.cpp` (the
  instance, `at_temple_ahnqiraj`, `spell_aq40_drain_mana`), `boss_bug_trio.cpp`, `boss_cthun.cpp`, `boss_fankriss.cpp`,
  `boss_huhuran.cpp` (`spell_huhuran_poison_bolt_volley` only), `boss_ouro.cpp`, `boss_sartura.cpp`, `boss_skeram.cpp`,
  `boss_twinemperors.cpp`, `boss_viscidus.cpp`, `mob_anubisath_sentinel.cpp`. The loader calls their 11 `AddSC_*`
  functions after the five AM1 ones (Ouro's was in the core's Zul'Gurub block); the module registers 36 script names
  in all.

## The switch

- **loaded**: its C++ runs, as before;
- **unloaded** (`module unload mod-temple-of-ahnqiraj` on a running server, or `mod-temple-of-ahnqiraj.Enable = 0` for the next
  start): the names find no script, and the core gives the creatures their `ai_name`.

## Module off

With the module unloaded the map (531) has no instance script; the core gives it a `GenericInstanceData` (64 slots,
saved as written, no `SetData` side effects, no `Update`, no `OnObjectCreate`). No boss has an `ai_name` of its own
(A29's rows give EventAI to Huhuran and the AM1 creatures only). What the rows do not say is lost with the C++: the
doors past Skeram (gate 180636, the twins' doors 180634 and 180635 stay shut, so the rest of the temple is
unreachable; A29's Huhuran writes 3 = 3 but only stores it), the areatrigger script `at_temple_ahnqiraj` (the twins'
intro, Sartura's pull, C'Thun's stomach), the boss states in slots 0-2 and 4-8, the bug trio's death counter (three
`SPECIAL` deaths never reach `DONE`), the trash respawn removals behind done bosses, C'Thun without his Eye, the
whispers, the obsidian chunks, and the two spell scripts. A save made with the module on loads with it off, and the
other way round. The full list is `docs/am2-aq40-module-off-findings.md` in the trt repo.

**Viscidus's freeze reset (census card 12, E11; re-checked 2026-10-24 against the d6 line b08ce198, still lost).** The `pEffectAuraDummy` hook of `boss_viscidus`
(`boss_viscidus.cpp:492`) watches effect 1 of Viscidus Freeze 25937 on Viscidus and, when it is removed, calls the
boss AI's `ResetFrozenPhase` (`:360`): the phase goes back from frozen to normal and the frost-hit count to 0, unless he
has already exploded. The C++ phase machine it resets counts frost hits (a slow at 100, a stronger slow at 150, the
freeze at 200; `:78-80`, `:326-355`), casts the freeze, and while he is not in the normal phase his AI skips his
Poison Shock and toxin timers (`:435`); without the reset he would stay out of the normal phase when the freeze wore
off. Module off Viscidus has no such AI, so there is no phase and no hit count to reset: the hook has nothing to
do, and nothing counts frost hits or casts 25937 (no row in the repo names it). What he does instead comes from rows:
`sql/d6/temple_of_ahnqiraj_as_rows.sql` (generator `a29_temple_of_ahnqiraj.py`, which lists "Viscidus's frost and globs"
among what is not rows) has his aggro, home, death and spawn events, Poison Shock, Membrane and Weakness and the toxin
trigger, and nothing for the frost-hit count, the slow, the freeze or the shatter. B225's AQ40 rows are the two spell
scripts' flags, not this hook.

Made by trt's `scripts/am1_modules.py` (AM1); the AM2 move was by hand, from `docs/am2-aq40-module-move-spec.md`.
