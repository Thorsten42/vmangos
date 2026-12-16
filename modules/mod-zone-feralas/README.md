# mod-zone-feralas (local only, not for the core)

Feralas's C++ lives here and nowhere else (EPIC10's AM1, `handoff/manager-088`):
its files are gone from the core, with their lines in `src/scripts/CMakeLists.txt` and
`ScriptLoader.cpp`; the module registers their scripts under the names the world database gives.

Taken from the core:

- `src/scripts/world/feralas.cpp`

## The switch

- **loaded**: its C++ runs, as before;
- **unloaded** (`module unload mod-zone-feralas` on a running server, or `mod-zone-feralas.Enable = 0` for the next
  start): the names find no script, and the core gives the creatures their `ai_name`.

## Module off

Unloaded with no rows, every one of the module's eight names loses what its C++ did: each creature runs its `ai_name`,
which is empty for all eight, and its gossip is the core's default. Read 2026-10-24 against feralas.cpp (1181dev
4f271bca) and d6_world. The d6 line's `sql/d6/feralas_as_rows.sql`, written by trt's `scripts/tier2/a49_feralas.py`,
gives it back as rows. Shay is done (trt B305); the other seven are trt B307 (spec `b307-feralas-rows-spec.md`).

- **`npc_shay_leafrunner` 7774, Wandering Shay (2845).** With no C++, accepting the quest starts no follow, and Shay's
  Bell 11402 does nothing (its `pEffectDummyCreature` hook, `feralas.cpp:261`, E8). There is no wander, no lines, no
  credit at Rockbiter and no 910 s despawn, so the quest cannot be done.
- **`npc_gregan_brewspewer` 7775.** His gossip is the core's default menu (gossip_menu_id 0), which offers the vendor
  to anyone. The C++ shows text 2433 and the "Buy somethin', will ya?" option only while The Videre Elixir (3909) is
  incomplete. Bait 11141 is sold without the quest.
- **`npc_screecher_spirit` 8612.** He has no menu (gossip_menu_id 0), so no text 2039 and no talk credit. Screecher
  Spirits (3520) cannot be done, and the spirit stays selectable.
- **`boss_mushgog` 11447, `boss_therazza` 11497, `boss_skarrtheunbreakable` 11498**, the Maul arena's three. Each only
  melees: no spells (Mushgog's Spore Cloud, Roots, Thorn Volley and Enrage; The Razza's Poison Bolt and Chain
  Lightning; Skarr's Cleave, Mortal Strike and 16033). There is no pull from the stands (above z 142, teleported to
  the boss) and no yell by Griniblix the Spectator 14395 at the pull. Mushgog's 1-in-6 Black Lotus 176589 at his death
  never appears. Their creature_ai_events rows (5, 7 and 4, vmangos's) are not the C++'s and do not run (ai_name
  empty).
- **`npc_kindal_moonweaver` 7956 and `npc_captured_sprite_darter` 7997, Freedom for All Creatures (2969).** With no
  C++:
  - accepting the quest starts no follow and no line, and does not shut the cage door;
  - opening the door does not set the 12 sprites running;
  - nobody counts the six saved or lost, so the quest can never be completed;
  - Kindal has no aggro lines, and her 10 s respawn is her template's 30 s;
  - the sprites have no Mana Burn.

Made by trt's `scripts/am1_modules.py`.
