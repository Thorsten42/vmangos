// SPDX-License-Identifier: GPL-2.0-or-later
// Tortoise item spell scripts, group procs_a: ported verbatim to the MCM core's spell and aura script API.
// Each struct carries the Tortoise file and line it was taken from.
#include "mod_spells_item.h"
#include <algorithm>

namespace mod_spells_item
{
namespace
{
// Tortoise spell_item.cpp:169
struct spell_item_persistent_shield : public AuraScript
{
    optional<SpellAuraProcResult> OnProc(Unit* owner, Unit* victim, uint32 damage, int32 /*originalAmount*/, Aura* aura, SpellEntry const* /*procSpell*/, uint32 /*procFlag*/, uint32 /*procEx*/, uint32 /*cooldown*/) override
    {
        if (!victim)
            return SPELL_AURA_PROC_FAILED;

        int32 absorb = damage * 15 / 100;
        owner->CastCustomSpell(victim, 26470, &absorb, nullptr, nullptr, true, nullptr, aura);
        return SPELL_AURA_PROC_OK;
    }
};

// Tortoise spell_item.cpp:182
struct spell_item_oracle_healing_bonus : public AuraScript
{
    optional<SpellAuraProcResult> OnProc(Unit* owner, Unit* /*victim*/, uint32 damage, int32 /*originalAmount*/, Aura* aura, SpellEntry const* /*procSpell*/, uint32 /*procFlag*/, uint32 /*procEx*/, uint32 /*cooldown*/) override
    {
        int32 heal = int32(damage * 0.1f);
        if (!heal)
            return SPELL_AURA_PROC_FAILED;

        owner->CastCustomSpell(owner, 26170, &heal, nullptr, nullptr, true, nullptr, aura);
        return SPELL_AURA_PROC_OK;
    }
};

// Tortoise spell_item.cpp:195
struct spell_item_greater_heal_t3 : public AuraScript
{
    optional<SpellAuraProcResult> OnProc(Unit* owner, Unit* /*victim*/, uint32 /*damage*/, int32 /*originalAmount*/, Aura* aura, SpellEntry const* /*procSpell*/, uint32 /*procFlag*/, uint32 /*procEx*/, uint32 /*cooldown*/) override
    {
        owner->CastSpell(owner, 28810, true, nullptr, aura);
        return SPELL_AURA_PROC_OK;
    }
};

// Tortoise spell_item.cpp:204
struct spell_item_corrupted_healing : public AuraScript
{
    optional<SpellAuraProcResult> OnProc(Unit* owner, Unit* victim, uint32 /*damage*/, int32 /*originalAmount*/, Aura* aura, SpellEntry const* procSpell, uint32 /*procFlag*/, uint32 /*procEx*/, uint32 /*cooldown*/) override
    {
        if (!victim || !procSpell || !procSpell->HasEffect(SPELL_EFFECT_HEAL))
            return SPELL_AURA_PROC_FAILED;

        owner->CastSpell(victim, 23402, true, nullptr, aura);
        return SPELL_AURA_PROC_OK;
    }
};

// Tortoise spell_item.cpp:216
struct spell_item_vial_of_potent_venoms : public AuraScript
{
    optional<SpellProcEventTriggerCheck> OnCheckProc(Unit const* /*owner*/, Unit* /*victim*/, SpellAuraHolder* /*holder*/, SpellEntry const* procSpell, uint32 /*procFlag*/, uint32 /*procExtra*/, WeaponAttackType /*attType*/, bool /*isVictim*/) override
    {
        if (!procSpell)
            return SPELL_PROC_TRIGGER_FAILED;

        if (procSpell->IsAreaOfEffectSpell())
            return SPELL_PROC_TRIGGER_FAILED;

        return {};
    }
};

// Tortoise spell_item.cpp:230
struct spell_item_bonus_healing : public AuraScript
{
    optional<SpellProcEventTriggerCheck> OnCheckProc(Unit const* /*owner*/, Unit* victim, SpellAuraHolder* /*holder*/, SpellEntry const* procSpell, uint32 /*procFlag*/, uint32 /*procExtra*/, WeaponAttackType /*attType*/, bool /*isVictim*/) override
    {
        if (!procSpell)
            return SPELL_PROC_TRIGGER_FAILED;

        if (victim && victim->GetHealthPercent() > 50.0f)
            return SPELL_PROC_TRIGGER_FAILED;

        return {};
    }
};

// Tortoise spell_item.cpp:244
struct spell_item_wolfshead_helm : public SpellScript
{
    bool OnEffectExecute(Spell* spell, SpellEffectIndex /*effIdx*/) const override
    {
        if (spell->m_casterUnit)
            spell->m_casterUnit->CastSpell(spell->m_casterUnit, 29940, true, nullptr);

        return false;
    }
};

// Tortoise spell_item.cpp:255
struct spell_item_endless_bond : public SpellScript
{
    SpellCastResult OnCheckCast(Spell* spell, bool /*strict*/) const override
    {
        Unit* caster = spell->m_casterUnit;
        Unit* target = spell->m_targets.getUnitTarget();
        if (!caster || !target || !target->IsAlive() || !caster->IsFriendlyTo(target))
            return SPELL_FAILED_BAD_TARGETS;

        if (caster == target)
            return SPELL_CAST_OK;

        Player const* casterPlayer = caster->ToPlayer();
        Player const* targetPlayer = target->ToPlayer();
        if (!casterPlayer || !targetPlayer || !casterPlayer->IsInSameGroupWith(targetPlayer))
            return SPELL_FAILED_TARGET_NOT_IN_PARTY;

        return SPELL_CAST_OK;
    }

