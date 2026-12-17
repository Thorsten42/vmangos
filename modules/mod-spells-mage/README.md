# mod-spells-mage

The Tortoise mage spell scripts (`src/scripts/spells/spell_mage.cpp` of the Tortoise core, 24 script
names) as a module for the MCM core. Needs core API minor 31 (brilliance_aura: `Player::GetManaRegen`; the spell and aura script hooks of minor 22,
among them `OnPeriodicDamageBeforeDeal`, `OnPeriodicDamageAfterDeal`, `OnPeriodicTick`, and
`Aura::GetInitialAbsorbAmount`).

Each script is the Tortoise body, with the Tortoise file and line above its struct. Changes against
Tortoise are only API shims: `optional` instead of `std::optional`, `UI64LIT(1)` as `uint64(1)`, `Modifier::m_amount` is a float in the core (int32 in Tortoise), so the two integer `std::max` uses cast it to int32 first, and the
two differences listed under Differences (cold snap, arcane rupture buff).

## Scripts

| script name | spell ids | Tortoise file:line | status |
|---|---|---|---|
| `spell_mage_arcane_missiles` | 5143-5145,8416-8417,10211-10212,15735,15790,22272,25345,51184 | spell_mage.cpp:113 | ported |
| `spell_mage_cold_snap` | 12472 | spell_mage.cpp:121 | replaced stock (cooldown container shim) |
| `spell_mage_magic_absorption` | 29441,29444-29447 | spell_mage.cpp:148 | ported |
| `spell_mage_master_of_elements` | 29074-29076 | spell_mage.cpp:164 | ported |
| `spell_mage_ignite` | 11119-11120,12654,12846-12848 | spell_mage.cpp:181 | replaced stock |
| `spell_mage_mana_shield` | 1463,8494-8495,10191-10193,17740-17741 | spell_mage.cpp:318 | ported |
| `spell_mage_combustion` | 11129 | spell_mage.cpp:345 | ported |
| `spell_mage_resonance_cascade` | 51262,51987-51990 | spell_mage.cpp:369 | ported |
| `spell_mage_arcane_instability` | 15058-15060 | spell_mage.cpp:411 | ported |
| `spell_mage_improved_blizzard` | 11185,12487-12488 | spell_mage.cpp:435 | ported |
| `spell_mage_icicles` (spell and aura) | 51991,51995,51997,52516 | spell_mage.cpp:479,490 | ported |
| `spell_mage_icicles_root` | 51993 | spell_mage.cpp:562 | ported |
| `spell_mage_flash_freeze` | 51999,52501 | spell_mage.cpp:582 | ported |
| `spell_mage_clear_resist_state` | 51933-51936 | spell_mage.cpp:613 | ported |
| `spell_mage_arcane_rupture` | 51949-51954 | spell_mage.cpp:622 | ported |
| `spell_mage_evocation` | 12051 | spell_mage.cpp:641 | ported |
| `spell_mage_arcane_rupture_buff` | 52502 | spell_mage.cpp:652 | ported (extra modifier tracked in the module) |
| `spell_mage_arcane_power` | 12042 | spell_mage.cpp:678 | ported |
| `spell_mage_arcane_meditation` | 18462-18464 | spell_mage.cpp:761 | ported |
| `spell_mage_brilliance_aura` | 45408 | spell_mage.cpp:788 | ported (core `Player::GetManaRegen()` and public `GetRegenMPPerSpirit` on Player, API minor 31) |
| `spell_mage_amplify_dampen_magic` | 604,1008 | spell_mage.cpp:843 | ported |
| `spell_mage_amplify_dampen_magic_aura` | 8450-8451,8455,10169 | spell_mage.cpp:900 | ported |
| `spell_mage_magic_attunement` | 11247 | spell_mage.cpp:918 | ported |

24 of 24 names registered (counting `spell_mage_icicles` once, spell and aura script on one name); 2 replace
the script of the same name that the core registers itself (`src/scripts/spells/spell_mage.cpp`): cold_snap,
ignite. None blocked.

## How the replacement works

The core runs `AddScripts()` first and the module loader after it. `Script::RegisterSelf` stores the script
by script id, so the module's script for a name replaces the core's. `mod-spells-mage.Enable = 0` registers
nothing, and the two stock scripts stay bound. The core's `spell_mage_combustion_buff` / `_combustion_proc`
are not used by any Tortoise `spell_template.script_name` and stay as they are.

## Differences from Tortoise

- Cold Snap: Tortoise copies a `SpellCooldowns` map (`GetSpellCooldownMap`); the core keeps a
  `CooldownContainer` (`GetCooldownMap`). The module collects the matching Mage frost spells while
  iterating and calls `RemoveSpellCooldown` afterwards, because the call erases from the container.
- Arcane Rupture Buff: Tortoise stores the additional damage `SpellModifier` on the aura
  (`Aura::AddExtraSpellModifier`) and the aura unapply removes it. The core has no such member; the module
  keeps an `Aura* -> SpellModifier*` map and removes the modifier in `OnAfterApply(aura, false)`.
  The same modifier count and values as Tortoise.
- Ignite state (`s_igniteContributions`) and the resonance cascade counters are process statics as in Tortoise.

## Hooks used

`OnPeriodicDamageBeforeDeal` and `OnPeriodicDamageAfterDeal` (ignite), `OnManaAbsorb` and
`Aura::GetInitialAbsorbAmount` (mana shield), `OnPeriodicCalculateAmount`, `OnPeriodicTickEnd`, `OnAuraInit`,
`OnPeriodicDummy`, `OnPeriodicTrigger`, `OnAfterApply`, `OnCheckProc`, `OnProc`, `OnCheckCast`,
`OnEffectExecute`, `OnSuccessfulFinish`. Their call sites were not changed by this module.

## Checks

Release build of the module library against this branch; each struct re-read against the Tortoise lines
named above. No server run.
