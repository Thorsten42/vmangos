/*
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 */

#include "scriptPCH.h"
#include "DynamicObject.h"
#include "Pet.h"
#include "Totem.h"

namespace
{
enum ShamanSpells
{
    SPELL_SHAMAN_IMPROVED_MOLTEN_BLAST_R1 = 46107,
    SPELL_SHAMAN_IMPROVED_MOLTEN_BLAST_R2 = 46108,
    SPELL_SHAMAN_MOLTEN_CORE              = 46110,
    SPELL_SHAMAN_REKINDLED_FLAME          = 46109,
    SPELL_SHAMAN_FLAMETONGUE_ATTACK       = 10444,
    SPELL_SHAMAN_FLAMETONGUE_ATTACK_TOTEM = 52373,
    SPELL_SHAMAN_ELEMENTAL_WEAPONS_R1     = 16266,
    SPELL_SHAMAN_ELEMENTAL_WEAPONS_R2     = 29079,
    SPELL_SHAMAN_ELEMENTAL_WEAPONS_R3     = 29080,
    SPELL_SHAMAN_ELEMENTAL_WEAPONS_FB_R1  = 58248,
    SPELL_SHAMAN_ELEMENTAL_WEAPONS_FB_R2  = 58249,
    SPELL_SHAMAN_ELEMENTAL_WEAPONS_FB_R3  = 58250,
    SPELL_SHAMAN_EARTHEN_BULWARK_R1       = 58128,
    SPELL_SHAMAN_EARTHEN_BULWARK_R2       = 58129,
    SPELL_SHAMAN_EARTHEN_BULWARK_R3       = 58130,
    SPELL_SHAMAN_EARTH_SHIELD_R1          = 45525,
    SPELL_SHAMAN_EARTH_SHIELD_R2          = 51525,
    SPELL_SHAMAN_EARTH_SHIELD_R3          = 51526,
    SPELL_SHAMAN_CALL_OF_EARTH_R1         = 58238,
    SPELL_SHAMAN_CALL_OF_EARTH_R2         = 58239,
    SPELL_SHAMAN_CLEARCASTING             = 16246,
    SPELL_SHAMAN_IMPROVED_CLEARCASTING    = 46761,
    SPELL_SHAMAN_IMPROVED_CLEARCASTING_SET = 46762,
    SPELL_SHAMAN_FLAMETONGUE_DAMAGE_BONUS = 51838,
    SPELL_SHAMAN_ELEMENTAL_SHELL          = 51847,
    SPELL_SHAMAN_ELEMENTAL_SHELL_PASSIVE  = 51848,
    SPELL_SHAMAN_TIDAL_WAVE_PASSIVE       = 41826, // Totem of Tides (58146) equip aura
    SPELL_SHAMAN_TIDAL_WAVE               = 41825, // 25-32 frost, enemies within 10 yd
    SPELL_SHAMAN_LIGHTNING_STRIKE_NATURE_R1 = 51386,
    SPELL_SHAMAN_LIGHTNING_STRIKE_NATURE_R2 = 52419,
    SPELL_SHAMAN_LIGHTNING_STRIKE_NATURE_R3 = 52421,
    SPELL_SHAMAN_STORMSTRIKE_AURA        = 52412,
    SPELL_SHAMAN_TOTEMIC_SLAM            = 45500,
    SPELL_SHAMAN_HEX                     = 45504,
    SPELL_SHAMAN_ANCIENT_RITES_TOTEMIC_SLAM = 58241,
    SPELL_SHAMAN_ANCIENT_RITES_FERAL_SPIRIT = 58242,
    SPELL_SHAMAN_ANCIENT_RITES_HEX       = 58243,
    SPELL_SHAMAN_ANCIENT_RITES_KNOCKDOWN = 58244,
    SPELL_SHAMAN_ANCIENT_RITES_FROGS     = 58245,
    SPELL_SHAMAN_ANCIENT_RITES_LUNGE     = 58246,
    SPELL_SHAMAN_ANCIENT_RITES_LUNGE_DAMAGE = 58247,
    SPELL_SHAMAN_THUNDERCALL             = 52872,
    SPELL_SHAMAN_HEALING_WAY             = 29203,
    SPELL_SHAMAN_IMPROVED_FIRE_TOTEMS_R1 = 16086,
    SPELL_SHAMAN_IMPROVED_FIRE_TOTEMS_R2 = 16544,
    SPELL_SHAMAN_IMPROVED_SEARING_TOTEM_R1 = 56558,
    SPELL_SHAMAN_IMPROVED_SEARING_TOTEM_R2 = 56559,
    SPELL_SHAMAN_ENHANCING_TOTEMS_R1     = 16259,
    SPELL_SHAMAN_ENHANCING_TOTEMS_R2     = 16295,
    SPELL_SHAMAN_IMPROVED_WATER_SHIELD_R1 = 51369,
    SPELL_SHAMAN_IMPROVED_WATER_SHIELD_R2 = 51370,
    SPELL_SHAMAN_IMPROVED_WATER_SHIELD_R3 = 51371,
    SPELL_SHAMAN_UNDERTOW_R1             = 51372,
    SPELL_SHAMAN_UNDERTOW_R2             = 51373,
    SPELL_SHAMAN_TIDAL_SURGE_R1          = 51491,
    SPELL_SHAMAN_TIDAL_SURGE_R2          = 51492,
    SPELL_SHAMAN_CALMING_WINDS_R1        = 51383,
    SPELL_SHAMAN_CALMING_WINDS_R2        = 51384,
    SPELL_SHAMAN_CALMING_WINDS_R3        = 51385,
    SPELL_SHAMAN_EARTHQUAKE_R1           = 48306,
    SPELL_SHAMAN_EARTHQUAKE_R2           = 48307,
    SPELL_SHAMAN_EARTHQUAKE_R3           = 48308,
    SPELL_SHAMAN_EARTHQUAKE_SPLASH       = 52878,
    SPELL_SHAMAN_EARTHQUAKE_AFTERSHOCK   = 51489,
    SPELL_SHAMAN_ECHOED_THUNDER_DAMAGE   = 51842,
    SPELL_SHAMAN_EARTH_SHIELD_RESISTANCE = 51866,
    SPELL_SHAMAN_EARTH_SHIELD_SET_BONUS  = 51867,
    SPELL_SHAMAN_LIGHTNING_BOLT_COPY     = 51869,
    SPELL_SHAMAN_FLOWING_WATER_HEALING_STREAM = 41106,
    SPELL_SHAMAN_FLOWING_WATER_MANA_SPRING = 41107,
    SPELL_SHAMAN_FLOWING_WATER_DISEASE   = 41108,
    SPELL_SHAMAN_FLOWING_WATER_POISON    = 41109,
    SPELL_SHAMAN_FLOWING_WATER_FIRE      = 41110,
    SPELL_SHAMAN_PURGE_HASTE_PASSIVE     = 52701,
    SPELL_SHAMAN_PURGE_HASTE             = 52702,
    SPELL_SHAMAN_STORMWOLFS_CUNNING_PASSIVE = 51891,
    SPELL_SHAMAN_STORMWOLFS_CUNNING      = 51890,
};

template <class T>
SpellScript* GetSpellScript(SpellEntry const*)
{
    return new T();
}

template <class T>
AuraScript* GetAuraScript(SpellEntry const*)
{
    return new T();
}

void RegisterSpellScript(char const* name, SpellScript* (*getter)(SpellEntry const*))
{
    Script* script = new Script;
    script->Name = name;
    script->GetSpellScript = getter;
    script->RegisterSelf();
}

void RegisterAuraScript(char const* name, AuraScript* (*getter)(SpellEntry const*))
{
    Script* script = new Script;
    script->Name = name;
    script->GetAuraScript = getter;
    script->RegisterSelf();
}

SpellAuraHolder* GetCasterFlameShock(Unit* caster, Unit* target)
{
    if (!caster || !target)
        return nullptr;

    uint32 const flameShockRanks[] = {8050, 8052, 8053, 10447, 10448, 29228};
    for (uint32 spellId : flameShockRanks)
        if (SpellAuraHolder* holder = target->GetSpellAuraHolder(spellId, caster->GetObjectGuid()))
            return holder;

    return nullptr;
}

bool IsElementalWeaponsSpell(uint32 spellId)
{
    switch (spellId)
    {
        case SPELL_SHAMAN_ELEMENTAL_WEAPONS_R1:
        case SPELL_SHAMAN_ELEMENTAL_WEAPONS_R2:
        case SPELL_SHAMAN_ELEMENTAL_WEAPONS_R3:
            return true;
        default:
            return false;
    }
}

bool IsRockbiterEnchantment(uint32 enchantmentId)
{
    switch (enchantmentId)
    {
        case 1:
        case 6:
        case 29:
        case 503:
        case 683:
        case 1663:
        case 1664:
            return true;
        default:
            return false;
    }
}

bool IsEarthenBulwarkSpell(uint32 spellId)
{
    switch (spellId)
    {
        case SPELL_SHAMAN_EARTHEN_BULWARK_R1:
        case SPELL_SHAMAN_EARTHEN_BULWARK_R2:
        case SPELL_SHAMAN_EARTHEN_BULWARK_R3:
            return true;
        default:
            return false;
    }
}

bool IsCallOfEarthSpell(uint32 spellId)
{
    switch (spellId)
    {
        case SPELL_SHAMAN_CALL_OF_EARTH_R1:
        case SPELL_SHAMAN_CALL_OF_EARTH_R2:
            return true;
        default:
            return false;
    }
}

bool IsLightningStrikeNatureDamageSpell(uint32 spellId)
{
    switch (spellId)
    {
        case SPELL_SHAMAN_LIGHTNING_STRIKE_NATURE_R1:
        case SPELL_SHAMAN_LIGHTNING_STRIKE_NATURE_R2:
        case SPELL_SHAMAN_LIGHTNING_STRIKE_NATURE_R3:
            return true;
        default:
            return false;
    }
}

bool IsHealingWayAffectedSpell(SpellEntry const* spellInfo)
{
    return spellInfo && spellInfo->IsFitToFamily<SPELLFAMILY_SHAMAN,
        CF_SHAMAN_HEALING_WAVE,
        CF_SHAMAN_LESSER_HEALING_WAVE,
        CF_SHAMAN_CHAIN_HEAL>();
}

bool IsLightningShieldSpell(SpellEntry const* spellInfo)
{
    return spellInfo && spellInfo->IsFitToFamily<SPELLFAMILY_SHAMAN, CF_SHAMAN_LIGHTNING_SHIELD>();
}

bool IsWaterShieldSpell(SpellEntry const* spellInfo)
{
    return spellInfo && spellInfo->IsFitToFamily<SPELLFAMILY_SHAMAN, CF_SHAMAN_WATER_SHIELD_EFFECT>();
}

bool IsImprovedFireTotemsSpell(uint32 spellId)
{
    switch (spellId)
    {
        case SPELL_SHAMAN_IMPROVED_FIRE_TOTEMS_R1:
        case SPELL_SHAMAN_IMPROVED_FIRE_TOTEMS_R2:
            return true;
        default:
            return false;
    }
}

bool IsUndertowSpell(uint32 spellId)
{
    switch (spellId)
    {
        case SPELL_SHAMAN_UNDERTOW_R1:
        case SPELL_SHAMAN_UNDERTOW_R2:
            return true;
        default:
            return false;
    }
}

bool IsTidalSurgeSpell(uint32 spellId)
{
    switch (spellId)
    {
        case SPELL_SHAMAN_TIDAL_SURGE_R1:
        case SPELL_SHAMAN_TIDAL_SURGE_R2:
            return true;
        default:
            return false;
    }
}

bool IsCalmingWindsSpell(uint32 spellId)
{
    switch (spellId)
    {
        case SPELL_SHAMAN_CALMING_WINDS_R1:
        case SPELL_SHAMAN_CALMING_WINDS_R2:
        case SPELL_SHAMAN_CALMING_WINDS_R3:
            return true;
        default:
            return false;
    }
}

bool IsEarthquakeSpell(uint32 spellId)
{
    switch (spellId)
    {
        case SPELL_SHAMAN_EARTHQUAKE_R1:
        case SPELL_SHAMAN_EARTHQUAKE_R2:
        case SPELL_SHAMAN_EARTHQUAKE_R3:
            return true;
        default:
            return false;
    }
}

bool IsEarthShieldSpell(SpellEntry const* spellInfo)
{
    return spellInfo && spellInfo->IsFitToFamily<SPELLFAMILY_SHAMAN, CF_SHAMAN_EARTH_SHIELD>();
}

bool HasEarthShield(Unit const* owner)
{
    if (!owner)
        return false;

    Unit::SpellAuraHolderMap const& auras = owner->GetSpellAuraHolderMap();
    for (auto const& itr : auras)
        if (IsEarthShieldSpell(itr.second->GetSpellProto()))
            return true;

    return false;
}

Aura* GetStormstrikeAura(Unit* owner)
{
    return owner ? owner->GetAura(SPELL_SHAMAN_STORMSTRIKE_AURA, EFFECT_INDEX_0) : nullptr;
}

uint32 GetElementalWeaponsFrostbrandSpell(uint32 spellId)
{
    switch (spellId)
    {
        case SPELL_SHAMAN_ELEMENTAL_WEAPONS_R1: return SPELL_SHAMAN_ELEMENTAL_WEAPONS_FB_R1;
        case SPELL_SHAMAN_ELEMENTAL_WEAPONS_R2: return SPELL_SHAMAN_ELEMENTAL_WEAPONS_FB_R2;
        case SPELL_SHAMAN_ELEMENTAL_WEAPONS_R3: return SPELL_SHAMAN_ELEMENTAL_WEAPONS_FB_R3;
        default: return 0;
    }
}

void RemoveElementalWeaponsFrostbrandAuras(Unit* target)
{
    if (!target)
        return;

    target->RemoveAurasDueToSpell(SPELL_SHAMAN_ELEMENTAL_WEAPONS_FB_R1);
    target->RemoveAurasDueToSpell(SPELL_SHAMAN_ELEMENTAL_WEAPONS_FB_R2);
    target->RemoveAurasDueToSpell(SPELL_SHAMAN_ELEMENTAL_WEAPONS_FB_R3);
}

bool HasRockbiterEnchantmentForSwing(Unit const* owner, uint32 procFlag)
{
    Player const* player = owner ? owner->ToPlayer() : nullptr;
    if (!player)
        return false;

    Item const* weapon = player->GetItemByPos(INVENTORY_SLOT_BAG_0, (procFlag & PROC_FLAG_OFF_HAND_WEAPON_SWING) ? EQUIPMENT_SLOT_OFFHAND : EQUIPMENT_SLOT_MAINHAND);
    return weapon && IsRockbiterEnchantment(weapon->GetEnchantmentId(TEMP_ENCHANTMENT_SLOT));
}

bool HasRockbiterEnchantment(Unit const* owner)
{
    Player const* player = owner ? owner->ToPlayer() : nullptr;
    if (!player)
        return false;

    Item const* mainHand = player->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_MAINHAND);
    if (mainHand && IsRockbiterEnchantment(mainHand->GetEnchantmentId(TEMP_ENCHANTMENT_SLOT)))
        return true;

