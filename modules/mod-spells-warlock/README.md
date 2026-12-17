# mod-spells-warlock

The Tortoise warlock spell scripts (`src/scripts/spells/spell_warlock.cpp` of the Tortoise core, 37 spell/aura
script names plus one GameObjectAI) as a module for the MCM core. Needs core API minor 37 (spell hooks of minor 22,
the export of `rand_chance`, AuraScript::OnCastSpeedChanged of minor 37 for rapid_deterioration).

Each script is the Tortoise body, with the Tortoise file and line above its struct. Changes against Tortoise are
only API shims: `optional` instead of `std::optional`, `CalculateSpellEffectValue` instead of `CalculateSpellDamage`,
`RemoveSpellCooldown(SpellEntry const*)`, `IsSpellReady` instead of `HasSpellCooldown`, `SetStatInt32Value` instead
of the protected `Unit::SetStat`, and a spell-id match for the Tortoise-only mask bit CF_WARLOCK_DARK_HARVEST.
`mod-spells-warlock.Enable = 0` registers nothing and leaves the core's own warlock scripts bound.

## Scripts

| script name | spell ids | Tortoise file:line | status |
|---|---|---|---|
| `spell_warlock_fire_shield` | 2947,8316-8317,11770-11771 | spell_warlock.cpp:467 | ported |
| `spell_warlock_conflagrate` | 17962,18930-18932 | spell_warlock.cpp:475 | replaces core |
| `spell_warlock_curse_of_agony` | 980,1014,6217,11711-11713 | spell_warlock.cpp:513 | ported (spell+aura) |
| `spell_warlock_malediction_trigger` | 52670 | spell_warlock.cpp:552 | ported |
| `spell_warlock_malediction_curse` | 702,704,1108,1490,1714,6205,7646,7658 and others (18) | spell_warlock.cpp:577 | ported |
| `spell_warlock_life_tap` | 1454-1456,11687-11689 | spell_warlock.cpp:603 | replaces core |
| `spell_warlock_demonic_sacrifice` | 18788-18792 | spell_warlock.cpp:658 | replaces core (core hook AuraScript::OnCharmStateChanged, API minor 59: a sacrifice buff goes when the warlock charms a demon; the sacrifice part equals the core's `WarlockDemonicSacrificeScript`, which stays in the core) |
| `spell_warlock_drain_soul` | 1120,8288-8289,11675,51687 | spell_warlock.cpp:690 | ported |
| `spell_warlock_drain_life` | 689,699,709,7651,11699-11700 | spell_warlock.cpp:701 | ported |
| `spell_warlock_hellfire` | 1949,11683-11684 | spell_warlock.cpp:717 | ported |
| `spell_warlock_enslave_demon` | 1098,11725-11726,20882,51689,51703,53222 | spell_warlock.cpp:745 | ported (spell+aura); data caveat: spell 46024 Avoidance uses Tortoise-only aura ids 194/230 that this core lacks |
| `spell_warlock_enslave_demon_break_early` | 52377 | spell_warlock.cpp:846 | ported |
| `spell_warlock_soothing_kiss` | 6360,7813,11784-11785 | spell_warlock.cpp:861 | ported |
| `spell_warlock_dark_harvest` | 52550-52552 | spell_warlock.cpp:883 | ported (CF_WARLOCK_DARK_HARVEST mask bit absent: matched by spell id) |
| `spell_warlock_death_coil` | 6789,17925-17926 | spell_warlock.cpp:1040 | ported |
| `spell_warlock_soul_entrapment` | 51706-51708 | spell_warlock.cpp:1052 | ported |
| `spell_warlock_rapid_deterioration` | 52555-52556 | spell_warlock.cpp:1105 | ported (core hook AuraScript::OnCastSpeedChanged, API minor 37) |
| `spell_warlock_unleashed_potential` | 51721-51723 | spell_warlock.cpp:1201 | ported |
| `spell_warlock_unleashed_potential_effect` | 51718-51720 | spell_warlock.cpp:1180 | ported |
| `spell_warlock_felstone` | 51697 | spell_warlock.cpp:1212 | ported |
| `spell_warlock_funnels` | 755,1941,3698-3700,11693-11694 and others (10) | spell_warlock.cpp:1248 | ported |
| `spell_warlock_create_healthstone` | 5699,6201-6202,11729-11730,27230 | spell_warlock.cpp:1379 | replaces core |
| `spell_warlock_pyroclasm` | 18073,18096 | spell_warlock.cpp:1417 | ported |
| `spell_warlock_shadow_vulnerability` | 17793,17796,17801-17803 | spell_warlock.cpp:1448 | ported |
| `spell_warlock_cheat_death` | 28845 | spell_warlock.cpp:1469 | ported |
| `spell_warlock_consequences` | 18119-18123,52630 and others (7) | spell_warlock.cpp:1481 | ported |
| `spell_warlock_soul_siphon` | 18371,52558-52560 | spell_warlock.cpp:1492 | ported |
| `spell_warlock_curse_of_doom` | 603 | spell_warlock.cpp:1494 | ported |
| `spell_warlock_ritual_of_summoning` | 698 | spell_warlock.cpp:1507 | replaces core |
| `spell_warlock_curse_of_idiocy` | 1010 | spell_warlock.cpp:1535 | replaces core (spell+aura) |
| `spell_warlock_devour_magic` | 19505,19731,19734,19736 | spell_warlock.cpp:1592 | replaces core (core hook SpellScript::OnSuccessfulSpecificDispel, API minor 59: the heal per dispelled aura; the core's `WarlockDevourMagicScript` heals once per dispel and stays in the core) |
| `spell_warlock_inferno` | 1122,24670 | spell_warlock.cpp:1616 | replaces core |
| `spell_warlock_summon_felguard` | 30146 | spell_warlock.cpp:1626 | ported (Unit::SetStat is protected: SetStatInt32Value used) |
| `spell_warlock_summon_doomguard` | 18541,18662 | spell_warlock.cpp:1637 | ported |
| `spell_warlock_demon_gate` | 45908 | spell_warlock.cpp:1645 | ported |
| `go_warlock_demon_gate` | GO 1000512 Demon Gate | spell_warlock.cpp:1670 | ported (GameObjectAI) |
| `spell_warlock_ritual_of_doom` | 18540 | spell_warlock.cpp:1685 | ported (HasSpellCooldown -> !IsSpellReady) |
| `spell_warlock_power_overwhelming` | 51714 | spell_warlock.cpp:1722 | ported |

38 registrations by the module (37 spell/aura names + the GameObjectAI): 30 new, 8 replace a script of the same
name that the core registers itself (conflagrate, life_tap, create_healthstone, ritual_of_summoning,
curse_of_idiocy, inferno, and since API minor 59 demonic_sacrifice and devour_magic). None blocked. The core's own
demonic_sacrifice and devour_magic scripts stay in the core (bound again with the module off) until the module ones are
proven equal on a server: Demonic Sacrifice casts the same buff per demon entry; Devour Magic heals once for each dispelled
aura instead of once per dispel (Devour Magic dispels one aura, so the result is the same).
