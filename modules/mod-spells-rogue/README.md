# mod-spells-rogue

The Tortoise rogue spell scripts (`src/scripts/spells/spell_rogue.cpp` of the Tortoise core, 20 script
names) as a module for the MCM core. Needs core API minor 23 (the spell and aura script hooks of minor 22:
`OnEffectDamageCalculate`, `OnEffectExecuted`, `OnBeforeProc`, `OnPrepareProcFlags`).

Each script is the Tortoise body, with the Tortoise file and line above its struct. Changes against
Tortoise are only API shims, listed under Differences.

## Scripts

| script name | spell ids | Tortoise file:line | status |
|---|---|---|---|
| `spell_rogue_eviscerate` | 2098,6760-6762,8623-8624,11299-11300,31016 | spell_rogue.cpp:147 | replaced stock |
| `spell_rogue_surprise_attack` | 52511 | spell_rogue.cpp:158 | ported (core: `REACTIVE_ROGUE_DODGE` in the free reactive slot 4 and `MCM_HOOK_UNIT_ATTACK_OUTCOME`, API minor 58; the module records the dodge, Tortoise Unit.cpp:9596) |
| `spell_rogue_noxious_assault` | 52714-52717 | spell_rogue.cpp:179 | ported |
| `spell_rogue_mark_for_death` | 52538 | spell_rogue.cpp:202 | ported |
| `spell_rogue_exploit_vulnerability` | 52539 | spell_rogue.cpp:213 | ported |
| `spell_rogue_blackjack` | 2070,2094,6770,11297 | spell_rogue.cpp:235 | ported |
| `spell_rogue_preparation` | 14185 | spell_rogue.cpp:281 | ported |
| `spell_rogue_deadly_throw_poison` | 45986 | spell_rogue.cpp:302 | ported |
| `spell_rogue_vanish` | 1856-1857,27617 | spell_rogue.cpp:319 | replaced stock |
| `spell_rogue_honor_among_thieves` | 52512,52514 | spell_rogue.cpp:377 | ported |
| `spell_rogue_clean_escape` | 23582 | spell_rogue.cpp:401 | ported |
| `spell_rogue_blade_flurry` | 13877 | spell_rogue.cpp:413 | ported |
| `spell_rogue_improved_ambush` | 14079-14081 | spell_rogue.cpp:433 | ported |
| `spell_rogue_setup` | 13983,14070-14071 | spell_rogue.cpp:443 | ported |
| `spell_rogue_rupture` (spell part) | 1943,8639-8640,11273-11275 | spell_rogue.cpp:477 | ported |
| `spell_rogue_rupture` (aura part) | same | spell_rogue.cpp:527 | ported |
| `spell_rogue_cloaked_in_shadows` | 52708 | spell_rogue.cpp:542 | ported |
| `spell_rogue_shadow_of_death` | 52710 | spell_rogue.cpp:559 | ported |
| `spell_rogue_improved_sap_vanish` | 14093 | spell_rogue.cpp:621 | ported |

18 distinct script names (20 spec rows: blackjack and rupture each have a spell part and an aura part): 17
registered (surprise_attack since API minor 58), 2 of them (eviscerate, vanish) replace a script of the same name that
the core registers itself (`src/scripts/spells/spell_rogue.cpp`); none blocked.

## How the replacement works

The core runs `AddScripts()` first and the module loader after it. `Script::RegisterSelf` stores the script
by script id, so the module's script replaces the core's; no core change is needed.
`mod-spells-rogue.Enable = 0` registers nothing and the two stock scripts stay bound.

## Hooks used and where the core fires them

| hook | scripts | call site (core, API minor 22) |
|---|---|---|
| `OnEffectDamageCalculate` | eviscerate, noxious_assault | `Spell::EffectSchoolDMG` and the weapon damage handler in `SpellEffects.cpp`: school damage and weapon damage effects only |
| `OnPrepareProcFlags`, `OnBeforeProc` | blackjack | `Spell` proc flag setup and `Spell::DoAllEffectOnTarget` |
| `OnEffectExecuted` | improved_sap_vanish | `Spell::HandleEffects`, after the effect handler |
| the rest | existing hooks (`OnEffectExecute`, `OnHit`, `OnAfterHit`, `OnCast`, aura `OnProc`, `OnCheckProc`, `OnAuraValueCalculate`, `OnAfterApply`) | |

## Differences from Tortoise

- `std::optional` is `optional`, `Spell::m_caster->ToPlayer()` is `CasterPlayer(spell)` (`m_casterUnit`),
  `HasOption` is `HasCheatOption`, `ToPlayer(unit)` is `unit->ToPlayer()`.
- preparation: the core has no `GetSpellCooldownMap` of plain ids; the module walks `GetCooldownMap()` and
  removes by `SpellEntry`, after collecting the entries (removal erases from the map).
- honor_among_thieves: `HasSpellCooldown` is `!IsSpellReady(entry)`, and Tortoise `AddSpellCooldown(id, 0,
  time + cooldown)` (seconds) is `AddCooldown(entry, nullptr, false, cooldown * 1000)` (milliseconds). The
  proc cooldown value handed to `OnProc` is the raw `spell_proc_event.cooldown`, read as seconds as in
  Tortoise (the core's own use at `Unit.cpp` passes the same value as milliseconds; the Tortoise world data
  is the one this module follows).
- rupture (Taste for Blood): the core's `Unit::AddAura` has no base points argument. The trigger spell is
  cast on the rogue with `CastCustomSpell` (triggered) carrying the base points, then its holder gets the
  rupture duration. Same aura, applied through the cast path instead of the direct add path.
- vanish: `Spell::AddExecuteLogTarget` of Tortoise does not exist in the core and `AddExecuteLogInfo` is
  protected; the module reaches it through a derived-class member pointer (`SpellExecuteLogAccess`), no core
  change. If the core makes the function public, that helper can go.
- surprise_attack: Tortoise records the dodge inside `Unit::ProcSkillsAndReactives` (Unit.cpp:9596) and clears it in
  `ClearAllReactives` / `UpdateReactives` (Unit.cpp:10091, 10134). Here the core has `REACTIVE_ROGUE_DODGE` = 4 (Tortoise
  numbers it 6; slot 4 was unused, so the reactive arrays of `Unit` keep their size and layout) and clears
  `AURA_STATE_TARGET_DODGED` at the end of that window and in `ClearAllReactives`; the producer is the module's
  `MCM_HOOK_UNIT_ATTACK_OUTCOME` handler (`RogueDodgeReaction`): a rogue player whose attack was dodged gets the aura state
  and the target for 4 seconds. Without the module nothing sets either.
- The core vanish script (`RogueVanishScript`) only removes root and slow and re-stealths; the Tortoise one
  handles the Sanctuary effect (drops hostile references except contested guards, interrupts, combat stop)
  and the purge trigger; with the module on, the Tortoise behaviour replaces it.

## Checks

Release build of the module library against this branch; each struct re-read against the Tortoise lines
named above. No server run.