    Item const* offHand = player->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_OFFHAND);
    return offHand && IsRockbiterEnchantment(offHand->GetEnchantmentId(TEMP_ENCHANTMENT_SLOT));
}

bool HasEarthenBulwark(Unit const* owner)
{
    return owner &&
           (owner->HasAura(SPELL_SHAMAN_EARTHEN_BULWARK_R1) ||
            owner->HasAura(SPELL_SHAMAN_EARTHEN_BULWARK_R2) ||
            owner->HasAura(SPELL_SHAMAN_EARTHEN_BULWARK_R3));
}

bool HasShieldEquipped(Unit const* owner)
{
    Player const* player = owner ? owner->ToPlayer() : nullptr;
    if (!player)
        return false;

    Item const* offhand = player->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_OFFHAND);
    return offhand && offhand->GetProto()->Class == ITEM_CLASS_ARMOR && offhand->GetProto()->SubClass == ITEM_SUBCLASS_ARMOR_SHIELD;
}

bool IsDamageDealtProc(uint32 procFlag, uint32 procEx)
{
    if (procFlag & PROC_FLAG_DEAL_HARMFUL_PERIODIC)
        return !(procEx & PROC_EX_PERIODIC_POSITIVE);

    uint32 const damageFlags = PROC_FLAG_DEAL_MELEE_SWING |
                               PROC_FLAG_DEAL_MELEE_ABILITY |
                               PROC_FLAG_DEAL_RANGED_ATTACK |
                               PROC_FLAG_DEAL_RANGED_ABILITY |
                               PROC_FLAG_DEAL_HARMFUL_ABILITY |
                               PROC_FLAG_DEAL_HARMFUL_SPELL;

    return (procFlag & damageFlags) &&
           (procEx & (PROC_EX_NORMAL_HIT | PROC_EX_CRITICAL_HIT));
}

uint32 CalculatePct(uint32 value, uint32 pct)
{
    return uint32(uint64(value) * pct / 100);
}

uint32 GetEarthenBulwarkBuildPct(Aura const* aura)
{
    if (!aura)
        return 0;

    return std::max<int32>(aura->GetModifier()->m_amount, 0);
}

uint32 GetEarthenBulwarkBuildAmount(Unit const* owner, Aura const* aura, uint32 damage)
{
    uint32 buildAmount = CalculatePct(damage, GetEarthenBulwarkBuildPct(aura));
    if (HasShieldEquipped(owner))
        buildAmount *= 3;

    return buildAmount;
}

uint32 GetEarthenBulwarkCap(Unit* owner, Aura const* aura)
{
    return owner ? CalculatePct(owner->GetMaxHealth(), GetEarthenBulwarkBuildPct(aura)) : 0;
}

int32 GetEarthenBulwarkAbsorbPct(Aura const* aura)
{
    if (!aura || !IsEarthenBulwarkSpell(aura->GetId()))
        return 0;

    return std::max<int32>(aura->GetSpellProto()->CalculateSimpleValue(aura->GetEffIndex()), 0);
}

void CastElementalWeaponsTrigger(Unit* owner, Aura* aura, uint32 amount = 0)
{
    if (!owner || !aura)
        return;

    uint32 const triggerSpellId = aura->GetSpellProto()->EffectTriggerSpell[aura->GetEffIndex()];
    if (!triggerSpellId)
        return;

    if (amount)
    {
        uint32 const cap = GetEarthenBulwarkCap(owner, aura);
        if (!cap)
            return;

        if (Aura* existingAura = owner->GetAura(triggerSpellId, EFFECT_INDEX_0))
        {
            int32 newAmount = std::min<int32>(existingAura->GetModifier()->m_amount + amount, cap);
            existingAura->GetModifier()->m_amount = newAmount;
            existingAura->GetHolder()->RefreshHolder();
            return;
        }

        int32 basePoints = std::min<uint32>(amount, cap);
        owner->CastCustomSpell(owner, triggerSpellId, &basePoints, nullptr, nullptr, true, nullptr, aura);
        return;
    }

    owner->CastSpell(owner, triggerSpellId, true, nullptr, aura);
}

bool HasElementalWeaponsFrostbrand(Unit* caster)
{
    return caster &&
           (caster->HasAura(SPELL_SHAMAN_ELEMENTAL_WEAPONS_FB_R1) ||
            caster->HasAura(SPELL_SHAMAN_ELEMENTAL_WEAPONS_FB_R2) ||
            caster->HasAura(SPELL_SHAMAN_ELEMENTAL_WEAPONS_FB_R3) ||
            caster->HasAura(SPELL_SHAMAN_ELEMENTAL_WEAPONS_R1) ||
            caster->HasAura(SPELL_SHAMAN_ELEMENTAL_WEAPONS_R2) ||
            caster->HasAura(SPELL_SHAMAN_ELEMENTAL_WEAPONS_R3));
}

bool TargetHasCasterFrostShock(Unit const* target, Unit const* caster)
{
    if (!target || !caster)
        return false;

    uint32 const frostShockRanks[] = {8056, 8058, 10472, 10473};
    for (uint32 spellId : frostShockRanks)
        if (target->GetSpellAuraHolder(spellId, caster->GetObjectGuid()))
            return true;

    return false;
}

int32 GetImprovedMoltenBlastPct(Unit* caster)
{
    if (!caster)
        return 0;

    if (caster->HasAura(SPELL_SHAMAN_IMPROVED_MOLTEN_BLAST_R2, EFFECT_INDEX_0))
        if (SpellEntry const* talent = sSpellMgr.GetSpellEntry(SPELL_SHAMAN_IMPROVED_MOLTEN_BLAST_R2))
            return talent->CalculateSimpleValue(EFFECT_INDEX_0);

    if (caster->HasAura(SPELL_SHAMAN_IMPROVED_MOLTEN_BLAST_R1, EFFECT_INDEX_0))
        if (SpellEntry const* talent = sSpellMgr.GetSpellEntry(SPELL_SHAMAN_IMPROVED_MOLTEN_BLAST_R1))
            return talent->CalculateSimpleValue(EFFECT_INDEX_0);

    return 0;
}

int32 CalculateImprovedMoltenBlastDamage(Unit* caster, SpellAuraHolder* flameShock)
{
    int32 pct = GetImprovedMoltenBlastPct(caster);
    if (pct <= 0 || !flameShock)
        return 0;

    if (caster->HasAura(SPELL_SHAMAN_MOLTEN_CORE, EFFECT_INDEX_1))
        if (SpellEntry const* moltenCore = sSpellMgr.GetSpellEntry(SPELL_SHAMAN_MOLTEN_CORE))
            pct += moltenCore->CalculateSimpleValue(EFFECT_INDEX_1);

    Aura* periodicAura = flameShock->GetAuraByEffectIndex(EFFECT_INDEX_1);
    if (!periodicAura)
        return 0;

    // the caller refreshes the Flame Shock next: this is the time it gets back
    int32 const restoredDuration = flameShock->GetAuraMaxDuration() - flameShock->GetAuraDuration();
    uint32 const period = periodicAura->GetModifier()->periodictime;
    int32 const tickDamage = periodicAura->GetModifier()->m_amount;
    if (restoredDuration <= 0 || !period || tickDamage <= 0)
        return 0;

    int32 const restoredDamage = int32(float(tickDamage) * float(restoredDuration) / float(period));
    return restoredDamage * pct / 100;
}

