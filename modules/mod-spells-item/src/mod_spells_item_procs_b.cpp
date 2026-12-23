// SPDX-License-Identifier: GPL-2.0-or-later
// Tortoise item spell scripts, group procs_b: ported verbatim to the MCM core's spell and aura script API.
// Each struct carries the Tortoise file and line it was taken from.
#include "mod_spells_item.h"
#include <algorithm>
#include <cstdlib>

namespace mod_spells_item
{
namespace
{
// Tortoise spell_item.cpp:491
struct spell_item_dreamwalker_healing_touch : public AuraScript
{
    optional<SpellAuraProcResult> OnProc(Unit* owner, Unit* /*victim*/, uint32 /*damage*/, int32 /*originalAmount*/, Aura* aura, SpellEntry const* procSpell, uint32 /*procFlag*/, uint32 /*procEx*/, uint32 /*cooldown*/) override
    {
        if (!procSpell)
            return SPELL_AURA_PROC_FAILED;

        int32 mana = int32(procSpell->manaCost * 30 / 100);
        owner->CastCustomSpell(owner, 28742, &mana, nullptr, nullptr, true, nullptr, aura);
        return SPELL_AURA_PROC_OK;
    }
};

// Tortoise spell_item.cpp:504
struct spell_item_healing_touch_refund : public AuraScript
{
    optional<SpellAuraProcResult> OnProc(Unit* owner, Unit* /*victim*/, uint32 /*damage*/, int32 /*originalAmount*/, Aura* aura, SpellEntry const* /*procSpell*/, uint32 /*procFlag*/, uint32 /*procEx*/, uint32 /*cooldown*/) override
    {
        owner->CastSpell(owner, 28848, true, nullptr, aura);
        return SPELL_AURA_PROC_OK;
    }
};

// Tortoise spell_item.cpp:513
struct spell_item_dreamwalker_rejuvenation : public AuraScript
{
    optional<SpellAuraProcResult> OnProc(Unit* owner, Unit* victim, uint32 /*damage*/, int32 /*originalAmount*/, Aura* aura, SpellEntry const* procSpell, uint32 /*procFlag*/, uint32 /*procEx*/, uint32 /*cooldown*/) override
    {
        if (!victim || !victim->IsAlive() || !procSpell || !procSpell->IsFitToFamily<SPELLFAMILY_DRUID, CF_DRUID_REJUVENATION>())
            return SPELL_AURA_PROC_FAILED;

        uint32 triggerSpellId = 0;
        switch (victim->GetPowerType())
        {
            case POWER_MANA: triggerSpellId = 28722; break;
            case POWER_RAGE: triggerSpellId = 28723; break;
            case POWER_ENERGY: triggerSpellId = 28724; break;
        }

        if (!triggerSpellId)
            return SPELL_AURA_PROC_FAILED;

        owner->CastSpell(victim, triggerSpellId, true, nullptr, aura);
        return SPELL_AURA_PROC_OK;
    }
};

// Tortoise spell_item.cpp:536
struct spell_item_dreamwalker_regrowth : public AuraScript
{
    optional<SpellAuraProcResult> OnProc(Unit* owner, Unit* victim, uint32 /*damage*/, int32 /*originalAmount*/, Aura* aura, SpellEntry const* procSpell, uint32 /*procFlag*/, uint32 /*procEx*/, uint32 /*cooldown*/) override
    {
        if (!victim || !victim->IsAlive() || !procSpell || !procSpell->IsFitToFamily<SPELLFAMILY_DRUID, CF_DRUID_REGROWTH>())
            return SPELL_AURA_PROC_FAILED;

        owner->CastSpell(victim, 28750, true, nullptr, aura);
        return SPELL_AURA_PROC_OK;
    }
};

// Tortoise spell_item.cpp:548
struct spell_item_holy_power : public AuraScript
{
    optional<SpellAuraProcResult> OnProc(Unit* owner, Unit* victim, uint32 /*damage*/, int32 /*originalAmount*/, Aura* aura, SpellEntry const* /*procSpell*/, uint32 /*procFlag*/, uint32 /*procEx*/, uint32 /*cooldown*/) override
    {
        uint32 triggerSpellId = GetClassBuffForTarget(victim, 28795, 28793, 28791, 28790);
        if (!triggerSpellId)
            return SPELL_AURA_PROC_FAILED;

        owner->CastSpell(victim, triggerSpellId, true, nullptr, aura);
        return SPELL_AURA_PROC_OK;
    }
};

// Tortoise spell_item.cpp:561
struct spell_item_earthshatterer_t3 : public SpellScript
{
    bool OnEffectExecute(Spell* spell, SpellEffectIndex /*effIdx*/) const override
    {
        if (!spell->m_triggeredBySpellInfo || spell->m_triggeredBySpellInfo->Id != 28820)
            return true;

        Unit* target = spell->GetUnitTarget();
        if (!target || target->GetTypeId() != TYPEID_PLAYER)
            return false;

        if (!HasLightningShield(target))
            target->RemoveAurasDueToSpell(28820);

        return false;
    }
};

// Tortoise spell_item.cpp:579
struct spell_item_earthshatterer_t3_aura : public AuraScript
{
    void OnPeriodicTrigger(Aura* /*aura*/, Unit* /*caster*/, Unit* target, WorldObject* /*targetObject*/, SpellEntry const*& spellInfo) override
    {
        if (target && !HasLightningShield(target))
            target->RemoveAurasDueToSpell(28820);

        spellInfo = nullptr;
    }
};

// Tortoise spell_item.cpp:590
struct spell_item_totemic_power : public AuraScript
{
    optional<SpellAuraProcResult> OnProc(Unit* owner, Unit* victim, uint32 /*damage*/, int32 /*originalAmount*/, Aura* aura, SpellEntry const* /*procSpell*/, uint32 /*procFlag*/, uint32 /*procEx*/, uint32 /*cooldown*/) override
    {
        uint32 triggerSpellId = GetClassBuffForTarget(victim, 28824, 28825, 28826, 28827);
        if (!triggerSpellId)
            return SPELL_AURA_PROC_FAILED;

        owner->CastSpell(victim, triggerSpellId, true, nullptr, aura);
        return SPELL_AURA_PROC_OK;
    }
};

// Tortoise spell_item.cpp:603
struct spell_item_lesser_healing_wave_relic : public AuraScript
{
    optional<SpellAuraProcResult> OnProc(Unit* owner, Unit* /*victim*/, uint32 /*damage*/, int32 /*originalAmount*/, Aura* aura, SpellEntry const* /*procSpell*/, uint32 /*procFlag*/, uint32 /*procEx*/, uint32 /*cooldown*/) override
    {
        owner->CastSpell(owner, 28850, true, nullptr, aura);
        return SPELL_AURA_PROC_OK;
    }
};

// Tortoise spell_item.cpp:612
struct spell_item_ten_storms_lightning_shield : public AuraScript
{
    optional<SpellAuraProcResult> OnProc(Unit* owner, Unit* victim, uint32 /*damage*/, int32 /*originalAmount*/, Aura* aura, SpellEntry const* /*procSpell*/, uint32 /*procFlag*/, uint32 /*procEx*/, uint32 cooldown) override
    {
        if (!victim)
            return SPELL_AURA_PROC_FAILED;

        // the proc's cooldown (spell_proc_event) is the script's to keep
        uint32 const triggerSpellId = aura->GetId() == 23551 ? 23552 : 27635;
        SpellEntry const* triggerSpell = sSpellMgr.GetSpellEntry(triggerSpellId);
        if (!triggerSpell)
            return SPELL_AURA_PROC_FAILED;

        if (cooldown && owner->GetCooldownMap().FindBySpellId(triggerSpellId) != owner->GetCooldownMap().end())
            return SPELL_AURA_PROC_FAILED;

        owner->CastSpell(victim, triggerSpellId, true, nullptr, aura);
        if (cooldown)
            owner->AddCooldown(triggerSpell, nullptr, false, cooldown * IN_MILLISECONDS);
        return SPELL_AURA_PROC_OK;
    }
};

// Tortoise spell_item.cpp:624
struct spell_item_mana_surge : public AuraScript
{
    optional<SpellAuraProcResult> OnProc(Unit* owner, Unit* /*victim*/, uint32 /*damage*/, int32 /*originalAmount*/, Aura* aura, SpellEntry const* procSpell, uint32 /*procFlag*/, uint32 /*procEx*/, uint32 /*cooldown*/) override
    {
        if (!procSpell)
            return SPELL_AURA_PROC_FAILED;

        int32 mana = procSpell->manaCost * 35 / 100;
        owner->CastCustomSpell(owner, 23571, &mana, nullptr, nullptr, true, nullptr, aura);
        return SPELL_AURA_PROC_OK;
    }
};

// Tortoise spell_item.cpp:637
struct spell_item_unrelenting_strikes : public AuraScript
{
    optional<SpellProcEventTriggerCheck> OnCheckProc(Unit const* owner, Unit* /*victim*/, SpellAuraHolder* /*holder*/, SpellEntry const* /*procSpell*/, uint32 /*procFlag*/, uint32 /*procExtra*/, WeaponAttackType /*attType*/, bool isVictim) override
    {
        if (isVictim || !owner || !owner->IsExtraAttacksLocked())
            return SPELL_PROC_TRIGGER_FAILED;

        return {};
    }
};

// Tortoise spell_item.cpp:648
struct spell_item_purging_flames : public SpellScript
{
    void OnHit(Spell* spell, SpellMissInfo missInfo) const override
    {
        if (missInfo != SPELL_MISS_NONE || !spell->m_casterUnit)
            return;

        Unit* target = spell->GetUnitTarget();
        if (!target || target->GetCreatureType() != CREATURE_TYPE_UNDEAD)
            return;

        spell->m_casterUnit->CastSpell(target, 44075, true);
    }
};

// Tortoise spell_item.cpp:663
struct spell_item_opportunistic_strike : public SpellScript
{
    void OnEffectDamageCalculate(Spell* spell, SpellEffectIndex effIdx, float& damage) const override
    {
        if (effIdx != EFFECT_INDEX_0 || !spell->m_casterUnit)
            return;

        Unit* target = spell->GetUnitTarget();
        if (!target || target->HasInArc(spell->m_casterUnit))
            return;

        damage *= 1.35f;
    }
};

// Tortoise spell_item.cpp:678
struct spell_item_wild_regeneration : public AuraScript
{
    optional<SpellAuraProcResult> OnProc(Unit* /*owner*/, Unit* /*victim*/, uint32 damage, int32 /*originalAmount*/, Aura* aura, SpellEntry const* /*procSpell*/, uint32 /*procFlag*/, uint32 /*procEx*/, uint32 /*cooldown*/) override
    {
        Unit* target = aura ? aura->GetTarget() : nullptr;
        if (!target || !damage)
            return SPELL_AURA_PROC_FAILED;

        if (!target->HealthBelowPct(35) && !target->HealthBelowPctDamaged(35, damage))
            return SPELL_AURA_PROC_FAILED;

        return {};
    }
};

// Tortoise spell_item.cpp:693
struct spell_item_impending_doom : public AuraScript
{
    optional<SpellAuraProcResult> OnProc(Unit* owner, Unit* /*victim*/, uint32 damage, int32 /*originalAmount*/, Aura* aura, SpellEntry const* procSpell, uint32 /*procFlag*/, uint32 /*procEx*/, uint32 /*cooldown*/) override
    {
        if (!owner || !aura || !procSpell || !damage)
            return SPELL_AURA_PROC_FAILED;

        if (procSpell->Id == SPELL_ITEM_IMPENDING_DOOM || !(procSpell->GetSpellSchoolMask() & SPELL_SCHOOL_MASK_SHADOW))
            return SPELL_AURA_PROC_FAILED;

        Unit* caster = aura->GetCaster();
        if (!caster)
            return SPELL_AURA_PROC_FAILED;

        SpellEntry const* spellInfo = aura->GetSpellProto();
        uint32 doomDamage = uint32(std::max(0, int32(aura->GetModifier()->m_amount)) * 120 / 100);
        if (!doomDamage)
            return SPELL_AURA_PROC_FAILED;

        uint32 absorb = 0;
        int32 resist = 0;
        owner->CalculateDamageAbsorbAndResist(caster, spellInfo->GetSpellSchoolMask(), SPELL_DIRECT_DAMAGE, doomDamage, &absorb, &resist, spellInfo);
        caster->DealDamageMods(owner, doomDamage, &absorb);
        caster->SendSpellNonMeleeDamageLog(owner, spellInfo->Id, doomDamage, spellInfo->GetSpellSchoolMask(), absorb, resist, false, 0, false);

        uint32 const bonus = resist < 0 ? uint32(std::abs(resist)) : 0;
        uint32 const malus = resist > 0 ? absorb + uint32(resist) : absorb;
        uint32 const finalDamage = doomDamage + bonus <= malus ? 0 : doomDamage + bonus - malus;

        owner->RemoveAurasByCasterSpell(spellInfo->Id, aura->GetCasterGuid());

        CleanDamage cleanDamage(0, BASE_ATTACK, MELEE_HIT_NORMAL, absorb, resist);
        caster->DealDamage(owner, finalDamage, &cleanDamage, SPELL_DIRECT_DAMAGE, spellInfo->GetSpellSchoolMask(), spellInfo, false, nullptr, true);
        return SPELL_AURA_PROC_OK;
    }
};
}

void RegisterItemProcsB()
{
    RegisterAuraScript("spell_item_dreamwalker_healing_touch", &GetAuraScript<spell_item_dreamwalker_healing_touch>);
    RegisterAuraScript("spell_item_healing_touch_refund", &GetAuraScript<spell_item_healing_touch_refund>);
    RegisterAuraScript("spell_item_dreamwalker_rejuvenation", &GetAuraScript<spell_item_dreamwalker_rejuvenation>);
    RegisterAuraScript("spell_item_dreamwalker_regrowth", &GetAuraScript<spell_item_dreamwalker_regrowth>);
    RegisterAuraScript("spell_item_holy_power", &GetAuraScript<spell_item_holy_power>);
    RegisterSpellScript("spell_item_earthshatterer_t3", &GetSpellScript<spell_item_earthshatterer_t3>);
    RegisterAuraScript("spell_item_earthshatterer_t3_aura", &GetAuraScript<spell_item_earthshatterer_t3_aura>);
    RegisterAuraScript("spell_item_totemic_power", &GetAuraScript<spell_item_totemic_power>);
    RegisterAuraScript("spell_item_lesser_healing_wave_relic", &GetAuraScript<spell_item_lesser_healing_wave_relic>);
    RegisterAuraScript("spell_item_ten_storms_lightning_shield", &GetAuraScript<spell_item_ten_storms_lightning_shield>);
    RegisterAuraScript("spell_item_mana_surge", &GetAuraScript<spell_item_mana_surge>);
    RegisterAuraScript("spell_item_unrelenting_strikes", &GetAuraScript<spell_item_unrelenting_strikes>);
    RegisterSpellScript("spell_item_purging_flames", &GetSpellScript<spell_item_purging_flames>);
    RegisterSpellScript("spell_item_opportunistic_strike", &GetSpellScript<spell_item_opportunistic_strike>);
    RegisterAuraScript("spell_item_wild_regeneration", &GetAuraScript<spell_item_wild_regeneration>);
    RegisterAuraScript("spell_item_impending_doom", &GetAuraScript<spell_item_impending_doom>);
}

} // namespace mod_spells_item
