// SPDX-License-Identifier: GPL-2.0-or-later
// Tortoise item spell scripts (src/scripts/spells/spell_item.cpp of the Tortoise core), shared declarations.
// The scripts are split over several .cpp files by item group so that each one builds fast; the enums
// and helper functions of the Tortoise file (spell_item.cpp:5-167) live here.
#pragma once

#include "scriptPCH.h"
#include "Config/Config.h"
#include "Item.h"
#include "Player.h"
#include "SpellClassMask.h"
#include "SpellModifier.h"
#include <cmath>

namespace mod_spells_item
{
// Tortoise spell_item.cpp:5
enum ItemSpells
{
    SPELL_ITEM_IMPENDING_DOOM = 44080,
    SPELL_ITEM_ACID_BLAST = 58186,
    SPELL_ITEM_FROST_BLAST = 58187,
    SPELL_ITEM_FLAME_BLAST = 58188,
    SPELL_ITEM_RECKLESS_THRASH = 58138,
    SPELL_ITEM_BROKEN_WILL_SNARE = 58132,
    SPELL_ITEM_BROKEN_WILL_ROOT = 58133,
    SPELL_ITEM_ENDLESS_BOND_SELF = 58125,
    SPELL_ITEM_ENDLESS_BOND_TARGET = 58126,
    SPELL_ITEM_CACOPHONY_OF_KNOWLEDGE = 58232,
};

enum MoonwhisperBundleOfBeads
{
    QUEST_BOUND_IN_STONE = 42051,

    SPELL_BUNDLE_OF_BEADS_CHANNEL = 37098,

    MAP_KALIMDOR = 1,
    ZONE_MOONWHISPER_COAST = 5642,

    AREA_SHRINE_OF_CYCLONES = 5655,
    AREA_SHRINE_OF_BLAZES = 5665,
    AREA_SHRINE_OF_CRAGS = 5666,

    KILL_CREDIT_SHRINE_OF_CYCLONES = 60357,
    KILL_CREDIT_SHRINE_OF_BLAZES = 60358,
    KILL_CREDIT_SHRINE_OF_CRAGS = 60359
};


// Tortoise spell_item.cpp:37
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

inline void RegisterSpellScript(char const* name, SpellScript* (*getter)(SpellEntry const*))
{
    Script* script = new Script;
    script->Name = name;
    script->GetSpellScript = getter;
    script->RegisterSelf();
}

inline void RegisterAuraScript(char const* name, AuraScript* (*getter)(SpellEntry const*))
{
    Script* script = new Script;
    script->Name = name;
    script->GetAuraScript = getter;
    script->RegisterSelf();
}

// Tortoise spell_item.cpp:65
inline uint32 GetClassBuffForTarget(Unit* target, uint32 healerBuff, uint32 casterBuff, uint32 meleeBuff, uint32 armorBuff)
{
    if (!target)
        return 0;

    switch (target->GetClass())
    {
        case CLASS_PALADIN:
        case CLASS_PRIEST:
        case CLASS_SHAMAN:
        case CLASS_DRUID:
            return healerBuff;
        case CLASS_MAGE:
        case CLASS_WARLOCK:
            return casterBuff;
        case CLASS_HUNTER:
        case CLASS_ROGUE:
            return meleeBuff;
        case CLASS_WARRIOR:
            return armorBuff;
        default:
            return 0;
    }
}

inline bool HasLightningShield(Unit* target)
{
    if (!target)
        return false;

    Unit::SpellAuraHolderMap const& auras = target->GetSpellAuraHolderMap();
    for (const auto& aura : auras)
    {
        SpellEntry const* spellInfo = aura.second->GetSpellProto();
        if (spellInfo->IsFitToFamily<SPELLFAMILY_SHAMAN, CF_SHAMAN_LIGHTNING_SHIELD>())
            return true;
    }

    return false;
}

inline bool IsUndeadOrDemon(Unit const* target)
{
    if (!target)
        return false;

    uint32 const creatureType = target->GetCreatureType();
    return creatureType == CREATURE_TYPE_UNDEAD || creatureType == CREATURE_TYPE_DEMON;
}

inline int32 CalculatePysanSealOfRighteousnessDamage(Player* player, Aura* aura)
{
    constexpr float maxWeaponSpeed = 4.0f;
    constexpr float minWeaponSpeed = 1.5f;
    constexpr float twoHandedCoefficient = 0.125f;

    Item* item = player->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_MAINHAND);
    float weaponSpeed = (item ? item->GetProto()->Delay : BASE_ATTACK_TIME) / 1000.0f;