void FocusSearingTotem(Unit* caster, Unit* target)
{
    if (!caster || !target)
        return;

    Totem* totem = caster->GetTotem(TOTEM_SLOT_FIRE);
    if (!totem || !totem->IsAlive())
        return;

    SpellEntry const* totemSpell = sSpellMgr.GetSpellEntry(totem->GetUInt32Value(UNIT_CREATED_BY_SPELL));
    if (!totemSpell || !totemSpell->IsFitToFamily<SPELLFAMILY_SHAMAN, CF_SHAMAN_SEARING_TOTEM>())
        return;

    if (totem->AI())
        totem->AI()->AttackStart(target);
}

uint32 GetLightningShieldDamageSpell(uint32 spellId)
{
    switch (spellId)
    {
        case 324: return 26364;
        case 325: return 26365;
        case 905: return 26366;
        case 945: return 26367;
        case 8134: return 26369;
        case 10431: return 26370;
        case 10432: return 26363;
        default: return 0;
    }
}

Aura* GetActiveElementalShield(Unit* owner)
{
    if (!owner)
        return nullptr;

    uint32 const shieldRanks[] =
    {
        324, 325, 905, 945, 8134, 10431, 10432,
        45527, 51533, 51534, 51535, 51536,
        45525, 51525, 51526,
    };

    for (uint32 spellId : shieldRanks)
        if (Aura* aura = owner->GetAura(spellId, EFFECT_INDEX_0))
            return aura;

    return nullptr;
}

SpellAuraHolder* GetActiveEarthShieldHolder(Unit* owner)
{
    if (!owner)
        return nullptr;

    uint32 const earthShieldRanks[] =
    {
        SPELL_SHAMAN_EARTH_SHIELD_R1,
        SPELL_SHAMAN_EARTH_SHIELD_R2,
        SPELL_SHAMAN_EARTH_SHIELD_R3,
    };

    for (uint32 spellId : earthShieldRanks)
        if (SpellAuraHolder* holder = owner->GetSpellAuraHolder(spellId))
            return holder;

    return nullptr;
}

SpellAuraHolder* GetActiveWaterShieldHolder(Unit* owner)
{
    if (!owner)
        return nullptr;

    uint32 const waterShieldRanks[] = {45527, 51533, 51534, 51535, 51536};
    for (uint32 spellId : waterShieldRanks)
        if (SpellAuraHolder* holder = owner->GetSpellAuraHolder(spellId))
            return holder;

    return nullptr;
}

uint32 GetWaterShieldMaxCharges(Unit* owner, SpellAuraHolder* holder)
{
    if (!owner || !holder)
        return 0;

    uint32 charges = holder->GetSpellProto()->procCharges;
    if (Player* modOwner = owner->GetSpellModOwner())
        modOwner->ApplySpellMod(holder->GetId(), SPELLMOD_CHARGES, charges);

    return charges;
}

uint32 GetWaterShieldCharges(Unit const* owner)
{
    Unit* mutableOwner = const_cast<Unit*>(owner);
    if (SpellAuraHolder* holder = GetActiveWaterShieldHolder(mutableOwner))
        return holder->GetAuraCharges();

    return 0;
}

uint32 GetEarthShieldMaxCharges(Unit* owner, SpellAuraHolder* holder)
{
    if (!owner || !holder)
        return 0;

    uint32 charges = holder->GetSpellProto()->procCharges;
    if (Player* modOwner = owner->GetSpellModOwner())
        modOwner->ApplySpellMod(holder->GetId(), SPELLMOD_CHARGES, charges);

    return charges;
}

bool IsOffensiveDirectSpell(Unit const* owner, Unit* victim, SpellEntry const* procSpell, uint32 procFlag, uint32 procEx, bool isVictim)
{
    if (!owner || !victim || !procSpell || isVictim)
        return false;

    if (!owner->IsValidAttackTarget(victim))
        return false;

    // the hits of weapon imbues are not spells the shaman casts
    if (procSpell->IsFitToFamily<SPELLFAMILY_SHAMAN, CF_SHAMAN_FLAMETONGUE_WEAPON, CF_SHAMAN_FLAMETONGUE_ATTACK, CF_SHAMAN_FROSTBRAND_ATTACK>())
        return false;

    if (procSpell->IsPositiveSpell())
        return false;

    if (procEx & (PROC_EX_CAST_END | PROC_EX_PERIODIC_POSITIVE))
        return false;

    uint32 const directSpellFlags = PROC_FLAG_DEAL_HARMFUL_ABILITY | PROC_FLAG_DEAL_HARMFUL_SPELL;
    if (!(procFlag & directSpellFlags) || (procFlag & PROC_FLAG_DEAL_HARMFUL_PERIODIC))
        return false;

    return procEx & (PROC_EX_NORMAL_HIT | PROC_EX_CRITICAL_HIT);
}

int32 GetLightningStrikeShieldAmount(Unit* owner, Aura const* shieldAura)
{
    if (!owner || !shieldAura)
        return 0;

    uint32 triggerSpellId = GetLightningShieldDamageSpell(shieldAura->GetId());
    if (!triggerSpellId)
        triggerSpellId = shieldAura->GetSpellProto()->EffectTriggerSpell[EFFECT_INDEX_0];

    SpellEntry const* triggerSpell = sSpellMgr.GetSpellEntry(triggerSpellId);
    if (!triggerSpell)
        return 0;

    int32 amount = triggerSpell->CalculateSimpleValue(EFFECT_INDEX_0);
    int32 const attackPower = int32(owner->GetTotalAttackPowerValue(BASE_ATTACK));

    SpellEntry const* shieldSpell = shieldAura->GetSpellProto();
    if (IsLightningShieldSpell(shieldSpell))
        amount += attackPower / 4;
    else if (IsWaterShieldSpell(shieldSpell))
        amount += attackPower / 18;
    else if (IsEarthShieldSpell(shieldSpell))
        amount += attackPower / 15;

    return amount;
}

void TriggerElementalShell(Unit* owner)
{
    if (!owner || !owner->HasAura(SPELL_SHAMAN_ELEMENTAL_SHELL_PASSIVE))
        return;

    owner->CastSpell(owner, SPELL_SHAMAN_ELEMENTAL_SHELL, true);
}

void TriggerTidalWave(Unit* owner)
{
    if (!owner || !owner->HasAura(SPELL_SHAMAN_TIDAL_WAVE_PASSIVE))
        return;

    // triggered casts skip the cooldown check in Spell::CheckCast, so honour 41825's 2 s recoveryTime here
    if (owner->HasSpellCooldown(SPELL_SHAMAN_TIDAL_WAVE))
        return;

    owner->CastSpell(owner, SPELL_SHAMAN_TIDAL_WAVE, true);
}

bool TriggerEmpoweredElementalShield(Spell* spell, bool consumeCharge)
{
    if (!spell || !spell->m_casterUnit)
        return true;

    Aura* shieldAura = GetActiveElementalShield(spell->m_casterUnit);
    if (!shieldAura)
        return false;

    uint32 triggerSpellId = GetLightningShieldDamageSpell(shieldAura->GetId());
    if (!triggerSpellId)
        triggerSpellId = shieldAura->GetSpellProto()->EffectTriggerSpell[EFFECT_INDEX_0];
    if (!triggerSpellId)
        return false;

    int32 const amount = GetLightningStrikeShieldAmount(spell->m_casterUnit, shieldAura);
    if (amount <= 0)
        return false;

    SpellEntry const* shieldSpell = shieldAura->GetSpellProto();
    if (IsLightningShieldSpell(shieldSpell))
    {
        Unit* target = spell->GetUnitTarget();
        if (target && spell->m_casterUnit->IsValidAttackTarget(target))
            spell->m_casterUnit->CastCustomSpell(target, triggerSpellId, &amount, nullptr, nullptr, true);
    }
    else if (IsWaterShieldSpell(shieldSpell))
        spell->m_casterUnit->EnergizeBySpell(spell->m_casterUnit, triggerSpellId, amount, POWER_MANA);
    else if (IsEarthShieldSpell(shieldSpell))
        spell->m_casterUnit->CastCustomSpell(spell->m_casterUnit, triggerSpellId, &amount, nullptr, nullptr, true);

    TriggerElementalShell(spell->m_casterUnit);

    if (consumeCharge)
        if (SpellAuraHolder* holder = shieldAura->GetHolder())
            if (holder->DropAuraCharge())
                spell->m_casterUnit->RemoveSpellAuraHolder(holder);

    return false;
}

uint32 GetImprovedSearingTotemSpell(Unit const* owner)
{
    if (!owner)
        return 0;

    if (owner->HasAura(SPELL_SHAMAN_IMPROVED_FIRE_TOTEMS_R2))
        return SPELL_SHAMAN_IMPROVED_SEARING_TOTEM_R2;

    if (owner->HasAura(SPELL_SHAMAN_IMPROVED_FIRE_TOTEMS_R1))
        return SPELL_SHAMAN_IMPROVED_SEARING_TOTEM_R1;

    return 0;
}

void RemoveImprovedSearingTotemAuras(Unit* owner)
{
    if (!owner)
        return;

    owner->RemoveAurasDueToSpell(SPELL_SHAMAN_IMPROVED_SEARING_TOTEM_R1);
    owner->RemoveAurasDueToSpell(SPELL_SHAMAN_IMPROVED_SEARING_TOTEM_R2);
}

int32 GetEnhancingTotemsStoneskinPct(Unit const* owner)
{
    if (!owner)
        return 0;

    if (SpellEntry const* talent = owner->HasAura(SPELL_SHAMAN_ENHANCING_TOTEMS_R2) ? sSpellMgr.GetSpellEntry(SPELL_SHAMAN_ENHANCING_TOTEMS_R2) : nullptr)
        return talent->CalculateSimpleValue(EFFECT_INDEX_1);

    if (SpellEntry const* talent = owner->HasAura(SPELL_SHAMAN_ENHANCING_TOTEMS_R1) ? sSpellMgr.GetSpellEntry(SPELL_SHAMAN_ENHANCING_TOTEMS_R1) : nullptr)
        return talent->CalculateSimpleValue(EFFECT_INDEX_1);

    return 0;
}

bool IsImprovedWaterShieldSpell(uint32 spellId)
{
    switch (spellId)
    {
        case SPELL_SHAMAN_IMPROVED_WATER_SHIELD_R1:
        case SPELL_SHAMAN_IMPROVED_WATER_SHIELD_R2:
        case SPELL_SHAMAN_IMPROVED_WATER_SHIELD_R3:
            return true;
        default:
            return false;
    }
}

