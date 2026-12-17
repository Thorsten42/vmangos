# mod-spells-warrior

The Tortoise warrior spell scripts (`src/scripts/spells/spell_warrior.cpp` of the Tortoise core, 20 script
names) as a module for the MCM core. Needs core API minor 23 (minor 22 hooks plus the exports `Player::ApplySpellMod<int>` and `SpellEntry::GetCastTime`, added in the commit before the module) (the spell and aura script hooks
`OnEffectDamageCalculate`, `OnEffectExecuted`, `OnBeforeProc`, `OnThreatCalculate`).

Each script is the Tortoise body, with the Tortoise file and line above its struct. Changes against
Tortoise are only API shims: `optional` instead of `std::optional`, `CastCustomSpell` takes values
instead of pointers, `UNIT_STATE_CAN_NOT_REACT` for `UNIT_STAT_CAN_NOT_REACT`, and the helper
`ArmorReducedPercent` for `CalcArmorReducedDamage(victim, 100)` (see Differences).

## Scripts

| script name | spell ids | Tortoise file:line | status |
|---|---|---|---|
| `spell_warrior_bloodthirst` | 23881,23892-23894 | spell_warrior.cpp:80 | replaced stock |
| `spell_warrior_shield_slam` | 23922-23925,52315 | spell_warrior.cpp:95 | replaced stock |
| `spell_warrior_shield_specialization` | 23602 | spell_warrior.cpp:125 | ported |
| `spell_warrior_flurry` | 12966-12970 | spell_warrior.cpp:165 | ported |
| `spell_warrior_execute_trigger` | 20647 | spell_warrior.cpp:225 | ported |
| `spell_warrior_execute` | 5308,20658,20660-20662 | spell_warrior.cpp:234 | ported |
| `spell_warrior_warriors_wrath` | 21977 | spell_warrior.cpp:255 | ported |
| `spell_warrior_deep_wounds` | 12162,12850,12868 | spell_warrior.cpp:269 | ported |
| `spell_warrior_last_stand` | 12975 | spell_warrior.cpp:296 | ported |
| `spell_warrior_bloodrage` | 2687 | spell_warrior.cpp:310 | replaced stock |
| `spell_warrior_unbridled_wrath` | 12964 | spell_warrior.cpp:339 | ported |
| `spell_warrior_master_strike` | 54023 | spell_warrior.cpp:354 | ported |
| `spell_warrior_master_strike_polearm` | 54019 | spell_warrior.cpp:393 | ported |
| `spell_warrior_revenge` | 6572,6574,7379,11600-11601,25288 | spell_warrior.cpp:409 | ported |
| `spell_warrior_blood_drinker` | 51623-51625 | spell_warrior.cpp:434 | ported |
| `spell_warrior_defensive_tactics` | 51606-51608 | spell_warrior.cpp:450 | ported |
| `spell_warrior_intimidating_shout` | 5246 | spell_warrior.cpp:473 | replaced stock |
| `spell_warrior_sweeping_strikes` | 12292,18765 | spell_warrior.cpp:481 | replaced stock |
| `spell_warrior_retaliation` | 20230 | spell_warrior.cpp:542 | ported |
| `spell_adrift_strikes` | 51068 | spell_warrior.cpp:554 | ported |

20 of 20 ported, 5 of them replace a script of the same name that the core registers itself
(`src/scripts/spells/spell_warrior.cpp`): bloodthirst, shield_slam, bloodrage, intimidating_shout,
sweeping_strikes. Nothing is blocked.

## How the replacement works

The core runs `AddScripts()` first and the module loader after it (`ScriptMgr::LoadScripts`).
`Script::RegisterSelf` stores the script by script id (`m_scripts[id] = this`), so the module's script
for a name replaces the core's; no error is logged and the core object is simply dropped from the
table. No core change is needed. `mod-spells-warrior.Enable = 0` registers nothing, and the five stock
scripts stay bound.

The Tortoise names `spell_warrior_execute_trigger` / `spell_warrior_execute` / `spell_warrior_warriors_wrath`
differ from the core's `spell_warrior_execute_damage` / `_execute_dummy` / `_wrath`; the core names are not
used by any `spell_template.script_name` of the Tortoise world and stay as they are. The database
row `spell_druid_wrath` is not a warrior script and is not touched here.

## Hooks used and where the core fires them

| hook | scripts | call site (core, API minor 22) |
|---|---|---|
| `OnEffectDamageCalculate` | bloodthirst, shield_slam, execute_trigger, bloodrage | `Spell::EffectSchoolDMG` and the weapon damage handler in `SpellEffects.cpp`: fires for school damage and weapon damage effects only |
| `OnEffectExecuted` | master_strike, revenge | `Spell::HandleEffects` (`Spell.cpp`), after the effect handler; it is not called when `OnEffectExecute` returned false |
| `OnBeforeProc` | bloodrage | `Spell::DoAllEffectOnTarget`, before heal, damage and dispel procs |
| `OnThreatCalculate` | defensive_tactics | `ThreatManager.cpp` threat calculation, for every aura effect of the hated unit |
| `OnEffectExecute`, `OnCheckTarget`, aura `OnProc`, `OnHolderInit`, `OnAfterApply` | the rest | existing hooks |

## Differences from Tortoise that live in the core

- `SpellCaster::CalcArmorReducedDamage` truncates and does not apply `SPELL_AURA_MOD_IGNORE_TARGET_ARMOR`;
  Tortoise rounds and applies it. Sweeping Strikes and Adrift Strikes divide by it, so they can differ by a
  point of damage against armored targets. Not changed here.
- The hooks fire only where listed above: a script that relies on `OnEffectDamageCalculate` for a spell
  whose effect is neither school damage nor weapon damage in the spell data does nothing (Bloodrage effect 2
  must be a school damage effect in the world's `spell_template`, as in Tortoise).

## Checks

Release build of the module library against this branch; each struct re-read against the Tortoise lines
named above. No server run.
