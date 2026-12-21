// SPDX-License-Identifier: GPL-2.0-or-later
// Tortoise item spell scripts, group summons: ported verbatim to the MCM core's spell and aura script API.
// Each struct carries the Tortoise file and line it was taken from.
#include "mod_spells_item.h"

namespace mod_spells_item
{
namespace
{
// Tortoise spell_item.cpp:1268
struct spell_target_dummy : public SpellScript
{
    void OnSummon(Spell* spell, Creature* summon) const override
    {
        summon->SetFactionTemporary(spell->m_caster->GetFactionTemplateId(), TEMPFACTION_NONE);
        summon->lootForCreator = true;
        summon->SetCreatorGuid(spell->m_caster->GetObjectGuid());
        summon->SetUInt32Value(UNIT_FIELD_FLAGS, UNIT_FLAG_PLAYER_CONTROLLED);
        if (spell->m_casterUnit)
            summon->SetLootRecipient(spell->m_casterUnit);
    }
};

// Tortoise spell_item.cpp:1281
struct spell_chained_essence_of_eranikus : public SpellScript
{
    void OnSummon(Spell* spell, Creature* summon) const override
    {
        int32 textId = -1001012;
        switch (urand(0, 7))
        {
            case 1: textId = 4444; break;
            case 2: textId = 4445; break;
            case 3: textId = 4446; break;
            case 4: textId = 4447; break;
            case 5: textId = 4448; break;
            case 6: textId = 4449; break;
            case 7: textId = 4450; break;
        }

        if (spell->m_casterUnit)
            summon->MonsterWhisper(textId, spell->m_casterUnit);
    }
};

// Tortoise spell_item.cpp:1302
struct spell_alterac_shredder : public SpellScript
{
    void OnSummon(Spell* spell, Creature* summon) const override
    {
        summon->SetUInt32Value(UNIT_CREATED_BY_SPELL, spell->m_spellInfo->EffectTriggerSpell[1]);
        summon->SetCreatorGuid(spell->m_caster->GetObjectGuid());
        ClearSelfContainer(spell);
        spell->m_caster->CastSpell(summon, spell->m_spellInfo->EffectTriggerSpell[1], true);
    }
};

// Tortoise spell_item.cpp:1313
struct spell_rockwing_gargoyle : public SpellScript
{
    void OnSummon(Spell* spell, Creature* summon) const override
    {
        if (spell->m_casterUnit)
            if (Unit* target = spell->m_casterUnit->GetAttackerForHelper())
                summon->AI()->AttackStart(target);
    }
};

// Tortoise spell_item.cpp:1323
struct spell_release_umis_yeti : public SpellScript
{
    void OnSummon(Spell* /*spell*/, Creature* summon) const override
    {
        summon->MonsterTextEmote(-1900169);
        summon->MonsterSay(-1900170);

        switch (summon->GetAreaId())
        {
            case 541:
                if (Creature* creature = summon->FindNearestCreature(10977, 30.0f, true))
                {
                    summon->GetMotionMaster()->MoveFollow(creature, 0.6f, M_PI_F);
                    creature->MonsterSay(-1900171);
                    creature->SetWalk(false);
                    creature->GetMotionMaster()->MoveWaypoint(0, 0, 0, 0, 0, false);
                }
                break;
            case 976:
                if (Creature* creature = summon->FindNearestCreature(7583, 30.0f, true))
                {
                    summon->GetMotionMaster()->MoveFollow(creature, 0.6f, M_PI_F);
                    creature->MonsterTextEmote(-1900172);
                    creature->SetWalk(false);
                    creature->GetMotionMaster()->MoveWaypoint(0, 0, 0, 0, 0, false);
                }
                break;
            case 2255:
                if (Creature* creature = summon->FindNearestCreature(10978, 30.0f, true))
                {
                    summon->GetMotionMaster()->MoveFollow(creature, 0.6f, M_PI_F);
                    creature->MonsterTextEmote(-1900173);
                    creature->SetWalk(false);
                    creature->GetMotionMaster()->MoveWaypoint(0, 0, 0, 0, 0, false);
                }
                break;
        }
    }
};

// Tortoise spell_item.cpp:1363
struct spell_vanquished_tentacle_of_cthun : public SpellScript
{
    void OnSummon(Spell* /*spell*/, Creature* summon) const override
    {
        CharmInfo* charmInfo = summon->GetCharmInfo();
        charmInfo->SetIsAtStay(true);
        charmInfo->SetCommandState(COMMAND_STAY);
        charmInfo->SetIsCommandFollow(false);
        charmInfo->SaveStayPosition();
    }
};

// Tortoise spell_item.cpp:1375
struct spell_goblin_jumper_cables : public SpellScript
{
    bool OnEffectExecute(Spell* spell, SpellEffectIndex effIdx) const override
    {
        if (effIdx == EFFECT_INDEX_0 && spell->m_casterUnit && roll_chance_i(67))
        {
            spell->m_casterUnit->CastSpell(spell->m_casterUnit, 8338, true, spell->m_CastItem);
            return false;
        }

        return true;
    }
};

// Tortoise spell_item.cpp:1389
struct spell_goblin_jumper_cables_xl : public SpellScript
{
    bool OnEffectExecute(Spell* spell, SpellEffectIndex effIdx) const override
    {
        if (effIdx == EFFECT_INDEX_0 && spell->m_casterUnit && roll_chance_i(50))
        {
            spell->m_casterUnit->CastSpell(spell->m_casterUnit, 23055, true, spell->m_CastItem);
            return false;
        }

        return true;
    }
};
}

void RegisterItemSummons()
{
    RegisterSpellScript("spell_target_dummy", &GetSpellScript<spell_target_dummy>);
    RegisterSpellScript("spell_chained_essence_of_eranikus", &GetSpellScript<spell_chained_essence_of_eranikus>);
    RegisterSpellScript("spell_alterac_shredder", &GetSpellScript<spell_alterac_shredder>);
    RegisterSpellScript("spell_rockwing_gargoyle", &GetSpellScript<spell_rockwing_gargoyle>);
    RegisterSpellScript("spell_release_umis_yeti", &GetSpellScript<spell_release_umis_yeti>);
    RegisterSpellScript("spell_vanquished_tentacle_of_cthun", &GetSpellScript<spell_vanquished_tentacle_of_cthun>);
    RegisterSpellScript("spell_goblin_jumper_cables", &GetSpellScript<spell_goblin_jumper_cables>);
    RegisterSpellScript("spell_goblin_jumper_cables_xl", &GetSpellScript<spell_goblin_jumper_cables_xl>);
}

} // namespace mod_spells_item