uint32 CalculateBasePowerCost(SpellEntry const* spellInfo, Unit* caster)
{
    if (!spellInfo || !caster)
        return 0;

    int32 powerCost = spellInfo->manaCost + spellInfo->manaCostPerlevel * (int32(caster->GetSpellRank(spellInfo)) / 5 - spellInfo->baseLevel);
    if (spellInfo->ManaCostPercentage)
    {
        switch (spellInfo->powerType)
        {
            case POWER_HEALTH:
                powerCost += spellInfo->ManaCostPercentage * caster->GetCreateHealth() / 100;
                break;
            case POWER_MANA:
                powerCost += spellInfo->ManaCostPercentage * caster->GetCreateMana() / 100;
                break;
            case POWER_RAGE:
            case POWER_FOCUS:
            case POWER_ENERGY:
            case POWER_HAPPINESS:
                powerCost += spellInfo->ManaCostPercentage * caster->GetMaxPower(Powers(spellInfo->powerType)) / 100;
                break;
            default:
                return 0;
        }
    }

    return std::max<int32>(powerCost, 0);
}

struct spell_shaman_thunderhead : public SpellScript
{
    void OnSetTargetMap(Spell* spell, SpellEffectIndex /*effIdx*/, uint32& targetMode, float& /*radius*/, uint32& /*unMaxTargets*/, bool& /*selectClosestTargets*/) const override
    {
        if (!spell->m_casterUnit || !spell->m_casterUnit->HasAura(45508) || spell->m_casterUnit->GetTargetGuid().IsEmpty())
            return;

        Unit* friendlyTarget = spell->m_casterUnit->GetMap()->GetUnit(spell->m_casterUnit->GetTargetGuid());
        if (!friendlyTarget || !friendlyTarget->IsFriendlyTo(spell->m_casterUnit) ||
                !friendlyTarget->IsCharmerOrOwnerPlayerOrPlayerItself() ||
                spell->m_spellInfo->MinTargetLevel > friendlyTarget->GetLevel() ||
                (!spell->m_casterUnit->IsPvP() && friendlyTarget->IsPvP()))
            return;

        targetMode = TARGET_UNIT_FRIEND;
        spell->m_targets.setUnitTarget(friendlyTarget);
    }
};

struct spell_shaman_lightning_shield : public AuraScript
{
    optional<SpellAuraProcResult> OnProc(Unit* owner, Unit* victim, uint32 /*damage*/, int32 /*originalAmount*/, Aura* aura, SpellEntry const* procSpell, uint32 /*procFlag*/, uint32 /*procEx*/, uint32 cooldown) override
    {
        if (!victim)
            return SPELL_AURA_PROC_FAILED;

        uint32 triggerSpellId = GetLightningShieldDamageSpell(aura->GetId());
        if (!triggerSpellId)
            return SPELL_AURA_PROC_FAILED;

        if (cooldown && owner->HasSpellCooldown(triggerSpellId))
            return SPELL_AURA_PROC_FAILED;

        Unit* caster = owner;
        if (Unit* auraCaster = aura->GetCaster())
            if (owner->IsWithinDistInMap(auraCaster, VISIBILITY_DISTANCE_NORMAL))
                caster = auraCaster;

        caster->CastSpell(victim, triggerSpellId, true, nullptr, aura, caster->GetObjectGuid(), nullptr, procSpell);
        owner->AddProcCooldown(triggerSpellId, cooldown);

        TriggerElementalShell(owner);
        return SPELL_AURA_PROC_OK;
    }
};

struct spell_shaman_water_shield : public AuraScript
{
    void OnAfterApply(Aura* aura, bool /*apply*/) override
    {
        if (aura && aura->GetEffIndex() == EFFECT_INDEX_1)
            aura->GetTarget()->UpdateManaRegen();
    }

    void OnAuraChargesChanged(SpellAuraHolder* holder) override
    {
        if (holder && holder->GetTarget())
            holder->GetTarget()->UpdateManaRegen();
    }

    optional<SpellAuraProcResult> OnProc(Unit* owner, Unit* /*victim*/, uint32 /*damage*/, int32 /*originalAmount*/, Aura* aura, SpellEntry const* /*procSpell*/, uint32 /*procFlag*/, uint32 /*procEx*/, uint32 /*cooldown*/) override
    {
        if (!aura || aura->GetEffIndex() != EFFECT_INDEX_0 || !IsWaterShieldSpell(aura->GetSpellProto()))
            return nullopt;

        TriggerTidalWave(owner);
        TriggerElementalShell(owner);
        return nullopt;
    }
};

struct spell_shaman_earth_shield : public AuraScript
{
    optional<SpellAuraProcResult> OnProc(Unit* owner, Unit* /*victim*/, uint32 /*damage*/, int32 /*originalAmount*/, Aura* aura, SpellEntry const* /*procSpell*/, uint32 /*procFlag*/, uint32 /*procEx*/, uint32 /*cooldown*/) override
    {
        if (!aura || aura->GetEffIndex() != EFFECT_INDEX_0 || !IsEarthShieldSpell(aura->GetSpellProto()))
            return nullopt;

        TriggerElementalShell(owner);
        return nullopt;
    }

    // set bonus: resistances and less pushback for as long as the shield is up
    void OnAfterApply(Aura* aura, bool apply) override
    {
        if (!aura || aura->GetEffIndex() != EFFECT_INDEX_0)
            return;

        Unit* target = aura->GetTarget();
        if (!apply)
            target->RemoveAurasDueToSpell(SPELL_SHAMAN_EARTH_SHIELD_RESISTANCE);
        else if (target->HasAura(SPELL_SHAMAN_EARTH_SHIELD_SET_BONUS))
            target->CastSpell(target, SPELL_SHAMAN_EARTH_SHIELD_RESISTANCE, true, nullptr, aura);
    }
};

struct spell_shaman_improved_fire_totems : public AuraScript
{
    void OnAfterApply(Aura* aura, bool apply) override
    {
        if (!aura || aura->GetEffIndex() != EFFECT_INDEX_0 || !IsImprovedFireTotemsSpell(aura->GetId()))
            return;

        Unit* target = aura->GetTarget();
        RemoveImprovedSearingTotemAuras(target);
        if (!apply)
            return;

        if (uint32 spellId = GetImprovedSearingTotemSpell(target))
            target->CastSpell(target, spellId, true, nullptr, aura);
    }
};

struct spell_shaman_stoneskin : public AuraScript
{
    int32 OnAuraValueCalculate(Aura* aura, Unit* caster, Unit* /*target*/, SpellEntry const* /*spellProto*/, SpellEffectIndex effIdx, Item* /*castItem*/, int32 value) override
    {
        if (!aura || (effIdx != EFFECT_INDEX_0 && effIdx != EFFECT_INDEX_1))
            return value;

        Unit* modOwner = caster ? caster->GetSpellModOwner() : nullptr;
        int32 const pct = GetEnhancingTotemsStoneskinPct(modOwner);
        if (pct <= 0)
            return value;

        // the block bonus has only a placeholder of 1%, its real size is the talent's
        return effIdx == EFFECT_INDEX_1 ? pct : value * (100 + pct) / 100;
    }
};

struct spell_shaman_improved_water_shield : public AuraScript
{
    void OnManaRegenCalculate(Aura* aura, float& baseRegen, float& mp5Regen) override
    {
        if (!aura || aura->GetEffIndex() != EFFECT_INDEX_1 || !IsImprovedWaterShieldSpell(aura->GetId()))
            return;

        uint32 const charges = GetWaterShieldCharges(aura->GetTarget());
        if (!charges)
            return;

        if (SpellEntry const* talent = aura->GetSpellProto())
            mp5Regen += float(talent->CalculateSimpleValue(EFFECT_INDEX_0)) / 5.0f;

        int32 const pctTenths = std::max<int32>(aura->GetModifier()->m_amount, 0);
        if (pctTenths)
        {
            float const multiplier = (1000.0f + pctTenths * charges) / 1000.0f;
            baseRegen *= multiplier;
            mp5Regen *= multiplier;
        }
    }
};

struct spell_shaman_calming_winds : public AuraScript
{
    void OnThreatCalculate(Aura* aura, SpellEntry const* threatSpell, SpellSchoolMask schoolMask, float& threat) override
    {
        if (!aura || !IsCalmingWindsSpell(aura->GetId()) || !HasRockbiterEnchantment(aura->GetTarget()))
            return;

        if (aura->GetEffIndex() == EFFECT_INDEX_0)
        {
            if (!(schoolMask & SPELL_SCHOOL_MASK_NORMAL))
                return;
        }
        else if (aura->GetEffIndex() == EFFECT_INDEX_1)
        {
            if (!threatSpell || !aura->IsAffectedOnSpell(threatSpell))
                return;
        }
        else
            return;

        int32 const pct = std::abs(aura->GetModifier()->m_amount);
        if (pct > 0 && pct < 100)
            threat = threat * 100.0f / float(100 - pct);
    }
};

struct spell_shaman_lightning_strike_shield : public SpellScript
{
    bool OnEffectExecute(Spell* spell, SpellEffectIndex effIdx) const override
    {
        if (effIdx != EFFECT_INDEX_0 || !spell->m_casterUnit)
            return true;

        return TriggerEmpoweredElementalShield(spell, true);
    }
};

struct spell_shaman_stormhowl_trigger_elemental_shield : public SpellScript
{
    bool OnEffectExecute(Spell* spell, SpellEffectIndex effIdx) const override
    {
        if (effIdx != EFFECT_INDEX_0 || !spell->m_casterUnit)
            return true;

        return TriggerEmpoweredElementalShield(spell, false);
    }
};

struct spell_shaman_lightning_strike_nature_damage : public SpellScript
{
    void OnEffectDamageCalculate(Spell* spell, SpellEffectIndex effIdx, float& damage) const override
    {
        if (effIdx != EFFECT_INDEX_0 || !spell || !spell->m_casterUnit || !IsLightningStrikeNatureDamageSpell(spell->m_spellInfo->Id))
            return;

        Aura* stormstrike = GetStormstrikeAura(spell->m_casterUnit);
        if (!stormstrike)
            return;

        damage *= float(stormstrike->GetModifier()->m_amount + 100) / 100.0f;
    }

    void OnHit(Spell* spell, SpellMissInfo missInfo) const override
    {
        if (missInfo != SPELL_MISS_NONE || !spell || !spell->m_casterUnit || !IsLightningStrikeNatureDamageSpell(spell->m_spellInfo->Id))
            return;

        if (SpellAuraHolder* holder = spell->m_casterUnit->GetSpellAuraHolder(SPELL_SHAMAN_STORMSTRIKE_AURA))
            if (holder->DropAuraCharge())
                spell->m_casterUnit->RemoveSpellAuraHolder(holder);
    }
};

struct spell_shaman_stormstrike : public AuraScript
{
    optional<SpellProcEventTriggerCheck> OnCheckProc(Unit const* /*owner*/, Unit* /*victim*/, SpellAuraHolder* holder, SpellEntry const* procSpell, uint32 /*procFlag*/, uint32 /*procExtra*/, WeaponAttackType /*attType*/, bool /*isVictim*/) override
    {
        if (!holder || holder->GetId() != SPELL_SHAMAN_STORMSTRIKE_AURA)
            return nullopt;

        if (procSpell && IsLightningStrikeNatureDamageSpell(procSpell->Id))
            return SPELL_PROC_TRIGGER_FAILED;

        return nullopt;
    }
};

