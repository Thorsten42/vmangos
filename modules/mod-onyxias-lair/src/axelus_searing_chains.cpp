// Broodcommander Axelus' two spell scripts (Searing Chains and its aura), registered from the module.
// The creature AI (broodcommander_axelus) is not part of this module; the spell names need only the code below.
#include "scriptPCH.h"

#include <vector>

namespace mod_onyxias_lair
{
namespace
{
enum
{
    SPELL_AXELUS_SEARING_CHAINS_VISUAL = 47405,
    SPELL_AXELUS_SEARING_CHAINS_AURA = 47406,
    SPELL_AXELUS_SEARED_SCALES = 47407,
    SPELL_AXELUS_CONFLAGRATE = 47409,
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

// Tortoise boss_axelus.cpp:143
static bool IsAxelusBetweenChainedPlayers(Unit const* axelus, Unit const* first, Unit const* second)
{
    float const firstX = first->GetPositionX();
    float const firstY = first->GetPositionY();
    float const secondX = second->GetPositionX();
    float const secondY = second->GetPositionY();
    float const axelusX = axelus->GetPositionX();
    float const axelusY = axelus->GetPositionY();

    float const deltaX = secondX - firstX;
    float const deltaY = secondY - firstY;
    float const lengthSq = deltaX * deltaX + deltaY * deltaY;
    if (lengthSq <= 0.001f)
        return false;

    float const projection = ((axelusX - firstX) * deltaX + (axelusY - firstY) * deltaY) / lengthSq;
    if (projection < 0.0f || projection > 1.0f)
        return false;

    float const closestX = firstX + projection * deltaX;
    float const closestY = firstY + projection * deltaY;
    float const distanceX = axelusX - closestX;
    float const distanceY = axelusY - closestY;

    float hitboxRadius = axelus->GetCombatReach();
    if (axelus->GetObjectBoundingRadius() > hitboxRadius)
        hitboxRadius = axelus->GetObjectBoundingRadius();

    return distanceX * distanceX + distanceY * distanceY <= hitboxRadius * hitboxRadius;
}

// Tortoise boss_axelus.cpp:174
struct spell_axelus_searing_chains : public SpellScript
{
    bool OnEffectExecute(Spell* spell, SpellEffectIndex effIdx) const override
    {
        if (effIdx != EFFECT_INDEX_0 || !spell->m_casterUnit || !spell->m_casterUnit->GetMap())
            return false;

        Unit* caster = spell->m_casterUnit;
        std::vector<Player*> targets;
        std::vector<Player*> chainedTargets;

        Map::PlayerList const& players = caster->GetMap()->GetPlayers();
        for (Map::PlayerList::const_iterator itr = players.begin(); itr != players.end(); ++itr)
        {
            Player* player = itr->getSource();
            if (!player || !player->IsAlive() || !player->IsTargetableBy(caster, true, false))
                continue;

            if (!caster->IsHostileTo(player) || !caster->IsWithinDistInMap(player, 60.0f) || !caster->IsWithinLOSInMap(player))
                continue;

            if (player->HasAura(SPELL_AXELUS_SEARING_CHAINS_AURA))
                continue;

            if (caster->GetVictim() == player)
                continue;

            targets.push_back(player);
        }

        for (uint8 i = 0; i < 2 && !targets.empty(); ++i)
        {
            uint32 index = urand(0, uint32(targets.size() - 1));
            Player* target = targets[index];
            caster->CastSpell(target, SPELL_AXELUS_SEARING_CHAINS_AURA, true);
            chainedTargets.push_back(target);
            targets.erase(targets.begin() + index);
        }

        if (chainedTargets.size() == 2)
        {
            chainedTargets[0]->CastSpell(chainedTargets[1], SPELL_AXELUS_SEARING_CHAINS_VISUAL, true);
            chainedTargets[1]->CastSpell(chainedTargets[0], SPELL_AXELUS_SEARING_CHAINS_VISUAL, true);
        }

        return false;
    }
};

// Tortoise boss_axelus.cpp:228
struct spell_axelus_searing_chains_aura : public AuraScript
{
    void OnAfterApply(Aura* aura, bool apply) override
    {
        if (apply || aura->GetEffIndex() != EFFECT_INDEX_0 || aura->GetRemoveMode() != AURA_REMOVE_BY_EXPIRE)
            return;

        Unit* target = aura->GetTarget();
        Unit* caster = aura->GetCaster();
        if (!target || !target->IsAlive() || !caster || !caster->IsAlive())
            return;

        caster->CastSpell(target, SPELL_AXELUS_CONFLAGRATE, true);
        target->RemoveAurasDueToSpell(SPELL_AXELUS_SEARING_CHAINS_VISUAL);
    }

    void OnPeriodicDamageAfterDeal(Aura* aura, uint32 /*damage*/, CleanDamage const* /*cleanDamage*/) override
    {
        Unit* target = aura->GetTarget();
        Unit* caster = aura->GetCaster();
        if (!target || !target->GetMap())
            return;

        Player* chainedPartner = nullptr;
        ObjectGuid const casterGuid = aura->GetCasterGuid();
        Map::PlayerList const& players = target->GetMap()->GetPlayers();
        for (Map::PlayerList::const_iterator itr = players.begin(); itr != players.end(); ++itr)
        {
            Player* player = itr->getSource();
            if (!player || player->GetObjectGuid() == target->GetObjectGuid() || !player->IsAlive())
                continue;

            if (player->GetSpellAuraHolder(SPELL_AXELUS_SEARING_CHAINS_AURA, casterGuid))
            {
                chainedPartner = player;
                break;
            }
        }

        if (!chainedPartner || (caster && caster->IsAlive() && !IsAxelusBetweenChainedPlayers(caster, target, chainedPartner)))
            return;

        ObjectGuid const partnerGuid = chainedPartner->GetObjectGuid();
        target->m_Events.AddLambdaEventAtOffset([target, partnerGuid, casterGuid]()
        {
            if (!target->IsInWorld() || !target->GetSpellAuraHolder(SPELL_AXELUS_SEARING_CHAINS_AURA, casterGuid))
                return;

            Unit* partner = ObjectAccessor::GetUnit(*target, partnerGuid);
            if (!partner || !partner->GetSpellAuraHolder(SPELL_AXELUS_SEARING_CHAINS_AURA, casterGuid))
                return;

            if (Unit* caster = ObjectAccessor::GetUnit(*target, casterGuid))
            {
                if (caster->IsAlive())
                    caster->CastSpell(caster, SPELL_AXELUS_SEARED_SCALES, true);
            }

            target->RemoveAurasByCasterSpell(SPELL_AXELUS_SEARING_CHAINS_AURA, casterGuid);
            target->RemoveAurasDueToSpell(SPELL_AXELUS_SEARING_CHAINS_VISUAL);
            partner->RemoveAurasByCasterSpell(SPELL_AXELUS_SEARING_CHAINS_AURA, casterGuid);
            partner->RemoveAurasDueToSpell(SPELL_AXELUS_SEARING_CHAINS_VISUAL);
        }, 1);
    }
};

}

void AddSC_axelus_searing_chains()
{
    Script* script = new Script;
    script->Name = "spell_axelus_searing_chains";
    script->GetSpellScript = &GetSpellScript<spell_axelus_searing_chains>;
    script->RegisterSelf();

    script = new Script;
    script->Name = "spell_axelus_searing_chains_aura";
    script->GetAuraScript = &GetAuraScript<spell_axelus_searing_chains_aura>;
    script->RegisterSelf();
}

} // namespace mod_onyxias_lair
