# mod-spells-shaman

The Tortoise shaman spell scripts (`src/scripts/spells/spell_shaman.cpp` of the Tortoise core, 34 script
names) as a module for the MCM core. Needs core API minor 22 (spell hooks).

Each script is the Tortoise body, with the Tortoise file and line above its struct. Changes against
Tortoise are only API shims: `optional` instead of `std::optional`, and the cooldown map of the core
(`GetCooldownMap().FindBySpellId`, `AddCooldown` with a forced duration in ms) instead of
`HasSpellCooldown` / `AddSpellCooldown` (lightning shield proc cooldown).

## Scripts

| script name | spell ids | Tortoise file:line | status |
|---|---|---|---|
| `spell_shaman_thunderhead` | 45508 | spell_shaman.cpp:837 | ported |
| `spell_shaman_lightning_shield` | 324,325,905,945,8134,10431,10432 | spell_shaman.cpp:856 | ported |
| `spell_shaman_water_shield` | 45527,51533-51536 | spell_shaman.cpp:884 | ported, partial: OnAuraChargesChanged (mana regen refresh when a charge is used) not ported, needs core hook SpellAuraHolder charge-change callback in AuraScript |
| `spell_shaman_earth_shield` | 45525,51525-51526 | spell_shaman.cpp:908 | ported |
| `spell_shaman_improved_fire_totems` | 16086,16544 | spell_shaman.cpp:920 | ported |
| `spell_shaman_stoneskin` | 8072,8156-8157,10403-10405 | spell_shaman.cpp:937 | ported |
| `spell_shaman_improved_water_shield` | 51369-51371 | spell_shaman.cpp:953 | blocked: needs core hook AuraScript::OnManaRegenCalculate(Aura*, float& baseRegen, float& mp5Regen) called from Player::UpdateManaRegen |
| `spell_shaman_calming_winds` | 51383-51385 | spell_shaman.cpp:977 | ported |
| `spell_shaman_lightning_strike_shield` | 52679 | spell_shaman.cpp:1003 | ported |
| `spell_shaman_stormhowl_trigger_elemental_shield` | 52680 | spell_shaman.cpp:1014 | ported |
| `spell_shaman_lightning_strike_nature_damage` | 51386,52419,52421 | spell_shaman.cpp:1025 | ported |
| `spell_shaman_stormstrike` | 52412 | spell_shaman.cpp:1050 | ported |
| `spell_shaman_thundercall` | 52872 | spell_shaman.cpp:1064 | blocked: needs core API DynamicObject::GetAffectedCount() const (AffectedMap has no accessor) |
| `spell_shaman_healing_way` | 29203 | spell_shaman.cpp:1084 | blocked: needs core hook AuraScript::OnSpellHealingBonusTaken(Aura*, WorldObject* caster, SpellEntry const*, SpellEffectIndex, int32 healAmount, DamageEffectType, uint32 stack, Spell*, float& takenTotalMod) |
| `spell_shaman_totemic_slam` | 45500 | spell_shaman.cpp:1095 | ported |
| `spell_shaman_hex` | 45504 | spell_shaman.cpp:1122 | ported |
| `spell_shaman_call_of_earth` | 58238-58239 | spell_shaman.cpp:1137 | ported |
| `spell_shaman_undertow` | 51372-51373 | spell_shaman.cpp:1182 | ported |
| `spell_shaman_tidal_surge` | 51491-51492 | spell_shaman.cpp:1210 | ported |
| `spell_shaman_elemental_focus` | 16164,45541 | spell_shaman.cpp:1240 | ported |
| `spell_shaman_elemental_weapons` | 16266,29079-29080 | spell_shaman.cpp:1264 | ported |
| `spell_shaman_earthen_bulwark` | 58128-58130 | spell_shaman.cpp:1343 | ported |
| `spell_shaman_frostbrand_attack` | 8034,8037,10458,16352-16353 | spell_shaman.cpp:1356 | ported |
| `spell_shaman_lightning_speed` | 45850 | spell_shaman.cpp:1368 | ported |
| `spell_shaman_rockbiter_proc` | 20865-20868,20870-20871 | spell_shaman.cpp:1385 | ported |
| `spell_shaman_flametongue_proc` | 8026,8028-8029,8248,8253,10445,10523,16343-16344,16389 | spell_shaman.cpp:1403 | ported |
| `spell_shaman_molten_blast` | 36916-36921 | spell_shaman.cpp:1441 | ported |
| `spell_shaman_earthquake` | 48306-48308,52878 | spell_shaman.cpp:1495 | blocked: needs core API Spell::GetTotalEffectDamage() const (Spell::m_damage is protected); hooks OnTargetMapFilled/OnEffectExecuted exist |
| `spell_shaman_mana_tide` | 16191 | spell_shaman.cpp:1547 | replaces core |
| `spell_shaman_feral_spirit` | 45505,45514 | spell_shaman.cpp:1601 | ported, partial: OnSummonBeforeAdd (InitStatsForLevel, follow angle of the second wolf) not ported, needs core hook SpellScript::OnSummonBeforeAdd(Spell*, Pet*, uint32 summonIndex) before the pet is added to the map |
| `spell_shaman_ghost_wolf_speed` | 22801 | spell_shaman.cpp:1633 | blocked: needs core API Unit::GetSpeedRatePersistance(UnitMoveType) |
| `spell_shaman_calming_river` | 47357 | spell_shaman.cpp:1651 | ported |
| `spell_shaman_totemic_recall` | 45513 | spell_shaman.cpp:1666 | blocked: needs core hook SpellScript::OnDestroyTotem(Spell*, Totem*) in the totemic recall effect |
| `spell_spirit_armor` | 45951-45953 | spell_shaman.cpp:1689 | ported |

34 script names: 27 ported (2 of them partial), 1 replaces a core script (`spell_shaman_mana_tide`, which the
core registers itself in `src/scripts/spells/spell_shaman.cpp`), 6 blocked. Blocked scripts are not
registered (their spell ids find no script). The core's `spell_shaman_flametongue_proc_dummy` is not a
Tortoise name and stays as it is.