struct spell_shaman_thundercall : public AuraScript
{
    void OnPeriodicDamageCalculateAmount(Aura* aura, float& amount) override
    {
        if (!aura || aura->GetId() != SPELL_SHAMAN_THUNDERCALL || !aura->IsPersistent())
            return;

        DynamicObject* dynObj = static_cast<PersistentAreaAura*>(aura)->GetDynObject();
        uint32 const affectedCount = dynObj ? dynObj->GetAffectedCount() : m_lastAffectedCount;
        if (dynObj && affectedCount)
            m_lastAffectedCount = affectedCount;

        if (affectedCount > 1)
            amount /= affectedCount;
    }

private:
    uint32 m_lastAffectedCount = 0;
};

struct spell_shaman_healing_way : public AuraScript
{
    void OnSpellHealingBonusTaken(Aura* aura, WorldObject* /*caster*/, SpellEntry const* spellInfo, SpellEffectIndex /*effIdx*/, int32 /*healAmount*/, DamageEffectType /*damageType*/, uint32 /*stack*/, Spell* /*spell*/, float& takenTotalMod) override
    {
        if (!aura || aura->GetId() != SPELL_SHAMAN_HEALING_WAY || !IsHealingWayAffectedSpell(spellInfo))
            return;

        takenTotalMod *= (aura->GetModifier()->m_amount + 100.0f) / 100.0f;
    }
};

struct spell_shaman_totemic_slam : public SpellScript
{
    void OnEffectDamageCalculate(Spell* spell, SpellEffectIndex effIdx, float& damage) const override
    {
        if (effIdx != EFFECT_INDEX_0 || !spell || !spell->m_casterUnit || spell->m_spellInfo->Id != SPELL_SHAMAN_TOTEMIC_SLAM)
            return;

        float attackPowerMultiplier = 0.10f;
        if (spell->m_casterUnit->HasAura(SPELL_SHAMAN_ANCIENT_RITES_TOTEMIC_SLAM))
            attackPowerMultiplier += 0.05f;

        damage = spell->m_casterUnit->GetTotalAttackPowerValue(BASE_ATTACK) * attackPowerMultiplier;
    }

    void OnHit(Spell* spell, SpellMissInfo missInfo) const override
    {
        if (missInfo != SPELL_MISS_NONE || !spell || !spell->m_casterUnit || spell->m_spellInfo->Id != SPELL_SHAMAN_TOTEMIC_SLAM)
            return;

        Unit* target = spell->GetUnitTarget();
        if (!target || !target->IsAlive() || !spell->m_casterUnit->HasAura(SPELL_SHAMAN_ANCIENT_RITES_TOTEMIC_SLAM))
            return;

        spell->m_casterUnit->CastSpell(target, SPELL_SHAMAN_ANCIENT_RITES_KNOCKDOWN, true);
    }
};

struct spell_shaman_hex : public SpellScript
{
    void OnHit(Spell* spell, SpellMissInfo missInfo) const override
    {
        if (missInfo != SPELL_MISS_NONE || !spell || !spell->m_casterUnit || spell->m_spellInfo->Id != SPELL_SHAMAN_HEX)
            return;

        Unit* target = spell->GetUnitTarget();
        if (!target || !target->IsAlive() || !spell->m_casterUnit->HasAura(SPELL_SHAMAN_ANCIENT_RITES_HEX))
            return;

        spell->m_casterUnit->CastSpell(target, SPELL_SHAMAN_ANCIENT_RITES_FROGS, true);
    }
};

struct spell_shaman_call_of_earth : public AuraScript
{
    optional<SpellProcEventTriggerCheck> OnCheckProc(Unit const* owner, Unit* victim, SpellAuraHolder* holder, SpellEntry const* procSpell, uint32 procFlag, uint32 procExtra, WeaponAttackType /*attType*/, bool isVictim) override
    {
        if (!holder || !IsCallOfEarthSpell(holder->GetId()))
            return nullopt;
        // the tooltip says "direct damaging spells", older patch notes named only Nature spells
        if (!IsOffensiveDirectSpell(owner, victim, procSpell, procFlag, procExtra, isVictim))
            return SPELL_PROC_TRIGGER_FAILED;

        return HasEarthShield(owner)
            ? SPELL_PROC_TRIGGER_OK
            : SPELL_PROC_TRIGGER_FAILED;
    }

    optional<SpellAuraProcResult> OnProc(Unit* owner, Unit* /*victim*/, uint32 /*damage*/, int32 /*originalAmount*/, Aura* aura, SpellEntry const* /*procSpell*/, uint32 /*procFlag*/, uint32 /*procEx*/, uint32 /*cooldown*/) override
    {
        if (!aura || !IsCallOfEarthSpell(aura->GetId()))
            return nullopt;

        if (aura->GetEffIndex() != EFFECT_INDEX_2)
            return SPELL_AURA_PROC_CANT_TRIGGER;

        SpellAuraHolder* earthShield = GetActiveEarthShieldHolder(owner);
        if (!earthShield)
            return SPELL_AURA_PROC_FAILED;

        uint32 const maxCharges = GetEarthShieldMaxCharges(owner, earthShield);
        if (!maxCharges)
            return SPELL_AURA_PROC_FAILED;

        uint32 const replenish = std::max<int32>(aura->GetModifier()->m_amount, 0);
        if (!replenish)
            return SPELL_AURA_PROC_FAILED;

        uint32 const charges = std::min<uint32>(earthShield->GetAuraCharges() + replenish, maxCharges);
        if (charges != earthShield->GetAuraCharges())
            earthShield->SetAuraCharges(charges);

        earthShield->RefreshHolder();
        return SPELL_AURA_PROC_OK;
    }

    void OnPushbackResistCalculate(Aura* aura, SpellEntry const* spellInfo, int32& resistChance) override
    {
        if (aura->GetEffIndex() == EFFECT_INDEX_1 && spellInfo->HasEffect(SPELL_EFFECT_SCHOOL_DAMAGE) && HasEarthShield(aura->GetTarget()))
            resistChance += aura->GetModifier()->m_amount;
    }
};

struct spell_shaman_undertow : public AuraScript
{
    optional<SpellAuraProcResult> OnProc(Unit* owner, Unit* /*victim*/, uint32 /*amount*/, int32 /*originalAmount*/, Aura* aura, SpellEntry const* /*procSpell*/, uint32 /*procFlag*/, uint32 /*procEx*/, uint32 /*cooldown*/) override
    {
        if (!aura || !IsUndertowSpell(aura->GetId()))
            return nullopt;

        SpellAuraHolder* waterShield = GetActiveWaterShieldHolder(owner);
        if (!waterShield)
            return SPELL_AURA_PROC_FAILED;

        uint32 const maxCharges = GetWaterShieldMaxCharges(owner, waterShield);
        if (!maxCharges)
            return SPELL_AURA_PROC_FAILED;

        if (waterShield->GetAuraCharges() >= maxCharges)
        {
            // a globe is used up and gives its mana
            owner->CastSpell(owner, waterShield->GetSpellProto()->EffectTriggerSpell[EFFECT_INDEX_0], true);
            if (waterShield->DropAuraCharge())
                owner->RemoveSpellAuraHolder(waterShield);
            return SPELL_AURA_PROC_OK;
        }

        waterShield->SetAuraCharges(waterShield->GetAuraCharges() + 1);
        waterShield->RefreshHolder();
        return SPELL_AURA_PROC_OK;
    }
};

struct spell_shaman_tidal_surge : public AuraScript
{
    optional<SpellProcEventTriggerCheck> OnCheckProc(Unit const* owner, Unit* victim, SpellAuraHolder* holder, SpellEntry const* procSpell, uint32 procFlag, uint32 procExtra, WeaponAttackType /*attType*/, bool isVictim) override
    {
        if (!holder || !IsTidalSurgeSpell(holder->GetId()))
            return nullopt;

        if (!owner || !victim || isVictim || !procSpell || !victim->GetSpellAuraHolder(SPELL_SHAMAN_HEALING_WAY, owner->GetObjectGuid()))
            return SPELL_PROC_TRIGGER_FAILED;

        if (!(procFlag & PROC_FLAG_DEAL_HELPFUL_SPELL) || !(procExtra & (PROC_EX_NORMAL_HIT | PROC_EX_CRITICAL_HIT)))
            return SPELL_PROC_TRIGGER_FAILED;

        return nullopt;
    }

    optional<SpellAuraProcResult> OnProc(Unit* owner, Unit* /*victim*/, uint32 /*amount*/, int32 /*originalAmount*/, Aura* aura, SpellEntry const* procSpell, uint32 /*procFlag*/, uint32 /*procEx*/, uint32 /*cooldown*/) override
    {
        if (!aura || !IsTidalSurgeSpell(aura->GetId()) || !procSpell)
            return nullopt;

        int32 const pct = std::max<int32>(aura->GetModifier()->m_amount, 0);
        uint32 const mana = CalculateBasePowerCost(procSpell, owner) * pct / 100;
        if (mana)
            owner->EnergizeBySpell(owner, aura->GetSpellProto()->EffectTriggerSpell[aura->GetEffIndex()], mana, POWER_MANA);

        return SPELL_AURA_PROC_OK;
    }
};

struct spell_shaman_elemental_focus : public AuraScript
{
    optional<SpellAuraProcResult> OnProc(Unit* owner, Unit* /*victim*/, uint32 /*damage*/, int32 /*originalAmount*/, Aura* aura, SpellEntry const* /*procSpell*/, uint32 /*procFlag*/, uint32 /*procEx*/, uint32 /*cooldown*/) override
    {
        if (!owner || !aura || aura->GetEffIndex() != EFFECT_INDEX_0)
            return nullopt;

        uint32 triggerSpellId = aura->GetSpellProto()->EffectTriggerSpell[aura->GetEffIndex()];
        if (owner->HasAura(triggerSpellId))
            owner->RemoveAurasDueToSpellByCancel(triggerSpellId);

        if (owner->HasAura(SPELL_SHAMAN_IMPROVED_CLEARCASTING))
            owner->RemoveAurasDueToSpellByCancel(SPELL_SHAMAN_IMPROVED_CLEARCASTING);

        if (owner->HasAura(SPELL_SHAMAN_IMPROVED_CLEARCASTING_SET))
        {
            owner->CastSpell(owner, SPELL_SHAMAN_IMPROVED_CLEARCASTING, true, nullptr, aura);
            return SPELL_AURA_PROC_OK;
        }

        return nullopt;
    }
};

struct spell_shaman_elemental_weapons : public AuraScript
{
    void OnAfterApply(Aura* aura, bool apply) override
    {
        if (!aura || aura->GetEffIndex() != EFFECT_INDEX_0)
            return;

        uint32 const frostbrandSpellId = GetElementalWeaponsFrostbrandSpell(aura->GetId());
        if (!frostbrandSpellId)
            return;

        Unit* target = aura->GetTarget();
        if (!target)
            return;

        if (!apply)
        {
            target->RemoveAurasDueToSpell(frostbrandSpellId);
            return;
        }

        RemoveElementalWeaponsFrostbrandAuras(target);
        target->CastSpell(target, frostbrandSpellId, true, nullptr, aura);
    }

