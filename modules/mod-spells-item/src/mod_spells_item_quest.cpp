// SPDX-License-Identifier: GPL-2.0-or-later
// Tortoise item spell scripts, group quest: ported verbatim to the MCM core's spell and aura script API.
// Each struct carries the Tortoise file and line it was taken from.
#include "mod_spells_item.h"

namespace mod_spells_item
{
namespace
{
// Tortoise spell_item.cpp:1002
struct spell_kodo_kombobulator : public SpellScript
{
    SpellCastResult OnCheckCast(Spell* spell, bool /*strict*/) const override
    {
        if (spell->m_casterUnit && spell->m_casterUnit->HasAura(18172))
            return SPELL_FAILED_ITEM_NOT_READY;

        return SPELL_CAST_OK;
    }
};

// Tortoise spell_item.cpp:1013
struct spell_melodious_rapture : public SpellScript
{
    SpellCastResult OnCheckCast(Spell* spell, bool /*strict*/) const override
    {
        Unit* target = spell->m_targets.getUnitTarget();
        if (!target || target->GetEntry() != 13016)
            return SPELL_FAILED_BAD_TARGETS;

        return SPELL_CAST_OK;
    }
};

// Tortoise spell_item.cpp:1025
struct spell_purify_and_place_food : public SpellScript
{
    SpellCastResult OnCheckCast(Spell* spell, bool /*strict*/) const override
    {
        return spell->m_caster->GetMap()->GetScriptedMapEvent(3938) ? SPELL_FAILED_NOT_READY : SPELL_CAST_OK;
    }
};

// Tortoise spell_item.cpp:1033
struct spell_item_self_target_learn_spell : public SpellScript
{
    SpellCastResult OnCheckCast(Spell* spell, bool /*strict*/) const override
    {
        if (!spell->m_caster->IsPlayer())
            return SPELL_CAST_OK;

        Unit* target = spell->m_targets.getUnitTarget();
        if (target && target != spell->m_caster)
            return SPELL_FAILED_BAD_TARGETS;

        return SPELL_CAST_OK;
    }
};

// Tortoise spell_item.cpp:1048
struct spell_item_war_mode : public SpellScript
{
    void OnSuccessfulFinish(Spell* spell) const override
    {
        if (Player* player = spell->m_caster->ToPlayer())
            player->SetPvP(true);
    }
};

// Tortoise spell_item.cpp:1057
struct spell_item_sunnyglade_spider : public SpellScript
{
    bool OnEffectExecute(Spell* spell, SpellEffectIndex /*effIdx*/) const override
    {
        Unit* caster = spell->m_casterUnit;
        if (!caster || !caster->IsMoving())
            return false;

        float x, y, z;
        caster->GetPosition(x, y, z);
        if (Creature* spider = caster->SummonCreature(161212, x, y, z, 0.0f, TEMPSUMMON_TIMED_COMBAT_OR_DEAD_DESPAWN, 30000))
        {
            spider->SetFactionTemplateId(caster->GetFactionTemplateId());
            spider->SetCreatorGuid(caster->GetObjectGuid());
            spider->SetUInt32Value(UNIT_CREATED_BY_SPELL, spell->m_spellInfo->Id);
            if (Unit* victim = caster->GetVictim())
                spider->AI()->AttackStart(victim);
        }

        return false;
    }
};

// Tortoise spell_item.cpp:1080
struct spell_item_linkens_boomerang : public SpellScript
{
    bool OnEffectExecute(Spell* /*spell*/, SpellEffectIndex effIdx) const override
    {
        if (effIdx == EFFECT_INDEX_1 && urand(0, 30))
            return false;

        if (effIdx == EFFECT_INDEX_2 && urand(0, 10))
            return false;

        return true;
    }
};

// Tortoise spell_item.cpp:1094
struct spell_item_scorpid_surprise : public SpellScript
{
    bool OnEffectExecute(Spell* /*spell*/, SpellEffectIndex effIdx) const override
    {
        if (effIdx == EFFECT_INDEX_1 && urand(0, 10))
            return false;

        return true;
    }
};

// Tortoise spell_item.cpp:1105
struct spell_item_brittle_armor : public SpellScript
{
    bool OnEffectExecute(Spell* spell, SpellEffectIndex effIdx) const override
    {
        Unit* target = spell->GetUnitTarget();
        if (effIdx == EFFECT_INDEX_0 && target)
            spell->m_caster->CastSpell(target, 24575, true, spell->m_CastItem, nullptr, spell->GetOriginalCasterGuid());

        return false;
    }
};

// Tortoise spell_item.cpp:1117
struct spell_item_mercurial_shield : public SpellScript
{
    bool OnEffectExecute(Spell* spell, SpellEffectIndex effIdx) const override
    {
        Unit* target = spell->GetUnitTarget();
        if (effIdx == EFFECT_INDEX_0 && target)
            spell->m_caster->CastSpell(target, 26464, true, spell->m_CastItem, nullptr, spell->GetOriginalCasterGuid());

        return false;
    }
};

// Tortoise spell_item.cpp:1129
struct spell_item_brittle_armor_remove_stack : public SpellScript
{
    bool OnEffectExecute(Spell* spell, SpellEffectIndex /*effIdx*/) const override
    {
        if (Unit* target = spell->GetUnitTarget())
            target->RemoveAuraHolderFromStack(24575);

        return false;
    }
};

// Tortoise spell_item.cpp:1140
struct spell_item_mercurial_shield_remove_stack : public SpellScript
{
    bool OnEffectExecute(Spell* spell, SpellEffectIndex /*effIdx*/) const override
    {
        if (Unit* target = spell->GetUnitTarget())
            target->RemoveAuraHolderFromStack(26464);

        return false;
    }
};

// Tortoise spell_item.cpp:1151
struct spell_item_cannon_fire : public SpellScript
{
    bool OnEffectExecute(Spell* spell, SpellEffectIndex /*effIdx*/) const override
    {
        Unit* target = spell->GetUnitTarget();
        if (target && spell->m_casterUnit && spell->m_caster->GetTypeId() == TYPEID_PLAYER)
            target->CastSpell(spell->m_casterUnit, 24742, true);

        return false;
    }
};

// Tortoise spell_item.cpp:1163
struct spell_item_jubling_cooldown : public SpellScript
{
    bool OnEffectExecute(Spell* spell, SpellEffectIndex /*effIdx*/) const override
    {
        Unit* target = spell->GetUnitTarget();
        SpellEntry const* spellInfo = sSpellMgr.GetSpellEntry(23851);
        if (target && spellInfo)
        {
            // The core's AddCooldown takes no item id: the item's own cooldown for the spell is passed as forced duration.
            ItemPrototype const* proto = sObjectMgr.GetItemPrototype(19462);
            uint32 forcedDuration = 0;
            if (proto)
                for (auto const& itemSpell : proto->Spells)
                    if (itemSpell.SpellId == spellInfo->Id && itemSpell.SpellCooldown > 0)
                        forcedDuration = itemSpell.SpellCooldown;
            target->AddCooldown(spellInfo, proto, false, forcedDuration);
        }

        return false;
    }
};

// Tortoise spell_item.cpp:1176
struct spell_summon_black_qiraji_battle_tank : public SpellScript
{
    SpellCastResult OnCheckCast(Spell* spell, bool /*strict*/) const override
    {
        Unit* caster = spell->m_casterUnit;
        if (!caster)
            return SPELL_CAST_OK;

        if (caster->IsMounted())
        {
            if (caster->GetMountID() == 15677)
            {
                caster->Unmount();
                caster->RemoveSpellsCausingAura(SPELL_AURA_MOUNTED);
            }
            return SPELL_FAILED_DONT_REPORT;
        }

        if (caster->IsInWater())
            return SPELL_FAILED_ONLY_ABOVEWATER;

        if (Player* player = caster->ToPlayer())
        {
            if (player->GetTransport())
                return SPELL_FAILED_NO_MOUNTS_ALLOWED;

            MapEntry const* mapEntry = sMapStorage.LookupEntry<MapEntry>(caster->GetMapId());
            if (caster->GetMapId() != 531 && mapEntry && !mapEntry->IsMountAllowed() && !spell->IsTriggered())
                return SPELL_FAILED_NO_MOUNTS_ALLOWED;
        }

        if (caster->IsInDisallowedMountForm())
            return SPELL_FAILED_NOT_SHAPESHIFT;

        return SPELL_CAST_OK;
    }
};

// Tortoise spell_item.cpp:1214
struct spell_item_aq40_battle_tank : public SpellScript
{
    optional<SpellCastResult> OnCheckMount(Spell* spell) const override
    {
        Unit* caster = spell->m_casterUnit;
        if (!caster)
            return SPELL_CAST_OK;

        if (caster->GetMapId() != 531)
            return SPELL_FAILED_NOT_HERE;

        return SPELL_CAST_OK;
    }
};

// Tortoise spell_item.cpp:1229
struct spell_discombobulate : public AuraScript
{
    void OnAfterApply(Aura* aura, bool apply) override
    {
        if (apply)
            aura->GetTarget()->RemoveSpellsCausingAura(SPELL_AURA_MOUNTED);
    }
};

// Tortoise spell_item.cpp:1238
struct spell_ashbringer : public AuraScript
{
    void OnAfterApply(Aura* aura, bool apply) override
    {
        Unit* target = aura->GetTarget();
        if (target->GetTypeId() != TYPEID_PLAYER)
            return;

        Player* player = target->ToPlayer();
        if (player->GetMapId() == 45)
            return;

        constexpr uint32 scarletCrusadeFactionId = 56;
        ReputationRank const scarletCrusadeRank = ReputationRank(7);
        player->GetReputationMgr().ApplyForceReaction(scarletCrusadeFactionId, scarletCrusadeRank, apply);
        player->GetReputationMgr().SendForceReactions();

        if ((apply && scarletCrusadeRank >= REP_FRIENDLY) || (!apply && player->GetReputationRank(scarletCrusadeFactionId) >= REP_FRIENDLY))
            player->StopAttackFaction(scarletCrusadeFactionId);
    }
};

// Tortoise spell_item.cpp:1260
struct spell_tanaris_field_sampling : public SpellScript
{
    bool OnEffectExecute(Spell* /*spell*/, SpellEffectIndex effIdx) const override
    {
        return effIdx != EFFECT_INDEX_0 || roll_chance_i(50);
    }
};
}

void RegisterItemQuest()
{
    RegisterSpellScript("spell_kodo_kombobulator", &GetSpellScript<spell_kodo_kombobulator>);
    RegisterSpellScript("spell_melodious_rapture", &GetSpellScript<spell_melodious_rapture>);
    RegisterSpellScript("spell_purify_and_place_food", &GetSpellScript<spell_purify_and_place_food>);
    RegisterSpellScript("spell_item_self_target_learn_spell", &GetSpellScript<spell_item_self_target_learn_spell>);
    RegisterSpellScript("spell_item_war_mode", &GetSpellScript<spell_item_war_mode>);
    RegisterSpellScript("spell_item_sunnyglade_spider", &GetSpellScript<spell_item_sunnyglade_spider>);
    RegisterSpellScript("spell_item_linkens_boomerang", &GetSpellScript<spell_item_linkens_boomerang>);
    RegisterSpellScript("spell_item_scorpid_surprise", &GetSpellScript<spell_item_scorpid_surprise>);
    RegisterSpellScript("spell_item_brittle_armor", &GetSpellScript<spell_item_brittle_armor>);
    RegisterSpellScript("spell_item_mercurial_shield", &GetSpellScript<spell_item_mercurial_shield>);
    RegisterSpellScript("spell_item_brittle_armor_remove_stack", &GetSpellScript<spell_item_brittle_armor_remove_stack>);
    RegisterSpellScript("spell_item_mercurial_shield_remove_stack", &GetSpellScript<spell_item_mercurial_shield_remove_stack>);
    RegisterSpellScript("spell_item_cannon_fire", &GetSpellScript<spell_item_cannon_fire>);
    RegisterSpellScript("spell_item_jubling_cooldown", &GetSpellScript<spell_item_jubling_cooldown>);
    RegisterSpellScript("spell_summon_black_qiraji_battle_tank", &GetSpellScript<spell_summon_black_qiraji_battle_tank>);
    RegisterSpellScript("spell_item_aq40_battle_tank", &GetSpellScript<spell_item_aq40_battle_tank>);
    RegisterAuraScript("spell_discombobulate", &GetAuraScript<spell_discombobulate>);
    RegisterAuraScript("spell_ashbringer", &GetAuraScript<spell_ashbringer>);
    RegisterSpellScript("spell_tanaris_field_sampling", &GetSpellScript<spell_tanaris_field_sampling>);
}

} // namespace mod_spells_item
