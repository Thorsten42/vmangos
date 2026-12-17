# mod-spells-paladin

The Tortoise paladin spell scripts (`src/scripts/spells/spell_paladin.cpp` of the Tortoise core, 30 script
names) as a module for the MCM core. Needs core API minor 22 (spell hooks) plus the export of
`Spells::GetSpellSpecific` (commit "exports: paladin", MCM_API_MINOR is bumped on merge).

Each script is the Tortoise body, with the Tortoise file and line above its struct. Changes against
Tortoise are only API shims: `optional` instead of `std::optional`, the cooldown map of the core
(`SpellCaster::GetCooldownMap`, `RemoveSpellCooldown(SpellEntry const*, bool)`, `AddCooldown` with a
forced duration in ms) instead of `GetSpellCooldownMap` / `HasSpellCooldown` / `AddSpellCooldown`
(holy shock cooldown reset, shield specialization).

## Scripts

| script name | spell ids | Tortoise file:line | status |
|---|---|---|---|
| `spell_paladin_invulnerability_forbearance` | 498,642,1020,1022,5573,5599,10278 | spell_paladin.cpp:213 | ported |
| `spell_paladin_hammer_of_wrath` | 24239,24274-24275 | spell_paladin.cpp:222 | replaced stock |
| `spell_paladin_judgement_of_command` | 20467,20963-20966 | spell_paladin.cpp:236 | ported |
| `spell_paladin_judgement_of_command_dummy` | 20425,20961-20962,20967-20968 | spell_paladin.cpp:252 | replaced stock |
| `spell_paladin_judgement_of_the_crusader` | 20188,20300-20303,21183 | spell_paladin.cpp:276 | blocked: needs core API Player::CastItemCombatSpell(Unit*, WeaponAttackType, float chanceMultiplier) (core overload has no multiplier) |
| `spell_paladin_holy_shock` | 20473,20929-20930,51786 | spell_paladin.cpp:335 | replaced stock |
| `spell_paladin_holy_strike` | 678-680,1866,2495,5569,10332-10333 | spell_paladin.cpp:385 | ported |
| `spell_paladin_mending_light` | 51324,51875-51881 | spell_paladin.cpp:415 | blocked: needs core API Spell::GetTotalEffectHealing() const and Spell::SetTotalEffectHealing(float) (Spell::m_healing is protected) |
| `spell_paladin_crusader_strike` | 2537,8823-8824,10336-10337 | spell_paladin.cpp:514 | ported |
| `spell_paladin_judgement` | 20271 | spell_paladin.cpp:546 | ported |
| `spell_paladin_conviction_seals` | 20375,20915,20918-20920 | spell_paladin.cpp:580 | ported |
| `spell_paladin_sanctified_command` | 45954-45955 | spell_paladin.cpp:596 | ported |
| `spell_paladin_eye_for_an_eye` | 9799,25988 | spell_paladin.cpp:632 | ported |
| `spell_paladin_improved_lay_on_hands` | 20234-20235 | spell_paladin.cpp:640 | ported |
| `spell_paladin_seal_of_righteousness` | 20154,20287-20293,21084,25713,25715,25727-25742 | spell_paladin.cpp:651 | ported |
| `spell_paladin_blessed_strikes` | 51317-51321 | spell_paladin.cpp:694 | ported |
| `spell_paladin_vengeance` | 20050,20052-20055 | spell_paladin.cpp:714 | ported |
| `spell_paladin_righteous_defense` | 51328-51330 | spell_paladin.cpp:737 | ported |
| `spell_paladin_judgement_of_light_wisdom` | 20185-20186,20267,20341-20346,20354-20355,51751-51752 | spell_paladin.cpp:753 | ported |
| `spell_paladin_reckoning` | 20178 | spell_paladin.cpp:803 | replaced stock |
| `spell_paladin_flash_of_light` | 19750,19939-19943,51743 | spell_paladin.cpp:827 | ported |
| `spell_paladin_seal_of_fury_proc` | 20231,20415-20418 | spell_paladin.cpp:853 | ported |
| `spell_paladin_illumination` | 20210,20212-20215 | spell_paladin.cpp:871 | ported |
| `spell_paladin_consecration` | 20116,20922-20924,26573 | spell_paladin.cpp:902 | ported |
| `spell_paladin_daybreak_heal` | 50931 | spell_paladin.cpp:928 | ported |
| `spell_paladin_daybreak_proc` | 51322 | spell_paladin.cpp:936 | ported |
| `spell_paladin_repentance_passive` | 51362 | spell_paladin.cpp:954 | ported |
| `spell_paladin_repent` | 51360,51561-51562 | spell_paladin.cpp:996 | ported |
| `spell_paladin_improved_devotion_aura` | 27850 | spell_paladin.cpp:1022 | ported |
| `spell_paladin_shield_specialization` | 20148-20150 | spell_paladin.cpp:1060 | ported |

28 of 30 ported (4 of them replace a script of the same name that the core registers itself in
`src/scripts/spells/spell_paladin.cpp`: hammer_of_wrath, holy_shock, judgement_of_command_dummy,
reckoning), 2 blocked. The two blocked scripts are not registered (their spell ids find no script).
`spell_paladin_judgement_of_light_wisdom` is one name with a spell and an aura part, both ported.