    bool OnEffectExecute(Spell* spell, SpellEffectIndex effIdx) const override
    {
        if (effIdx != EFFECT_INDEX_0 || !spell->m_casterUnit)
            return false;

        Unit* caster = spell->m_casterUnit;
        Unit* target = spell->m_targets.getUnitTarget();
        if (!target)
            return false;

        if (caster == target)
        {
            caster->CastSpell(caster, SPELL_ITEM_ENDLESS_BOND_SELF, true, spell->m_CastItem);
            return false;
        }

        caster->CastSpell(target, SPELL_ITEM_ENDLESS_BOND_TARGET, true, spell->m_CastItem);
        target->CastSpell(caster, SPELL_ITEM_ENDLESS_BOND_TARGET, true);
        return false;
    }
};

// Tortoise spell_item.cpp:297
struct spell_item_endless_bond_target : public AuraScript
{
    void OnAfterApply(Aura* aura, bool apply) override
    {
        if (apply || aura->GetEffIndex() != EFFECT_INDEX_1)
            return;

        Unit* target = aura->GetTarget();
        Unit* caster = aura->GetCaster();
        if (!target || !caster)
            return;

        caster->RemoveAurasByCasterSpell(SPELL_ITEM_ENDLESS_BOND_TARGET, target->GetObjectGuid());
    }
};

// Tortoise spell_item.cpp:313
struct spell_item_whispers_of_aln : public AuraScript
{
    int32 m_accumulatedDamage = 0;
    bool m_released = false;

    void Release(Aura* aura)
    {
        if (m_released || m_accumulatedDamage <= 0)
            return;

        Unit* target = aura->GetTarget();
        if (!target || !target->IsAlive())
            return;

        m_released = true;
        int32 damage = m_accumulatedDamage;
        m_accumulatedDamage = 0;
        target->CastCustomSpell(target, SPELL_ITEM_CACOPHONY_OF_KNOWLEDGE, &damage, nullptr, nullptr, true, nullptr, aura);
    }

    void OnAfterApply(Aura* aura, bool apply) override
    {
        if (apply)
            return;

        if (aura->GetRemoveMode() == AURA_REMOVE_BY_EXPIRE)
            Release(aura);
    }

