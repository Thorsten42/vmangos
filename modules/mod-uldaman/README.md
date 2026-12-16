# mod-uldaman (local only, not for the core)

Uldaman's C++ lives here and nowhere else (EPIC10's AM1, `handoff/manager-091`, then AM2 for the rest):
its files are gone from the core, with their lines in `src/scripts/CMakeLists.txt` and
`ScriptLoader.cpp` (the whole Uldaman folder under `src/scripts/dungeons` left the core, so the module holds
the whole of map 70's C++); the module registers their scripts under the names the world database gives.

Taken from the core:

- `src/scripts/dungeons/uldaman/boss_ironaya.cpp`
- `src/scripts/dungeons/uldaman/uldaman_creatures.cpp`
- AM2, `git mv` from 1181dev `23401f60` into the namespace `mod_uldaman` (the header too, for the edge; no
  out-of-class members force it), four files: `uldaman.h`, `instance_uldaman.cpp` (the instance),
  `boss_archaedas.cpp` (Archaedas, his minions, `event_awaken_archaedas`), `uldaman.cpp` (the Keystone
  `go_keystone_chamber`, `event_awaken_stone_keeper`, `spell_uldaman_awaken_vault_warder`). The loader calls
  `AddSC_instance_uldaman`, `AddSC_uldaman` and `AddSC_boss_archaedas` after the two AM1 ones; the module
  registers 11 names in all (4 before).

## The switch

- **loaded**: its C++ runs, as before;
- **unloaded** (`module unload mod-uldaman` on a running server, or `mod-uldaman.Enable = 0` for the next
  start): the names find no script, and the core gives the creatures their `ai_name`.

## Module off

With the module unloaded the map (70) has no instance script; the core gives it a `GenericInstanceData` and the
creatures run A11's rows. Lost with the C++: Ironaya's stone sleep and the Seal of Khaz'Mul (the Keystone opens
nothing), the Stone Keepers (the altar wakes nobody, Temple Door 124367 stays shut), Archaedas (the altar wakes
nobody; he and his 54 minions stay statues, he cannot be fought), The Ancient Vault 124369 (stays locked: the Lore
Keeper, the Discs of Norgannon and the Ancient Treasure Chest behind it are out of reach) and the Vault Warders'
2-target spell script. The save layout loads both ways (slot index = type for 0-2). The full list, covered and not
covered, is `docs/am2-uldaman-module-move-spec.md` ("What module off means for the map") and
`docs/am2-uldaman-module-off-findings.md` in the trt repo.

Made by trt's `scripts/am1_modules.py` (AM1); the AM2 move was by hand, from `docs/am2-uldaman-module-move-spec.md`.