    optional<SpellProcEventTriggerCheck> OnCheckProc(Unit const* owner, Unit* /*victim*/, SpellAuraHolder* holder, SpellEntry const* procSpell, uint32 procFlag, uint32 procExtra, WeaponAttackType /*attType*/, bool isVictim) override
    {
        if (!holder || !IsElementalWeaponsSpell(holder->GetId()))
            return nullopt;

        if (isVictim)
            return SPELL_PROC_TRIGGER_FAILED;

        if (procSpell)
            return nullopt;

        if (!IsDamageDealtProc(procFlag, procExtra))
            return SPELL_PROC_TRIGGER_FAILED;

        if (HasEarthenBulwark(owner))
            return HasRockbiterEnchantment(owner) ? SPELL_PROC_TRIGGER_OK : SPELL_PROC_TRIGGER_FAILED;

        return (procFlag & PROC_FLAG_DEAL_MELEE_SWING) && HasRockbiterEnchantmentForSwing(owner, procFlag)
            ? SPELL_PROC_TRIGGER_OK
            : SPELL_PROC_TRIGGER_FAILED;
    }

    optional<SpellAuraProcResult> OnProc(Unit* owner, Unit* /*victim*/, uint32 damage, int32 /*originalAmount*/, Aura* aura, SpellEntry const* procSpell, uint32 procFlag, uint32 procEx, uint32 /*cooldown*/) override
    {
        if (!aura || !IsElementalWeaponsSpell(aura->GetId()))
            return nullopt;

        switch (aura->GetEffIndex())
        {
            case EFFECT_INDEX_0:
            case EFFECT_INDEX_1:
                return SPELL_AURA_PROC_CANT_TRIGGER;
            case EFFECT_INDEX_2:
                break;
            default:
                return nullopt;
        }

        if (!damage || !IsDamageDealtProc(procFlag, procEx))
            return SPELL_AURA_PROC_FAILED;

        bool const hasEarthenBulwark = HasEarthenBulwark(owner);
        if (hasEarthenBulwark && !HasRockbiterEnchantment(owner))
            return SPELL_AURA_PROC_FAILED;

        if (!hasEarthenBulwark &&
            (procSpell || !(procFlag & PROC_FLAG_DEAL_MELEE_SWING) || !HasRockbiterEnchantmentForSwing(owner, procFlag)))
            return SPELL_AURA_PROC_FAILED;

        CastElementalWeaponsTrigger(owner, aura, GetEarthenBulwarkBuildAmount(owner, aura, damage));
        return SPELL_AURA_PROC_OK;
    }
};

struct spell_shaman_earthen_bulwark : public AuraScript
{
    void OnAbsorb(Aura* aura, int32& currentAbsorb, int32& remainingDamage, bool& dropCharge, DamageEffectType /*damageType*/) override
    {
        int32 const absorbPct = GetEarthenBulwarkAbsorbPct(aura);
        if (absorbPct <= 0)
            return;

        dropCharge = false;
        currentAbsorb = std::min(currentAbsorb, remainingDamage * absorbPct / 100);
    }
};

struct spell_shaman_frostbrand_attack : public SpellScript
{
    void OnSpellCritChanceCalculate(Spell* spell, Unit const* victim, float& critChance) const override
    {
        Unit* caster = spell->m_casterUnit;
        if (!caster || !HasElementalWeaponsFrostbrand(caster) || !TargetHasCasterFrostShock(victim, caster))
            return;

        critChance = 100.0f;
    }
};

struct spell_shaman_lightning_speed : public AuraScript
{
    optional<SpellProcEventTriggerCheck> OnCheckProc(Unit const* /*owner*/, Unit* /*victim*/, SpellAuraHolder* /*holder*/, SpellEntry const* procSpell, uint32 /*procFlag*/, uint32 procExtra, WeaponAttackType /*attType*/, bool /*isVictim*/) override
    {
        // the end of a cast comes as an event of its own, only a hit rolls
        if (!procSpell || (procExtra & PROC_EX_CAST_END))
            return SPELL_PROC_TRIGGER_FAILED;

        if (procSpell->IsFitToFamily<SPELLFAMILY_SHAMAN, CF_SHAMAN_LIGHTNING_BOLT>())
            return roll_chance_u(10) ? SPELL_PROC_TRIGGER_OK : SPELL_PROC_TRIGGER_ROLL_FAILED;

        // the weapon's half and the Nature half of Lightning Strike each roll
        if (procSpell->IsFitToFamily<SPELLFAMILY_SHAMAN, CF_SHAMAN_LIGHTNING_STRIKE>())
            return roll_chance_u(15) ? SPELL_PROC_TRIGGER_OK : SPELL_PROC_TRIGGER_ROLL_FAILED;

        return SPELL_PROC_TRIGGER_FAILED;
    }
};

struct spell_shaman_rockbiter_proc : public SpellScript
{
    bool OnEffectExecute(Spell* spell, SpellEffectIndex effIdx) const override
    {
        if (effIdx != EFFECT_INDEX_0)
            return true;

        Unit* target = spell->GetUnitTarget();
        if (!target || !target->CanHaveThreatList() || !spell->m_casterUnit)
            return false;

        if (target->GetThreatManager().getThreat(spell->m_casterUnit))
            target->GetThreatManager().addThreat(spell->m_casterUnit, spell->damage * spell->m_casterUnit->GetAttackTime(BASE_ATTACK) / 1000);

        return false;
    }
};

struct spell_shaman_flametongue_proc : public SpellScript
{
    bool OnEffectExecute(Spell* spell, SpellEffectIndex effIdx) const override
    {
        if (effIdx != EFFECT_INDEX_0)
            return true;

        Unit* target = spell->GetUnitTarget();
        if (!target)
            return false;

        Item* weapon = spell->m_CastItem;
        if (!weapon)
        {
            Player* player = spell->m_casterUnit ? spell->m_casterUnit->ToPlayer() : nullptr;
            weapon = player ? player->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_MAINHAND) : nullptr;
            if (!weapon)
            {
                sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "spell_shaman_flametongue_proc: spell %u requires cast item or main-hand weapon", spell->m_spellInfo->Id);
                return false;
            }
        }

        int32 spellDamage = spell->m_caster->SpellBaseDamageBonusDone(spell->m_spellInfo->GetSpellSchoolMask());
        float weaponSpeed = (1.0f / IN_MILLISECONDS) * weapon->GetProto()->Delay;
        int32 totalDamage = int32((spell->damage + 3.85f * spellDamage) * 0.01f * weaponSpeed);
        if (spell->m_spellInfo->IsFitToFamily<SPELLFAMILY_SHAMAN, CF_SHAMAN_FLAMETONGUE_WEAPON>() &&
            spell->m_casterUnit && GetCasterFlameShock(spell->m_casterUnit, target))
        {
            if (Aura const* setBonus = spell->m_casterUnit->GetAura(SPELL_SHAMAN_FLAMETONGUE_DAMAGE_BONUS, EFFECT_INDEX_0))
                totalDamage += totalDamage * setBonus->GetBasePoints() / 100;
        }

        uint32 const attackId = spell->m_spellInfo->IsFitToFamily<SPELLFAMILY_SHAMAN, CF_SHAMAN_FLAMETONGUE_TOTEM>() ?
            SPELL_SHAMAN_FLAMETONGUE_ATTACK_TOTEM : SPELL_SHAMAN_FLAMETONGUE_ATTACK;
        spell->m_caster->CastCustomSpell(target, attackId, &totalDamage, nullptr, nullptr, true, weapon);
        return false;
    }
};

struct spell_shaman_molten_blast : public SpellScript
{
    void OnHit(Spell* spell, SpellMissInfo missInfo) const override
    {
        if (missInfo != SPELL_MISS_NONE || !spell->m_casterUnit)
            return;

        Unit* target = spell->GetUnitTarget();
        if (!target || !target->IsAlive())
            return;

        FocusSearingTotem(spell->m_casterUnit, target);

        SpellAuraHolder* flameShock = GetCasterFlameShock(spell->m_casterUnit, target);
        if (!flameShock)
            return;

        int32 const damage = CalculateImprovedMoltenBlastDamage(spell->m_casterUnit, flameShock);
        flameShock->RefreshHolder();

        if (damage > 0)
            spell->m_casterUnit->CastCustomSpell(target, SPELL_SHAMAN_REKINDLED_FLAME, &damage, nullptr, nullptr, true);
    }
};

// The splash and the aftershock are critical when the strike was, and never on their own: the second base point says so
// to spell_shaman_earthquake, neither spell has a second effect.
void CastEarthquakeAreaDamage(Unit* caster, SpellCastTargets&& targets, uint32 spellId, int32 damage, bool crit)
{
    SpellEntry const* spellInfo = sSpellMgr.GetSpellEntry(spellId);
    if (!spellInfo || damage <= 0)
        return;

    Spell* spell = new Spell(caster, spellInfo, true);
    spell->m_currentBasePoints[EFFECT_INDEX_0] = damage;
    spell->m_currentBasePoints[EFFECT_INDEX_1] = crit ? 1 : 0;
    spell->prepare(std::move(targets));
}

class EarthquakeAftershockEvent : public BasicEvent
{
public:
    EarthquakeAftershockEvent(Unit& caster, Position const& place, int32 damage, bool crit)
        : m_caster(caster), m_place(place), m_damage(damage), m_crit(crit) {}

    bool Execute(uint64 /*time*/, uint32 /*diff*/) override
    {
        SpellCastTargets targets;
        targets.setDestination(m_place.x, m_place.y, m_place.z);
        CastEarthquakeAreaDamage(&m_caster, std::move(targets), SPELL_SHAMAN_EARTHQUAKE_AFTERSHOCK, m_damage, m_crit);
        return true;
    }

private:
    Unit& m_caster;
    Position m_place;
    int32 m_damage;
    bool m_crit;
};

struct spell_shaman_earthquake : public SpellScript
{
    void OnTargetMapFilled(Spell* spell, SpellEffectIndex effIdx, uint32 /*targetMode*/, std::list<Unit*>& targets) const override
    {
        if (!spell || spell->m_spellInfo->Id != SPELL_SHAMAN_EARTHQUAKE_SPLASH || effIdx != EFFECT_INDEX_0)
            return;

        Unit* center = spell->GetUnitTarget();
        if (!center)
            return;

        ObjectGuid const centerGuid = center->GetObjectGuid();
        targets.remove_if([centerGuid](Unit const* target)
        {
            return target && target->GetObjectGuid() == centerGuid;
        });
    }

    void OnSpellCritChanceCalculate(Spell* spell, Unit const* /*victim*/, float& critChance) const override
    {
        // far below zero, so that no talent lifts it again
        if (!IsEarthquakeSpell(spell->m_spellInfo->Id))
            critChance = spell->m_currentBasePoints[EFFECT_INDEX_1] ? 100.0f : -1000.0f;
    }