    float minDmg = aura->GetModifier()->m_amount / 87.0f;
    float maxDmg = aura->GetModifier()->m_amount / 25.0f;
    float damageBasePoints = (maxDmg - minDmg) * ((weaponSpeed - minWeaponSpeed) / (maxWeaponSpeed - minWeaponSpeed)) + minDmg;
    int32 damagePoint = urand(0, 1) ? floor(damageBasePoints) : ceil(damageBasePoints);

    SpellEntry const* auraSpell = aura->GetSpellProto();
    float coefficient = twoHandedCoefficient;
    coefficient *= weaponSpeed;

    if (Player* modOwner = player->GetSpellModOwner())
    {
        coefficient *= 100.0f;
        modOwner->ApplySpellMod(auraSpell->Id, SPELLMOD_SPELL_BONUS_DAMAGE, coefficient, nullptr);
        coefficient /= 100.0f;
    }

    int32 const spellPower = player->SpellBaseDamageBonusDone(auraSpell->GetSpellSchoolMask());
    return damagePoint + int32(spellPower * coefficient);
}

inline void TriggerPysanActiveSeal(Player* player, Unit* target, Spell* spell)
{
    Unit::AuraList const& procAuras = player->GetAurasByType(SPELL_AURA_PROC_TRIGGER_SPELL);
    for (Aura* aura : procAuras)
    {
        SpellEntry const* auraSpell = aura->GetSpellProto();
        if (!auraSpell || !auraSpell->IsSealSpell() || aura->GetEffIndex() != EFFECT_INDEX_0)
            continue;

        uint32 const triggerSpellId = auraSpell->EffectTriggerSpell[EFFECT_INDEX_0];
        if (!triggerSpellId)
            return;

        if (auraSpell->IsFitToFamilyMask(uint64(1) << 36))
        {
            int32 damagePoint = CalculatePysanSealOfRighteousnessDamage(player, aura);
            player->CastCustomSpell(target, triggerSpellId, &damagePoint, nullptr, nullptr, true, nullptr, aura, player->GetObjectGuid(), spell->m_spellInfo);
        }
        else
            player->CastSpell(target, triggerSpellId, true, nullptr, aura, player->GetObjectGuid(), nullptr, spell->m_spellInfo);

        return;
    }
}

// Spell::m_damage and Spell::m_selfContainer are protected in the core and have no accessors: read them
// through member pointers named via a derived class (Tortoise Spell.h:516 ClearSelfContainer, GetTotalEffectDamage).
struct SpellAccess : public Spell
{
    static constexpr float Spell::* DamagePtr() { return &SpellAccess::m_damage; }
    static constexpr Spell** Spell::* SelfContainerPtr() { return &SpellAccess::m_selfContainer; }
};

inline float GetTotalEffectDamage(Spell const* spell)
{
    return spell->*SpellAccess::DamagePtr();
}

inline void ClearSelfContainer(Spell* spell)
{
    Spell** container = spell->*SpellAccess::SelfContainerPtr();
    if (container)
        *container = nullptr;
}

void RegisterItemProcsA();
void RegisterItemProcsB();
void RegisterItemGadgets();
void RegisterItemQuest();
void RegisterItemSummons();
void RegisterItemMisc();

} // namespace mod_spells_item
