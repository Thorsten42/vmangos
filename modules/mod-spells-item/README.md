# mod-spells-item

The Tortoise item spell scripts (`src/scripts/spells/spell_item.cpp` of the Tortoise core, 75 script names)
as a module for the MCM core. Needs core API minor 24 or later (the spell and aura script hooks of minor 22,
among them `OnEffectDamageCalculate` and `OnEffectExecuted`).

The file is long, so the module is split by item group into several translation units; each builds fast and
the shared enums and helpers of the Tortoise file (spell_item.cpp:5-167) are in `src/mod_spells_item.h`.

| source file | Tortoise lines | content |
|---|---|---|
| `mod_spells_item_procs_a.cpp` | 169-490 | tier and set bonus proc auras, Endless Bond, Whispers of Aln, Pysan items |
| `mod_spells_item_procs_b.cpp` | 491-729 | Dreamwalker, Earthshatterer, Ten Storms and other set procs, Impending Doom |
| `mod_spells_item_gadgets.cpp` | 730-1001 | Elune's Candle, first aid, Gnomish Death Ray, deviate fish, transporters |
| `mod_spells_item_quest.cpp` | 1002-1267 | check-cast item spells, Jubling cooldown, Qiraji battle tank, Ashbringer, field sampling |
| `mod_spells_item_summons.cpp` | 1268-1402 | summon items (target dummies, shredder, gargoyle, Umi's Yeti, jumper cables) |
| `mod_spells_item_misc.cpp` | 1403-1502 | Jewel of Wild Magics, Loop of Infused Renewal, Sayge's fortunes, Moonwhisper beads |

Each script is the Tortoise body, with the Tortoise file and line above its struct. Changes against Tortoise
are only API shims, listed under Differences.

## Scripts

The spell ids are the `spell_template.script_name` rows of the Tortoise world (a count in brackets where the
list is long). `replaces core` means the core registers the same script name; the module loads after the core,
so the module's script is the one bound (with `mod-spells-item.Enable = 0` the core's stays).

