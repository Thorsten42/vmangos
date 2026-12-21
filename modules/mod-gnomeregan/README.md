# mod-gnomeregan (cut to the punchographs, MCM-1473)

Gnomeregan deliberately follows upstream vmangos (director's order), not Tortoise. The upstream rework (core 4cde98158,
migration 20261204135142) is layered over the converted world by the db repo's overlay 98 and the core's own
`instance_gnomeregan.cpp` runs map 90. The module's C++ (Thermaplugg and the face buttons, Emi Shortfuse, Kernobee, the instance,
the Matrix Punchographs) did the same work the rework now does with rows, and it would have shadowed the core's instance and
Thermaplugg's spell lists, so it was cut. With `mod-gnomeregan.Enable` 1 or 0 the dungeon, bar the punchographs, behaves the same.
Kept: `gnomeregan_punchograph.cpp` (matrix_punchograph, quest 2930 Data Rescue). Proof it is Tortoise-only: the core has no code for the name,
vm_world and w1_world have no gossip rows for menus 1047-1050, and the rework migration's one punchograph statement (menu 1050 text) changes 0 rows in all three worlds.
Tortoise-only bits are kept here only when a card proves the rework lacks them; none is proven so far (candidates from the
old module, unproven and not kept: explosive-charge sorting by position, the open-door state once Thermaplugg is dead).
The text below describes the module as it was before the cut.

# mod-gnomeregan (local only, not for the core)

Gnomeregan's C++ lives here and nowhere else (EPIC10's AM1, `handoff/manager-091`):
its files are gone from the core, with their lines in `src/scripts/CMakeLists.txt` and
`ScriptLoader.cpp`; the module registers their scripts under the names the world database gives.
After AM2 map 90 has no C++ outside this module, and the module registers 6 script names (the punchograph, the instance,
Thermaplugg, the gnome-face buttons, Emi Shortfuse and Kernobee).

Taken from the core:

- `src/scripts/dungeons/gnomeregan/gnomeregan_punchograph.cpp`

AM2 (built on `trt/am2-molten-core` `13070480`, which is on 1181dev `d85f4df8`) took the last four files of the folder, by `git mv`,
inside `namespace mod_gnomeregan` (the header too, inside its include guard); the AM1 line above stays as history:

- `src/scripts/dungeons/gnomeregan/boss_thermaplugg.cpp` (Thermaplugg and `go_gnomeface_button`)
- `src/scripts/dungeons/gnomeregan/gnomeregan.cpp` (Emi Shortfuse's escort, Grubbis, Kernobee's follower quest)
- `src/scripts/dungeons/gnomeregan/instance_gnomeregan.cpp` (the instance, map 90)
- `src/scripts/dungeons/gnomeregan/gnomeregan.h`

## The switch

- **loaded**: its C++ runs, as before;
- **unloaded** (`module unload mod-gnomeregan` on a running server, or `mod-gnomeregan.Enable = 0` for the next
  start): the names find no script, and the core gives the creatures their `ai_name`.

## Module off

With the module unloaded map 90 gets a `GenericInstanceData` (64 slots, no hooks) and the rows. Lost with the C++:

- Emi Shortfuse's event: her gossip option, the escort, the seven trogg packs, the cave-ins, the explosive charges,
  Grubbis and Chomper;
- Kernobee's follower quest A Fine Mess (2904) with the Alarm-a-bomb race;
- Thermaplugg's fight: his yells, knock-backs, the bomb faces, the Walking Bombs, the buttons and the Final Chamber's lock.

**Thermaplugg's Activate Bomb (census card 12, E4; re-checked 2026-10-24 against the d6 line b08ce198, still lost).** The `pEffectDummyCreature` hook of his script
(`boss_thermaplugg.cpp:235`) answers the dummy effect 0 of Activate Bomb 11511 (phase one) and 11795 (phase two): it asks
the instance to switch on one of the six gnome faces picked at random (`DoActivateBombFace`, `instance_gnomeregan.cpp:286`,
which opens the face's door-or-button object and starts a 3 s bomb timer); his AI casts the spell on itself every 12 to 17 s
(6 to 12 s in phase two), and each lit face then spawns a Walking Bomb every 10 to 25 s while fewer than six stand
(`boss_thermaplugg.cpp:184-221`). Module off nothing casts either spell (no row in the repo names 11511 or 11795), the map
has a `GenericInstanceData` with no faces to switch, and the dummy effect would do nothing if something did cast it. So no
face lights and no bomb walks, and the buttons (`go_gnomeface_button`, which switch a face off again) have nothing to
switch off. Still so on the d6 line: `sql/d6/gnomeregan_as_rows.sql` (generator `a13_gnomeregan.py`) covers the punchographs
only and says Thermaplugg stays C++, and no row in `sql/` names 11511 or 11795. In `d6_world` Thermaplugg (7800) has
no `ai_name`, so the old EventAI rows 780001-780006 (Knock Away, three yells, a Walking Bomb every 30 s) do not run
either: a tank-and-spank Thermaplugg with no abilities.

The save layout loads both ways. The full list, covered and not covered, is `docs/am2-gnomeregan-module-move-spec.md`
("What module off means for the map") and `docs/am2-gnomeregan-module-off-findings.md` in the trt repo.

Made by trt's `scripts/am1_modules.py` (AM1); the AM2 move was by hand, from `docs/am2-gnomeregan-module-move-spec.md`.