    optional<SpellAuraProcResult> OnProc(Unit* owner, Unit* /*victim*/, uint32 damage, int32 /*originalAmount*/, Aura* aura, SpellEntry const* procSpell, uint32 procFlag, uint32 /*procEx*/, uint32 /*cooldown*/) override
    {
        if (!owner || !owner->IsAlive() || !damage)
            return SPELL_AURA_PROC_FAILED;

        bool const isPhysicalDamage = procSpell
            ? (procSpell->GetSpellSchoolMask() & SPELL_SCHOOL_MASK_NORMAL)
            : (procFlag & MELEE_BASED_TRIGGER_MASK);
        if (!isPhysicalDamage)
            return SPELL_AURA_PROC_FAILED;

        int32 const percent = aura->GetModifier()->m_amount;
        int32 const maxDamage = aura->GetSpellProto()->EffectMiscValue[aura->GetEffIndex()];
        if (percent <= 0 || maxDamage <= 0)
            return SPELL_AURA_PROC_FAILED;

        m_accumulatedDamage = std::min(maxDamage, m_accumulatedDamage + int32(damage * percent / 100));

        if (m_accumulatedDamage >= maxDamage)
        {
            Release(aura);
            owner->RemoveAurasDueToSpell(aura->GetId());
        }

        return SPELL_AURA_PROC_OK;
    }
};

// Tortoise spell_item.cpp:370
struct spell_item_cacophony_of_knowledge : public SpellScript
{
    bool OnEffectExecute(Spell* spell, SpellEffectIndex effIdx) const override
    {
        if (effIdx != EFFECT_INDEX_0)
            return true;

        uint32 count = 0;
        for (const auto& hit : spell->m_UniqueTargetInfo)
            if (hit.effectMask & (1 << effIdx))
                ++count;

        if (count)
            spell->damage /= count;

        return true;
    }
};

// Tortoise spell_item.cpp:389
struct spell_item_trifang_shredders : public AuraScript
{
    optional<SpellAuraProcResult> OnProc(Unit* owner, Unit* victim, uint32 /*damage*/, int32 /*originalAmount*/, Aura* aura, SpellEntry const* /*procSpell*/, uint32 /*procFlag*/, uint32 /*procEx*/, uint32 /*cooldown*/) override
    {
        if (!owner || !victim || !victim->IsAlive())
            return SPELL_AURA_PROC_FAILED;

        uint32 triggerSpell = SPELL_ITEM_ACID_BLAST;
        switch (urand(0, 2))
        {
            case 0:
                triggerSpell = SPELL_ITEM_ACID_BLAST;
                break;
            case 1:
                triggerSpell = SPELL_ITEM_FROST_BLAST;
                break;
            case 2:
                triggerSpell = SPELL_ITEM_FLAME_BLAST;
                break;
        }

        owner->CastSpell(victim, triggerSpell, true, nullptr, aura);
        return SPELL_AURA_PROC_OK;
    }
};

// Tortoise spell_item.cpp:415
struct spell_item_will_of_the_chieftain : public SpellScript
{
    bool OnEffectExecute(Spell* spell, SpellEffectIndex effIdx) const override
    {
        if (effIdx != EFFECT_INDEX_0)
            return false;

        Unit* target = spell->GetUnitTarget();
        if (!target)
            return false;

        if (!target->IsMovedByPlayer())
        {
            spell->m_caster->CastSpell(target, SPELL_ITEM_BROKEN_WILL_ROOT, true);
            return false;
        }

        float speedXY = float(spell->m_spellInfo->EffectMiscValue[effIdx]) * 0.1f;
        if (speedXY <= 0.0f)
            return false;

        float speedZ = target->GetDistance(spell->m_caster) / speedXY * 0.5f * 20.0f;
        target->KnockBackFrom(spell->m_caster, -speedXY, speedZ);
        spell->m_caster->CastSpell(target, SPELL_ITEM_BROKEN_WILL_SNARE, true);
        return false;
    }
};

// Tortoise spell_item.cpp:443
struct spell_item_pysans_wrath : public SpellScript
{
    bool OnEffectExecute(Spell* spell, SpellEffectIndex effIdx) const override
    {
        if (effIdx != EFFECT_INDEX_1 && effIdx != EFFECT_INDEX_2)
            return true;

        return IsUndeadOrDemon(spell->GetUnitTarget());
    }

    void OnAfterHit(Spell* spell) const override
    {
        Player* player = spell->m_casterUnit ? spell->m_casterUnit->ToPlayer() : nullptr;
        Unit* target = spell->GetUnitTarget();
        if (!player || !target || !target->IsAlive())
            return;

        TriggerPysanActiveSeal(player, target, spell);
    }
};

// Tortoise spell_item.cpp:464
struct spell_item_wild_thrash : public SpellScript
{
    mutable uint32 m_totalDamage = 0;

    bool OnEffectExecute(Spell* /*spell*/, SpellEffectIndex effIdx) const override
    {
        return effIdx != EFFECT_INDEX_1;
    }

    void OnAfterHit(Spell* spell) const override
    {
        m_totalDamage += uint32(GetTotalEffectDamage(spell));
    }