| script name | spell ids | Tortoise file:line | status | source file |
|---|---|---|---|---|
| `spell_item_persistent_shield` | 26467 (1) | spell_item.cpp:169 | ported | procs_a |
| `spell_item_oracle_healing_bonus` | 26169 (1) | spell_item.cpp:182 | ported | procs_a |
| `spell_item_greater_heal_t3` | 28809 (1) | spell_item.cpp:195 | ported | procs_a |
| `spell_item_corrupted_healing` | 23401 (1) | spell_item.cpp:204 | ported | procs_a |
| `spell_item_vial_of_potent_venoms` | 45417 (1) | spell_item.cpp:216 | ported | procs_a |
| `spell_item_bonus_healing` | 45842 (1) | spell_item.cpp:230 | ported | procs_a |
| `spell_item_wolfshead_helm` | 17770 (1) | spell_item.cpp:244 | ported | procs_a |
| `spell_item_endless_bond` | 58124 (1) | spell_item.cpp:255 | ported | procs_a |
| `spell_item_endless_bond_target` | 58126 (1) | spell_item.cpp:297 | ported | procs_a |
| `spell_item_whispers_of_aln` | 58231 (1) | spell_item.cpp:313 | ported | procs_a |
| `spell_item_cacophony_of_knowledge` | 58232 (1) | spell_item.cpp:370 | ported | procs_a |
| `spell_item_trifang_shredders` | 58185 (1) | spell_item.cpp:389 | ported | procs_a |
| `spell_item_will_of_the_chieftain` | 58131 (1) | spell_item.cpp:415 | ported | procs_a |
| `spell_item_pysans_wrath` | 58135 (1) | spell_item.cpp:443 | ported | procs_a |
| `spell_item_wild_thrash` | 58137 (1) | spell_item.cpp:464 | ported | procs_a |
| `spell_item_dreamwalker_healing_touch` | 28719 (1) | spell_item.cpp:491 | ported | procs_b |
| `spell_item_healing_touch_refund` | 28847 (1) | spell_item.cpp:504 | ported | procs_b |
| `spell_item_dreamwalker_rejuvenation` | 28716 (1) | spell_item.cpp:513 | ported | procs_b |
| `spell_item_dreamwalker_regrowth` | 28744 (1) | spell_item.cpp:536 | ported | procs_b |
| `spell_item_holy_power` | 28789,51821 (2) | spell_item.cpp:548 | ported | procs_b |
| `spell_item_earthshatterer_t3` | 18350 (1) | spell_item.cpp:561 | ported | procs_b |
| `spell_item_earthshatterer_t3_aura` | 28820 (1) | spell_item.cpp:579 | ported | procs_b |
| `spell_item_totemic_power` | 28823 (1) | spell_item.cpp:590 | ported | procs_b |
| `spell_item_lesser_healing_wave_relic` | 28849 (1) | spell_item.cpp:603 | ported | procs_b |
| `spell_item_ten_storms_lightning_shield` | 23551,23552 (2) | spell_item.cpp:612 | ported | procs_b |
| `spell_item_mana_surge` | 23572 (1) | spell_item.cpp:624 | ported | procs_b |
| `spell_item_unrelenting_strikes` | 49368 (1) | spell_item.cpp:637 | ported | procs_b |
| `spell_item_purging_flames` | 44074 (1) | spell_item.cpp:648 | ported | procs_b |
| `spell_item_opportunistic_strike` | 44072 (1) | spell_item.cpp:663 | ported | procs_b |
| `spell_item_wild_regeneration` | 44070 (1) | spell_item.cpp:678 | ported | procs_b |
| `spell_item_impending_doom` | 44080 (1) | spell_item.cpp:693 | ported | procs_b |
| `spell_item_elunes_candle` | 26374 (1) | spell_item.cpp:730 | ported | gadgets |
| `spell_item_first_aid` | 746,1159,3267,3268,7926,7927,10838,10... (18) | spell_item.cpp:751 | ported | gadgets |
| `spell_item_gnomish_death_ray` | 13278 (1) | spell_item.cpp:760 | ported | gadgets |
| `spell_item_gnomish_death_ray_periodic` | 13493 (1) | spell_item.cpp:780 | ported | gadgets |
| `spell_deviate_fish` | 8063 (1) | spell_item.cpp:810 | replaces core | gadgets |
| `spell_cooked_deviate_fish` | 8213 (1) | spell_item.cpp:834 | replaces core | gadgets |
| `spell_noggenfogger_elixir` | 16589 (1) | spell_item.cpp:856 | replaces core | gadgets |
| `spell_net_o_matic` | 13120 (1) | spell_item.cpp:880 | ported | gadgets |
| `spell_test_fetid_skull` | 17271 (1) | spell_item.cpp:903 | ported | gadgets |
| `spell_cannibalize` | 20577 (1) | spell_item.cpp:921 | replaces core | gadgets |
| `spell_goblin_bomb_dispenser` | 23134 (1) | spell_item.cpp:935 | ported | gadgets |
| `spell_gadgetzan_transporter` | 23448,23453 (2) | spell_item.cpp:954 | ported | gadgets |
| `spell_item_everlook_transporter` | 23442 (1) | spell_item.cpp:984 | ported | gadgets |
| `spell_kodo_kombobulator` | 18153 (1) | spell_item.cpp:1002 | replaces core | quest |
| `spell_melodious_rapture` | 21050 (1) | spell_item.cpp:1013 | ported | quest |
| `spell_purify_and_place_food` | 16072 (1) | spell_item.cpp:1025 | replaces core | quest |
| `spell_item_self_target_learn_spell` | 12775,46231 (2) | spell_item.cpp:1033 | ported | quest |
| `spell_item_war_mode` | 50029 (1) | spell_item.cpp:1048 | ported | quest |
| `spell_item_sunnyglade_spider` | 45873 (1) | spell_item.cpp:1057 | ported | quest |
| `spell_item_linkens_boomerang` | 15712 (1) | spell_item.cpp:1080 | ported | quest |
| `spell_item_scorpid_surprise` | 6410 (1) | spell_item.cpp:1094 | ported | quest |
| `spell_item_brittle_armor` | 29284 (1) | spell_item.cpp:1105 | ported | quest |
| `spell_item_mercurial_shield` | 29286 (1) | spell_item.cpp:1117 | ported | quest |
| `spell_item_brittle_armor_remove_stack` | 24590 (1) | spell_item.cpp:1129 | ported | quest |
| `spell_item_mercurial_shield_remove_stack` | 26465 (1) | spell_item.cpp:1140 | ported | quest |
| `spell_item_cannon_fire` | 24731 (1) | spell_item.cpp:1151 | ported | quest |
| `spell_item_jubling_cooldown` | 23852 (1) | spell_item.cpp:1163 | ported | quest |
| `spell_summon_black_qiraji_battle_tank` | 26656 (1) | spell_item.cpp:1176 | replaces core | quest |
| `spell_item_aq40_battle_tank` | 25863,25953,26054,26055,26056 (5) | spell_item.cpp:1214 | blocked: needs core hook `SpellScript::OnCheckMount(Spell*)` returning `optional<SpellCastResult>` (Spell::CheckCast mount check for the AQ40 mount spells) | - |
| `spell_discombobulate` | 4060 (1) | spell_item.cpp:1229 | replaces core | quest |
| `spell_ashbringer` | 28282 (1) | spell_item.cpp:1238 | replaces core | quest |
| `spell_tanaris_field_sampling` | 11759,11760,11761 (3) | spell_item.cpp:1260 | replaces core | quest |
| `spell_target_dummy` | 4071,4072,19805 (3) | spell_item.cpp:1268 | replaces core | summons |
| `spell_chained_essence_of_eranikus` | 12766 (1) | spell_item.cpp:1281 | replaces core | summons |
| `spell_alterac_shredder` | 21544,21565 (2) | spell_item.cpp:1302 | ported | summons |
| `spell_rockwing_gargoyle` | 16381 (1) | spell_item.cpp:1313 | ported | summons |
| `spell_release_umis_yeti` | 17166 (1) | spell_item.cpp:1323 | replaces core | summons |
| `spell_vanquished_tentacle_of_cthun` | 26391 (1) | spell_item.cpp:1363 | replaces core | summons |
| `spell_goblin_jumper_cables` | 8342 (1) | spell_item.cpp:1375 | replaces core | summons |
| `spell_goblin_jumper_cables_xl` | 22999 (1) | spell_item.cpp:1389 | replaces core | summons |
| `spell_jewel_of_wild_magics` | 51012 (1) | spell_item.cpp:1403 | ported | misc |
| `spell_loop_of_infused_renewal` | 51022 (1) | spell_item.cpp:1414 | ported | misc |
| `spell_sayges_dark_fortune` | 23735,23736,23737,23738,23766,23767,2... (8) | spell_item.cpp:1453 | ported | misc |
| `spell_moonwhisper_bundle_of_beads` | 37098 (1) | spell_item.cpp:1489 | ported | misc |