    void OnEffectExecuted(Spell* spell, SpellEffectIndex effIdx) const override
    {
        if (m_handled || effIdx != EFFECT_INDEX_0 || !spell || !spell->m_casterUnit || !IsEarthquakeSpell(spell->m_spellInfo->Id))
            return;

        Unit* target = spell->GetUnitTarget();
        if (!target)
            return;

        SpellEntry const* splash = sSpellMgr.GetSpellEntry(SPELL_SHAMAN_EARTHQUAKE_SPLASH);
        SpellEntry const* aftershock = sSpellMgr.GetSpellEntry(SPELL_SHAMAN_EARTHQUAKE_AFTERSHOCK);
        if (!splash || !aftershock)
            return;

        int32 const initialDamage = int32(spell->GetTotalEffectDamage());
        if (initialDamage <= 0)
            return;

        m_handled = true;

        int32 const splashDamage = initialDamage * splash->CalculateSimpleValue(EFFECT_INDEX_0) / 100;
        bool crit = false;
        for (Spell::TargetInfo const& hit : spell->m_UniqueTargetInfo)
            if (hit.targetGUID == target->GetObjectGuid())
                crit = hit.isCrit;

        SpellCastTargets targets;
        targets.setUnitTarget(target);
        CastEarthquakeAreaDamage(spell->m_casterUnit, std::move(targets), SPELL_SHAMAN_EARTHQUAKE_SPLASH, splashDamage, crit);

        // Totem of Distant Tremors lets it come later
        int32 delay = 4000;
        if (Player* modOwner = spell->m_casterUnit->GetSpellModOwner())
            modOwner->ApplySpellMod(SPELL_SHAMAN_EARTHQUAKE_AFTERSHOCK, SPELLMOD_DURATION, delay);

        int32 const aftershockDamage = initialDamage * aftershock->CalculateSimpleValue(EFFECT_INDEX_0) / 100;
        spell->m_casterUnit->m_Events.AddEvent(new EarthquakeAftershockEvent(*spell->m_casterUnit, target->GetPosition(), aftershockDamage, crit),
            spell->m_casterUnit->m_Events.CalculateTime(delay));
    }

private:
    mutable bool m_handled = false;
};

// Deprecated in patch 1.17.2
struct spell_shaman_mana_tide : public AuraScript
{
    void OnPeriodicTrigger(Aura* aura, Unit* /*caster*/, Unit* target, WorldObject* /*targetObject*/, SpellEntry const*& spellInfo) override
    {
        uint32 triggerSpellId = aura->GetSpellProto()->EffectTriggerSpell[aura->GetEffIndex()];
        if (!triggerSpellId)
            return;

        int32 amount = aura->GetModifier()->m_amount;
        target->CastCustomSpell(target, triggerSpellId, &amount, nullptr, nullptr, true, nullptr, aura);
        spellInfo = nullptr;
    }
};

class AncientRitesLungeDamageEvent : public BasicEvent
{
public:
    AncientRitesLungeDamageEvent(Creature& wolf, ObjectGuid targetGuid, bool startMovement, uint32 arrivalChecks = 20)
        : m_wolf(wolf), m_targetGuid(targetGuid), m_startMovement(startMovement), m_arrivalChecks(arrivalChecks) {}

    bool Execute(uint64 /*time*/, uint32 /*diff*/) override
    {
        if (!m_wolf.IsAlive())
            return true;

        Unit* target = m_wolf.GetMap()->GetUnit(m_targetGuid);
        if (!target || !target->IsAlive() || !m_wolf.IsValidAttackTarget(target))
            return true;

        if (m_startMovement)
        {
            float const distance = m_wolf.GetDistance(target);
            uint32 const lungeDelay = uint32(distance * 1000.0f / 24.0f) + 100;

            m_wolf.SetTargetGuid(target->GetObjectGuid());
            m_wolf.Attack(target, true);
            m_wolf.CastSpell(&m_wolf, SPELL_SHAMAN_ANCIENT_RITES_LUNGE, true);
            m_wolf.GetMotionMaster()->MoveCharge(target, 0, true);
            m_wolf.m_Events.AddEvent(new AncientRitesLungeDamageEvent(m_wolf, m_targetGuid, false),
                m_wolf.m_Events.CalculateTime(lungeDelay));
            return true;
        }

        // The delay is the straight way at charge speed. On a detour the
        // wolf bites when it arrives, and not at all if it never does.
        if (!m_wolf.CanReachWithMeleeAutoAttack(target))
        {
            if (m_arrivalChecks)
                m_wolf.m_Events.AddEvent(new AncientRitesLungeDamageEvent(m_wolf, m_targetGuid, false, m_arrivalChecks - 1),
                    m_wolf.m_Events.CalculateTime(100));
            return true;
        }

        m_wolf.CastSpell(target, SPELL_SHAMAN_ANCIENT_RITES_LUNGE_DAMAGE, true);
        m_wolf.Attack(target, true);
        return true;
    }

private:
    Creature& m_wolf;
    ObjectGuid m_targetGuid;
    bool m_startMovement;
    uint32 m_arrivalChecks;
};

struct spell_shaman_feral_spirit : public SpellScript
{
    void OnSummonBeforeAdd(Spell* spell, Pet* summon, uint32 summonIndex) const override
    {
        if (!spell->m_casterUnit)
            return;

        summon->InitStatsForLevel(spell->m_casterUnit->GetLevel());
        summon->SetFollowAngle(PET_FOLLOW_ANGLE + summonIndex * M_PI_F);
    }

    void OnSummon(Spell* spell, Creature* summon) const override
    {
        if (!spell->m_casterUnit || !summon)
            return;

        if (!spell->m_casterUnit->HasAura(SPELL_SHAMAN_ANCIENT_RITES_FERAL_SPIRIT))
            return;

        ObjectGuid targetGuid = spell->m_casterUnit->GetTargetGuid();
        if (Player* player = spell->m_casterUnit->ToPlayer())
            targetGuid = player->GetSelectionGuid();

        Unit* target = targetGuid ? spell->m_casterUnit->GetMap()->GetUnit(targetGuid) : nullptr;
        if (!target || !spell->m_casterUnit->IsValidAttackTarget(target) || !spell->m_casterUnit->IsWithinDistInMap(target, 30.0f))
            return;

        summon->m_Events.AddEvent(new AncientRitesLungeDamageEvent(*summon, target->GetObjectGuid(), true),
            summon->m_Events.CalculateTime(1));
    }
};

struct spell_shaman_ghost_wolf_speed : public AuraScript
{
    void OnAfterApply(Aura* aura, bool /*apply*/) override
    {
        Unit* target = aura->GetTarget();
        SpellAuraHolder* ghostWolf = target->GetSpellAuraHolder(2645);
        if (!ghostWolf)
            return;

        Aura* speedAura = ghostWolf->GetAuraByEffectIndex(EFFECT_INDEX_1);
        if (!speedAura)
            return;

        speedAura->GetModifier()->m_amount = target->CalculateSpellEffectValue(target, ghostWolf->GetSpellProto(), EFFECT_INDEX_1);
        target->UpdateSpeed(MOVE_RUN, false);
    }
};

struct spell_shaman_calming_river : public AuraScript
{
    void OnAuraInit(Aura* aura) override
    {
        if (aura->GetEffIndex() == EFFECT_INDEX_0)
            aura->SetPeriodicTimer(5000);
    }

    void OnPeriodicTick(Aura* aura) override
    {
        Unit* target = aura->GetTarget();
        if (GetActiveWaterShieldHolder(target) && target->GetPower(POWER_MANA) != target->GetMaxPower(POWER_MANA))
            target->CastSpell(target, 47358, true, nullptr, aura);
    }
};

struct spell_shaman_totemic_recall : public SpellScript
{
    void OnDestroyTotem(Spell* spell, Totem* totem) const override
    {
        if (!spell->m_casterUnit || !totem)
            return;

        uint32 const spellId = totem->GetUInt32Value(UNIT_CREATED_BY_SPELL);
        SpellEntry const* spellInfo = sSpellMgr.GetSpellEntry(spellId);
        if (!spellInfo)
            return;

        int32 refundPct = spell->m_spellInfo->CalculateSimpleValue(EFFECT_INDEX_0);
        if (Player* modOwner = spell->m_casterUnit->GetSpellModOwner())
            modOwner->ApplySpellMod(spell->m_spellInfo->Id, SPELLMOD_ALL_EFFECTS, refundPct, spell);

        uint32 const manaCost = Spell::CalculatePowerCost(spellInfo, spell->m_casterUnit);
        uint32 const refund = manaCost * refundPct / 100;
        if (refund)
            spell->m_casterUnit->EnergizeBySpell(spell->m_casterUnit, spell->m_spellInfo->Id, refund, POWER_MANA);
    }
};

struct spell_spirit_armor : public AuraScript
{
    void OnAfterApply(Aura* aura, bool /*apply*/) override
    {
        aura->GetTarget()->UpdateArmor();
    }

    void OnThreatCalculate(Aura* aura, SpellEntry const* /*threatSpell*/, SpellSchoolMask /*schoolMask*/, float& threat) override
    {
        if (aura->GetModifier()->m_auraname != SPELL_AURA_MOD_THREAT)
            return;

        // the core has already added the talent's threat, which needs a shield
        Player const* player = aura->GetTarget()->ToPlayer();
        if (player && !player->HasItemFitToSpellReqirements(aura->GetSpellProto()))
            threat = threat * 100.0f / float(100 + aura->GetModifier()->m_amount);
    }
};
}

// set bonus buff: the next melee swing deals a share of its damage again as Nature damage
struct spell_shaman_echoed_thunder : public AuraScript
{
    optional<SpellAuraProcResult> OnProc(Unit* owner, Unit* victim, uint32 damage, int32 /*originalAmount*/, Aura* aura, SpellEntry const* /*procSpell*/, uint32 /*procFlag*/, uint32 /*procEx*/, uint32 cooldown) override
    {
        int32 basepoints[MAX_EFFECT_INDEX] = { int32(damage * aura->GetModifier()->m_amount / 100), 0, 0 };
        if (!basepoints[EFFECT_INDEX_0])
            return SPELL_AURA_PROC_CANT_TRIGGER;

        return owner->TriggerProccedSpell(victim, basepoints, SPELL_SHAMAN_ECHOED_THUNDER_DAMAGE, nullptr, aura, cooldown);
    }
};

// set bonus: a second Lightning Bolt with its damage reduced by the bonus's value
struct spell_shaman_lightning_bolt_duplication : public AuraScript
{
    optional<SpellAuraProcResult> OnProc(Unit* owner, Unit* victim, uint32 damage, int32 /*originalAmount*/, Aura* aura, SpellEntry const* /*procSpell*/, uint32 /*procFlag*/, uint32 /*procEx*/, uint32 cooldown) override
    {
        int32 basepoints[MAX_EFFECT_INDEX] = { int32(damage * (100 - aura->GetModifier()->m_amount) / 100), 0, 0 };
        if (basepoints[EFFECT_INDEX_0] <= 0)
            return SPELL_AURA_PROC_CANT_TRIGGER;

        return owner->TriggerProccedSpell(victim, basepoints, SPELL_SHAMAN_LIGHTNING_BOLT_COPY, nullptr, aura, cooldown);
    }
};

