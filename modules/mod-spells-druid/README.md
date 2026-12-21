# mod-spells-druid

The Tortoise druid spell scripts (`src/scripts/spells/spell_druid.cpp` of the Tortoise core, 25 script
names) as a module for the MCM core. Needs core API minor 22 (spell hooks) plus three symbol exports
(commit "exports: druid", MCM_API_MINOR is bumped on merge).

Each script is the Tortoise body, with the Tortoise file and line above its struct. Changes against
Tortoise are only API shims:

- `optional` / `nonstd::nullopt` instead of `std::optional` / `std::nullopt`.
- `ProcDamageAndSpell(ProcSystemArguments(...))` instead of the argument list (extra damage tick of the equilibrium idol).
- `Unit::RemoveNegativeSpellsCausingAura` (not in the core) is a local function with the same loop; the Tortoise
  attribute `SPELL_ATTR_NEGATIVE` (bit 26) is `SPELL_ATTR_AURA_IS_DEBUFF` in the core.
- The core cooldown map (`GetCooldownMap().FindBySpellId`, `AddCooldown` with a forced duration in ms) instead of
  `HasSpellCooldown` / `AddSpellCooldown` (eclipse); the proc cooldown is in seconds so it is multiplied by 1000.
- Berserk form swap: the core's `Unit::AddAura` has no base points argument, so the health aura 45709 is cast with
  `CastCustomSpell` and the duration is set on its holder.
- `UI64LIT(x)` is `uint64(x)`.

Script names that the core's own `src/scripts/spells/spell_druid.cpp` registers too (enrage, ferocious_bite,
swiftmend) are registered by the module after the core ran its AddSC; `Script::RegisterSelf` stores by script id, so
the module's script is the bound one. With `mod-spells-druid.Enable = 0` nothing is registered and the core's own
scripts stay.

## Scripts

| script name | spell ids | Tortoise file:line | status |
|---|---|---|---|
| `spell_druid_reshift` | 47379 | spell_druid.cpp:306 | ported |
| `spell_druid_swiftmend` | 18562 | spell_druid.cpp:349 | replaced stock |
| `spell_druid_aessinas_bloom` | 46788-46789,51446-51447 | spell_druid.cpp:395 | ported |
| `spell_druid_healing_touch` | 5185-5189,6778,8903,9758,9888-9889,25297 | spell_druid.cpp:439 | ported |
| `spell_druid_berserk` | 45708 | spell_druid.cpp:501 | ported |
| `spell_druid_berserk_form_swap` | 45709-45710 | spell_druid.cpp:525 | ported (shim: CastCustomSpell instead of AddAura with base points) |
| `spell_druid_tree_of_life_aura` | 45707 | spell_druid.cpp:576 | ported |
| `spell_druid_preservation` | 51448-51450 | spell_druid.cpp:587 | ported |
| `spell_druid_enrage` | 5229 | spell_druid.cpp:625 | replaced stock |
| `spell_druid_shapeshift_root_snare_removal` | 9033 | spell_druid.cpp:642 | ported (shim: local RemoveNegativeSpellsCausingAura) |
| `spell_druid_open_wounds` | 1082,3029,5201,9849-9850,24187 | spell_druid.cpp:681 | ported |
| `spell_druid_ferocious_bite` | 22557,22568,22827-22829,27557,31018 | spell_druid.cpp:701 | replaced stock |
| `spell_druid_thorns_explosion` | 21972 | spell_druid.cpp:745 | ported |
| `spell_druid_idol_of_equilibrium` | 52924-52925 | spell_druid.cpp:760 | ported |
| `spell_druid_balance_of_all_things` | 51433-51435 | spell_druid.cpp:789 | ported |
| `spell_druid_carnage` | 16998-16999 | spell_druid.cpp:813 | ported |
| `spell_druid_eclipse` | 51444-51445 | spell_druid.cpp:866 | ported (shim: core cooldown map) |
| `spell_druid_starfire` | 2912,8949-8951,9875-9876,25298 | spell_druid.cpp:914 | ported |
| `spell_druid_frenzied_regeneration` | 22842,22895-22896 | spell_druid.cpp:929 | ported |
| `spell_druid_efflorescence` | 774,1058,1430,2090-2091,3627,8910,8936,8938-8941,9750,9839-9841,9856-9858,25299 | spell_druid.cpp:951 | ported |
| `spell_druid_rip` | 1079,9492-9493,9752,9894,9896 | spell_druid.cpp:987 | ported |
| `spell_druid_moonclaw` | 45851 | spell_druid.cpp:1021 | ported |
| `spell_druid_glyph_of_the_moon` | 53023 | spell_druid.cpp:1044 | ported |
| `spell_druid_primal_fury` | 45719-45720 | spell_druid.cpp:1059 | ported |
| `spell_druid_cenarion_blessing` | 52325 | spell_druid.cpp:1078 | ported |

Blocked: none. All hooks used (OnCalculatePowerCost, OnTakePower, OnEffectHealCalculate, OnFinish,
OnEffectDamageCalculate, OnComboPointsSpent, OnSpellCritChanceCalculate, OnAfterShapeshift,
OnPeriodicHealingBonus) exist at API minor 22. Not run-tested.

## Database names without a script

The Tortoise world update `20260721231140_world.sql` sets `spell_template.script_name = 'spell_druid_wrath'` on the
Wrath ranks (5176-5180, 6780, 8905, 9912, 26984), but no Tortoise C++ registers that name (neither
`spell_druid.cpp` nor any other file of the Tortoise development line). On the Tortoise core these spells find no script and Wrath
runs as the plain spell; the module registers nothing for the name, so the MCM core behaves the same. If a
Wrath script appears in Tortoise later, it is ported here under that name.