Counts: 75 names, 74 registered (58 new, 16 replace a core script), 1 blocked.

## Unused names

`item_radio` (item 51021, Speedy's Jukebox) and `item_temporal_bronze_disc` (item 80008) are `item_template`
script names that no Tortoise source defines (the Tortoise server logs `Script not found` for both). They are
not part of `spell_item.cpp`, so there is nothing to port; they stay documented here as unused names, not
dropped, and need either a DB `script_name` clear or a script defined by the item owner.

## Differences from Tortoise that live in the core

- `optional` instead of `std::optional`; `return {}` instead of `std::nullopt`.
- `Modifier::m_amount` is a float in the core: `std::max` in `spell_item_impending_doom` gets an `int32` cast.
- `SpellEntry::IsFitToFamilyMask(uint64(1) << 36)` for Tortoise's `CF_PALADIN_SEAL_OF_RIGHTEOUSNESS`: the core's
  `ClassFlag` enum lacks that bit (Pysan's Wrath active seal).
- `CastCustomSpell` of the core has no extra bool before the original caster guid (Pysan seal trigger).
- `Spell::GetTotalEffectDamage()` (Wild Thrash) and `Spell::ClearSelfContainer()` (Alterac shredder) are not in
  the core and `m_damage` / `m_selfContainer` are protected: `SpellAccess` in `mod_spells_item.h` reads them
  through member pointers named via a derived class; no core change.
- `spell_item_jubling_cooldown`: the core has no `AddSpellAndCategoryCooldowns(spell, itemId)`. The module reads the
  cooldown of spell 23851 from item 19462's `Spells[]` and passes it to `AddCooldown` as forced duration;
  the item's category cooldown is not applied (the core's `AddCooldown` takes the category from the spell entry).

## Blocked

- `spell_item_aq40_battle_tank` (spells 25863, 25953, 26054, 26055, 26056): needs a new hook
  `SpellScript::OnCheckMount(Spell*)` returning `optional<SpellCastResult>`, called from the mount check of
  `Spell::CheckCast`. The core has no such hook; the script is not registered.

## Checks

Release build of the module library against this branch; each struct is the Tortoise text with only the shims
above. No server run.