// Totem of Flowing Water: the party has the gift of the water totem that stands, as long as it stands
struct spell_shaman_flowing_water : public AuraScript
{
    static uint32 GetGift(Unit* owner)
    {
        Totem* totem = owner->GetTotem(TOTEM_SLOT_WATER);
        if (!totem || !totem->IsAlive())
            return 0;

        uint32 const totemSpell = totem->GetUInt32Value(UNIT_CREATED_BY_SPELL);
        switch (totemSpell)
        {
            case 5394:  // Healing Stream Totem
            case 6375:
            case 6377:
            case 10462:
            case 10463:
                return SPELL_SHAMAN_FLOWING_WATER_HEALING_STREAM;
            case 5675:  // Mana Spring Totem
            case 10495:
            case 10496:
            case 10497:
            case 24854: // Enamored Water Spirit's
                return SPELL_SHAMAN_FLOWING_WATER_MANA_SPRING;
            case 8170:  // Disease Cleansing Totem
                return SPELL_SHAMAN_FLOWING_WATER_DISEASE;
            case 8166:  // Poison Cleansing Totem
                return SPELL_SHAMAN_FLOWING_WATER_POISON;
            case 8184:  // Fire Resistance Totem
            case 10537:
            case 10538:
                return SPELL_SHAMAN_FLOWING_WATER_FIRE;
            default:
                return 0;
        }
    }

    static void SetGift(Unit* owner, uint32 gift, Aura* aura)
    {
        for (uint32 spellId = SPELL_SHAMAN_FLOWING_WATER_HEALING_STREAM; spellId <= SPELL_SHAMAN_FLOWING_WATER_FIRE; ++spellId)
        {
            bool const has = owner->GetSpellAuraHolder(spellId, owner->GetObjectGuid()) != nullptr;
            if (spellId == gift && !has)
                owner->CastSpell(owner, spellId, true, nullptr, aura);
            else if (spellId != gift && has)
                owner->RemoveAurasByCasterSpell(spellId, owner->GetObjectGuid());
        }
    }

    void OnAuraInit(Aura* aura) override
    {
        aura->SetPeriodicTimer(500);
    }

    void OnPeriodicTick(Aura* aura) override
    {
        SetGift(aura->GetTarget(), GetGift(aura->GetTarget()), aura);
    }

    void OnAfterApply(Aura* aura, bool apply) override
    {
        if (!apply)
            SetGift(aura->GetTarget(), 0, aura);
    }
};

// the gift of the Mana Spring Totem: each pulse (2 seconds, as the totem's) can restore 1% mana, 4 rage or 10 energy
struct spell_shaman_flowing_water_mana_spring : public AuraScript
{
    void OnAuraInit(Aura* aura) override
    {
        aura->SetPeriodicTimer(2000);
    }

    void OnPeriodicDummy(Aura* aura) override
    {
        Unit* target = aura->GetTarget();
        if (!target->IsAlive() || !roll_chance_u(10))
            return;

        switch (Powers const power = target->GetPowerType())
        {
            case POWER_MANA:
                target->EnergizeBySpell(target, aura->GetId(), target->GetMaxPower(POWER_MANA) / 100, power);
                break;
            case POWER_RAGE:
                target->EnergizeBySpell(target, aura->GetId(), 40, power);
                break;
            case POWER_ENERGY:
                target->EnergizeBySpell(target, aura->GetId(), 10, power);
                break;
            default:
                break;
        }
    }
};

struct spell_shaman_purge : public SpellScript
{
    void OnSuccessfulDispel(Spell* spell, SpellEffectIndex /*effIdx*/) const override
    {
        // Gift of the Gathering Storm
        if (spell->m_casterUnit && spell->m_casterUnit->HasAura(SPELL_SHAMAN_PURGE_HASTE_PASSIVE))
            spell->m_casterUnit->CastSpell(spell->m_casterUnit, SPELL_SHAMAN_PURGE_HASTE, true);
    }
};

struct spell_shaman_elemental_mastery : public SpellScript
{
    void OnCast(Spell* spell) const override
    {
        // Stormhowl Garb
        if (spell->m_casterUnit && spell->m_casterUnit->HasAura(SPELL_SHAMAN_STORMWOLFS_CUNNING_PASSIVE))
            spell->m_casterUnit->CastSpell(spell->m_casterUnit, SPELL_SHAMAN_STORMWOLFS_CUNNING, true);
    }
};

// Stormhowl Garb: a critical hit with a Nature spell starts the 12 seconds again
struct spell_shaman_stormwolfs_cunning : public AuraScript
{
    optional<SpellProcEventTriggerCheck> OnCheckProc(Unit const* /*owner*/, Unit* victim, SpellAuraHolder* /*holder*/, SpellEntry const* procSpell, uint32 procFlag, uint32 procExtra, WeaponAttackType /*attType*/, bool isVictim) override
    {
        if (isVictim || !victim || !procSpell || (procExtra & PROC_EX_CAST_END) || !(procExtra & PROC_EX_CRITICAL_HIT) ||
            !(procFlag & PROC_FLAG_DEAL_HARMFUL_SPELL) || !(procSpell->GetSpellSchoolMask() & SPELL_SCHOOL_MASK_NATURE))
            return SPELL_PROC_TRIGGER_FAILED;

        return SPELL_PROC_TRIGGER_OK;
    }

    optional<SpellAuraProcResult> OnProc(Unit* /*owner*/, Unit* /*victim*/, uint32 /*amount*/, int32 /*originalAmount*/, Aura* aura, SpellEntry const* /*procSpell*/, uint32 /*procFlag*/, uint32 /*procEx*/, uint32 /*cooldown*/) override
    {
        if (aura->GetEffIndex() == EFFECT_INDEX_1)
            aura->GetHolder()->RefreshHolder();

        return SPELL_AURA_PROC_OK;
    }
};

void AddSC_shaman_spell_scripts()
{
    RegisterSpellScript("spell_shaman_thunderhead", &GetSpellScript<spell_shaman_thunderhead>);
    RegisterSpellScript("spell_shaman_rockbiter_proc", &GetSpellScript<spell_shaman_rockbiter_proc>);
    RegisterSpellScript("spell_shaman_flametongue_proc", &GetSpellScript<spell_shaman_flametongue_proc>);
    RegisterSpellScript("spell_shaman_molten_blast", &GetSpellScript<spell_shaman_molten_blast>);
    RegisterSpellScript("spell_shaman_earthquake", &GetSpellScript<spell_shaman_earthquake>);
    RegisterSpellScript("spell_shaman_lightning_strike_shield", &GetSpellScript<spell_shaman_lightning_strike_shield>);
    RegisterSpellScript("spell_shaman_stormhowl_trigger_elemental_shield", &GetSpellScript<spell_shaman_stormhowl_trigger_elemental_shield>);
    RegisterSpellScript("spell_shaman_lightning_strike_nature_damage", &GetSpellScript<spell_shaman_lightning_strike_nature_damage>);
    RegisterSpellScript("spell_shaman_totemic_slam", &GetSpellScript<spell_shaman_totemic_slam>);
    RegisterSpellScript("spell_shaman_hex", &GetSpellScript<spell_shaman_hex>);
    RegisterAuraScript("spell_shaman_water_shield", &GetAuraScript<spell_shaman_water_shield>);
    RegisterAuraScript("spell_shaman_earth_shield", &GetAuraScript<spell_shaman_earth_shield>);
    RegisterAuraScript("spell_shaman_improved_fire_totems", &GetAuraScript<spell_shaman_improved_fire_totems>);
    RegisterAuraScript("spell_shaman_stoneskin", &GetAuraScript<spell_shaman_stoneskin>);
    RegisterAuraScript("spell_shaman_improved_water_shield", &GetAuraScript<spell_shaman_improved_water_shield>);
    RegisterAuraScript("spell_shaman_calming_winds", &GetAuraScript<spell_shaman_calming_winds>);
    RegisterAuraScript("spell_shaman_stormstrike", &GetAuraScript<spell_shaman_stormstrike>);
    RegisterAuraScript("spell_shaman_thundercall", &GetAuraScript<spell_shaman_thundercall>);
    RegisterAuraScript("spell_shaman_healing_way", &GetAuraScript<spell_shaman_healing_way>);
    RegisterAuraScript("spell_shaman_lightning_shield", &GetAuraScript<spell_shaman_lightning_shield>);
    RegisterAuraScript("spell_shaman_call_of_earth", &GetAuraScript<spell_shaman_call_of_earth>);
    RegisterAuraScript("spell_shaman_undertow", &GetAuraScript<spell_shaman_undertow>);
    RegisterAuraScript("spell_shaman_tidal_surge", &GetAuraScript<spell_shaman_tidal_surge>);
    RegisterAuraScript("spell_shaman_elemental_focus", &GetAuraScript<spell_shaman_elemental_focus>);
    RegisterAuraScript("spell_shaman_elemental_weapons", &GetAuraScript<spell_shaman_elemental_weapons>);
    RegisterAuraScript("spell_shaman_earthen_bulwark", &GetAuraScript<spell_shaman_earthen_bulwark>);
    RegisterSpellScript("spell_shaman_frostbrand_attack", &GetSpellScript<spell_shaman_frostbrand_attack>);
    RegisterAuraScript("spell_shaman_lightning_speed", &GetAuraScript<spell_shaman_lightning_speed>);
    RegisterAuraScript("spell_shaman_mana_tide", &GetAuraScript<spell_shaman_mana_tide>);
    RegisterSpellScript("spell_shaman_feral_spirit", &GetSpellScript<spell_shaman_feral_spirit>);
    RegisterAuraScript("spell_shaman_ghost_wolf_speed", &GetAuraScript<spell_shaman_ghost_wolf_speed>);
    RegisterAuraScript("spell_shaman_calming_river", &GetAuraScript<spell_shaman_calming_river>);
    RegisterSpellScript("spell_shaman_totemic_recall", &GetSpellScript<spell_shaman_totemic_recall>);
    RegisterAuraScript("spell_spirit_armor", &GetAuraScript<spell_spirit_armor>);
    RegisterAuraScript("spell_shaman_echoed_thunder", &GetAuraScript<spell_shaman_echoed_thunder>);
    RegisterAuraScript("spell_shaman_lightning_bolt_duplication", &GetAuraScript<spell_shaman_lightning_bolt_duplication>);
    RegisterAuraScript("spell_shaman_flowing_water", &GetAuraScript<spell_shaman_flowing_water>);
    RegisterAuraScript("spell_shaman_flowing_water_mana_spring", &GetAuraScript<spell_shaman_flowing_water_mana_spring>);
    RegisterSpellScript("spell_shaman_purge", &GetSpellScript<spell_shaman_purge>);
    RegisterSpellScript("spell_shaman_elemental_mastery", &GetSpellScript<spell_shaman_elemental_mastery>);
    RegisterAuraScript("spell_shaman_stormwolfs_cunning", &GetAuraScript<spell_shaman_stormwolfs_cunning>);
}
