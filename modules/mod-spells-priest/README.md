# mod-spells-priest

The Tortoise priest spell scripts (`src/scripts/spells/spell_priest.cpp` of the Tortoise core, 17 script
names) as a module for the MCM core. Needs core API minor 22 (spell and aura script hooks) and the
exports added by minor 23.

Each script is the Tortoise body, with the Tortoise file and line above its struct. The only change against
Tortoise is the API shim `optional` instead of `std::optional`.

## Scripts

| script name | spell ids | Tortoise file:line | status |
|---|---|---|---|
| `spell_priest_power_word_shield` | 17,592,600,3747,6065-6066,10898-10901,27607 | spell_priest.cpp:366 (spell) / 357 (aura) | replaced stock |
| `spell_priest_holy_nova` | 15237,15430-15431,23455,23458-23459,27799-27801,27803-27805 | spell_priest.cpp:397 | replaced stock |
| `spell_priest_chastise` | 51478-51480 | spell_priest.cpp:424 | ported |
| `spell_priest_inspiration` | 14892,15362-15365 | spell_priest.cpp:472 | ported |
| `spell_priest_book_of_prayer` | 52943-52944 | spell_priest.cpp:485 | ported |
| `spell_priest_vampiric_embrace` | 15286 | spell_priest.cpp:518 | ported |
| `spell_priest_touch_of_weakness_trigger` | 28598 | spell_priest.cpp:548 | ported |
| `spell_priest_pain_spike` | 45555,57701,57704,57707 | spell_priest.cpp:574 | blocked: needs `Spell::GetTotalEffectDamage()` (Tortoise Spell.h:590, returns `m_damage`, which is protected in this core and has no accessor) |
| `spell_priest_shadow_mend` | 45554 | spell_priest.cpp:610 | ported |
| `spell_priest_enlighten` | 51475 | spell_priest.cpp:640 | ported |
| `spell_priest_enlighten_link` | 51476 | spell_priest.cpp:702 | ported |
| `spell_priest_shadowguard` | 18137,19308-19312 | spell_priest.cpp:724 | ported |
| `spell_priest_blessed_recovery` | 27811,27815-27816 | spell_priest.cpp:750 | ported |
| `spell_priest_lightwell` | 724 | spell_priest.cpp:768 | ported |
| `spell_priest_elunes_grace` | 2651,19289,19291-19293 | spell_priest.cpp:811 | ported |
| `spell_champion_buff` | (Tortoise champion spells) | spell_priest.cpp:822 | blocked: needs Player::GetChampionGUID, Player::SetChampion and the champion state they read; the core has no champion feature |
| `spell_proclaim_champion` | (Tortoise champion spells) | spell_priest.cpp:845 | blocked: needs Player::SetChampion / Player::GetChampionGUID (same champion feature) |

14 of 17 ported, 2 of them replace a script of the same name that the core registers itself
(`src/scripts/spells/spell_priest.cpp`): power_word_shield, holy_nova. 3 blocked: pain_spike (the one missing accessor above) and the two champion
scripts (deprecated in Tortoise patch 1.18.1), which need a Player champion API the core does not have.
The core's own `spell_priest_touch_of_weakness` stays registered (the Tortoise world uses the name
`spell_priest_touch_of_weakness_trigger` for spell 28598, ported here).

## Hooks used

| hook | scripts |
|---|---|
| `OnTargetMapFilled` | holy_nova |
| `OnAfterHeal`, `OnEffectHealCalculate` | shadow_mend |
| `AddPrecastSpell`, `AddTriggeredSpell`, `Aura::GetInitialAbsorbAmount` | power_word_shield, holy_nova |
| `OnCheckCast`, `OnAfterHit`, `OnHit`, `OnEffectExecute`, `OnCast` | existing hooks |
| aura `OnCheckProc`, `OnProc`, `OnAfterApply`, `OnHolderInit` | existing hooks |

## Checks

Release build of the module library against this branch; each struct re-read against the Tortoise lines
named above. No server run.