    void OnSuccessfulFinish(Spell* spell) const override
    {
        if (!spell->m_casterUnit || !m_totalDamage)
            return;

        int32 selfDamage = int32(m_totalDamage * spell->m_currentBasePoints[EFFECT_INDEX_1] / 100);
        if (selfDamage <= 0)
            return;

        spell->m_casterUnit->CastCustomSpell(spell->m_casterUnit, SPELL_ITEM_RECKLESS_THRASH, &selfDamage, nullptr, nullptr, true, spell->m_CastItem);
    }
};

// 52322 - +5 to All Weapons (Armor of Wrath, 5 pieces). The spell's data names one skill (Unarmed), which the
// core's aura handler raises; this adds the other weapon skills.
// Ported from Thorsten42/vmangos tortoise-1181 (not a Tortoise script).
struct spell_item_all_weapon_skills : public AuraScript
{
    void OnAfterApply(Aura* aura, bool apply) override
    {
        Player* player = aura->GetTarget()->ToPlayer();
        if (!player)
            return;

        static uint16 const weaponSkills[] =
        {
            SKILL_SWORDS, SKILL_AXES, SKILL_BOWS, SKILL_GUNS, SKILL_MACES, SKILL_2H_SWORDS, SKILL_STAVES,
            SKILL_2H_MACES, SKILL_UNARMED, SKILL_2H_AXES, SKILL_DAGGERS, SKILL_THROWN, SKILL_CROSSBOWS,
            SKILL_WANDS, SKILL_POLEARMS, SKILL_FIST_WEAPONS
        };

        bool const permanent = aura->GetModifier()->m_auraname == SPELL_AURA_MOD_SKILL_TALENT;
        std::vector<RaisedSkill>& raised = m_raised[aura->GetEffIndex()];

        // The removal takes back what the apply gave: a weapon skill learned
        // while the set is worn was never raised.
        for (RaisedSkill const& skill : raised)
            player->ModifySkillBonus(skill.id, -skill.amount, permanent);
        raised.clear();
        if (!apply)
            return;

        uint16 const ownSkill = uint16(aura->GetSpellProto()->EffectMiscValue[aura->GetEffIndex()]);
        int16 const amount = int16(aura->GetModifier()->m_amount);
        for (uint16 skill : weaponSkills)
            if (skill != ownSkill && player->ModifySkillBonus(skill, amount, permanent))
                raised.push_back({ skill, amount });
    }

private:
    struct RaisedSkill
    {
        uint16 id;
        int16 amount;
    };

    // One script per aura holder: the skills each of its effects raised.
    std::vector<RaisedSkill> m_raised[MAX_EFFECT_INDEX];
};
}

void RegisterItemProcsA()
{
    RegisterAuraScript("spell_item_persistent_shield", &GetAuraScript<spell_item_persistent_shield>);
    RegisterAuraScript("spell_item_oracle_healing_bonus", &GetAuraScript<spell_item_oracle_healing_bonus>);
    RegisterAuraScript("spell_item_greater_heal_t3", &GetAuraScript<spell_item_greater_heal_t3>);
    RegisterAuraScript("spell_item_corrupted_healing", &GetAuraScript<spell_item_corrupted_healing>);
    RegisterAuraScript("spell_item_vial_of_potent_venoms", &GetAuraScript<spell_item_vial_of_potent_venoms>);
    RegisterAuraScript("spell_item_bonus_healing", &GetAuraScript<spell_item_bonus_healing>);
    RegisterSpellScript("spell_item_wolfshead_helm", &GetSpellScript<spell_item_wolfshead_helm>);
    RegisterSpellScript("spell_item_endless_bond", &GetSpellScript<spell_item_endless_bond>);
    RegisterAuraScript("spell_item_endless_bond_target", &GetAuraScript<spell_item_endless_bond_target>);
    RegisterAuraScript("spell_item_whispers_of_aln", &GetAuraScript<spell_item_whispers_of_aln>);
    RegisterSpellScript("spell_item_cacophony_of_knowledge", &GetSpellScript<spell_item_cacophony_of_knowledge>);
    RegisterAuraScript("spell_item_trifang_shredders", &GetAuraScript<spell_item_trifang_shredders>);
    RegisterSpellScript("spell_item_will_of_the_chieftain", &GetSpellScript<spell_item_will_of_the_chieftain>);
    RegisterSpellScript("spell_item_pysans_wrath", &GetSpellScript<spell_item_pysans_wrath>);
    RegisterSpellScript("spell_item_wild_thrash", &GetSpellScript<spell_item_wild_thrash>);
    RegisterAuraScript("spell_item_all_weapon_skills", &GetAuraScript<spell_item_all_weapon_skills>);
}

} // namespace mod_spells_item
