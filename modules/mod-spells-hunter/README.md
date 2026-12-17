# mod-spells-hunter

The Tortoise hunter spell scripts (`src/scripts/spells/spell_hunter.cpp` of the Tortoise core, 25 script
names) as a module for the MCM core. Needs core API minor 22 (spell hooks).

Each script is the Tortoise body, with the Tortoise file and line above its struct. Changes against
Tortoise are only API shims: `optional` instead of `std::optional`, `{}` instead of `std::nullopt`, and the
cooldown map of the core (`SpellCaster::GetCooldownMap`, `RemoveSpellCooldown(SpellEntry const*, bool)`)
instead of `GetSpellCooldownMap` / `RemoveSpellCooldown(spellId, bool)` (refocus, readiness, lock and load).

## Scripts

| script name | spell ids | Tortoise file:line | status |
|---|---|---|---|
| `spell_hunter_wyvern_sting` | 26180 | spell_hunter.cpp:187 | replaced stock |
| `spell_hunter_refocus` | 24531 | spell_hunter.cpp:195 | replaced stock |
| `spell_hunter_readiness` | 23989 | spell_hunter.cpp:216 | replaced stock |
| `spell_hunter_counterattack` | 19306,20909,20910 | spell_hunter.cpp:243 | replaced stock |
| `spell_hunter_mongoose_bite` | 1495,14269,14270,14271 | spell_hunter.cpp:254 | replaced stock |
| `spell_hunter_stinging_nettle_fire_trap` | 13797,13812,14298-14301,14314-14315 | spell_hunter.cpp:297 | ported |
| `spell_hunter_trap` | 1499,13795,13809,13813,14302-14305,14310-14311,14316-14317 | spell_hunter.cpp:305 | blocked: needs core hook SpellScript::OnCanCastNonCombatSpellInCombat(Spell*) (called where Spell::CheckCast refuses a non-combat spell while the caster is in combat, Spell.cpp near lines 5413 and 6570) |
| `spell_hunter_lacerate` | 48049 | spell_hunter.cpp:313 | blocked: needs core API Spell::GetTotalEffectDamage() const (Spell::m_damage is protected, no accessor; the hook OnEffectDamageCalculate exists) |
| `spell_hunter_bestial_wrath` | 19574 | spell_hunter.cpp:366 | ported |
| `spell_hunter_kill_command` | 41827 | spell_hunter.cpp:390 | ported |
| `spell_hunter_kill_command_damage` | 41828 | spell_hunter.cpp:444 | ported |
| `spell_hunter_strike_together_damage` | 49557 | spell_hunter.cpp:902 | ported |
| `spell_hunter_experimental_ammunition_trigger` | 58112,58113,58114 | spell_hunter.cpp:530 | ported |
| `spell_hunter_coordinated_assault` | 49559 | spell_hunter.cpp:919 | ported |
| `spell_hunter_volley` | 1510,14294,14295 | spell_hunter.cpp:455 | ported |
| `spell_hunter_experimental_ammunition` | 58108 | spell_hunter.cpp:477 | ported |
| `spell_hunter_lock_and_load` | 52920 | spell_hunter.cpp:563 | ported |
| `spell_hunter_aimed_shot` | 19434,20900-20904,27632 | spell_hunter.cpp:590 | ported |
| `spell_hunter_piercing_shots` | 51512,51513 | spell_hunter.cpp:704 | ported |
| `spell_hunter_improved_mend_pet` | 19572,19573 | spell_hunter.cpp:741 | ported |
| `spell_hunter_swift_aspects` | 19552,19553,19554,19555,19556 | spell_hunter.cpp:756 | ported |
| `spell_hunter_improved_primal_aspects` | 19549,19550,19551 | spell_hunter.cpp:830 | ported |
| `spell_hunter_alone_against_the_world` | NONE | spell_hunter.cpp:863 | ported (the Tortoise database has no spell row for it) |
| `spell_hunter_frost_trap_aura` | 13810 | spell_hunter.cpp:1024 | replaced stock |
| `spell_hunter_eyes_of_the_beast` | 1002 | spell_hunter.cpp:1040 | ported |

23 of 25 ported (6 of them replace a script of the same name that the core registers itself in
`src/scripts/spells/spell_hunter.cpp`: wyvern_sting, readiness, refocus, mongoose_bite, counterattack,
frost_trap_aura), 2 blocked (trap, lacerate). The blocked scripts are not registered (their spell ids find no script).
