# mod-miscellaneous (local only, not for the core)

Miscellaneous's C++ lives here and nowhere else (EPIC10's AM1, `handoff/manager-088`):
its files are gone from the core, with their lines in `src/scripts/CMakeLists.txt` and
`ScriptLoader.cpp`; the module registers their scripts under the names the world database gives.

Taken from the core:

- `src/scripts/miscellaneous/areatrigger_scripts.cpp`
- `src/scripts/miscellaneous/custom_exploration_triggers.cpp`
- `src/scripts/miscellaneous/feature_custom_spell_test.cpp`
- `src/scripts/miscellaneous/feature_gardening.cpp`
- `src/scripts/miscellaneous/gameobject_scripts.cpp`
- `src/scripts/miscellaneous/item_orb_of_draconic_energy.cpp`
- `src/scripts/miscellaneous/jewelcrafting.cpp`
- `src/scripts/miscellaneous/ptr.cpp`
- `src/scripts/miscellaneous/ptr.hpp`
- `src/scripts/miscellaneous/random_scripts_0.cpp`
- `src/scripts/miscellaneous/random_scripts_1.cpp`
- `src/scripts/miscellaneous/random_scripts_2.cpp`
- `src/scripts/miscellaneous/random_scripts_3.cpp`
- `src/scripts/world/boss_omen.cpp`
- `src/scripts/world/boss_omen.h`

## Chronoboon Displacer

`chronoboon_world_buffs.cpp` (moved out of the core's `Player`): the Chronoboon Displacer (83000) saves the 15 world
buffs of the character in `character_aura_suspended` and takes them off; the Supercharged one (83001) applies them again.
While a set is suspended, a PlayerScript (ON_UPDATE, every 3 minutes) strips the same buffs. The table belongs to the
module (created at registration, `data/sql/characters`); the core migration 20261217130000 that first made it stays in the
migration list so databases that applied it keep starting without an extra-migration warning.

## Honor rank title masker

The gossip script `title_masker` hides the honor rank title for 5 gold. The choice is the variable `IgnoreTitles` (1000) of
mod-player-state (`character_variables`; mod-player-state copies the old `characters`.`ignore_titles` = 1 rows in once);
`honor_rank_display.cpp` answers the core's `MCM_HOOK_PLAYER_HONOR_RANK_DISPLAY` and keeps the rank byte and the honor bar
as they are for such a character. Without mod-player-state loaded the choice is not saved.

## The switch

- **loaded**: its C++ runs, as before;
- **unloaded** (`module unload mod-miscellaneous` on a running server, or `mod-miscellaneous.Enable = 0` for the next
  start): the names find no script, and the core gives the creatures their `ai_name`.

Made by trt's `scripts/am1_modules.py`.
