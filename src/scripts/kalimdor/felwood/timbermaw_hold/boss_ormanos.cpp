#include "scriptPCH.h"
#include "timbermaw_hold.h"

enum
{
    SPELL_EROSION                = 49024,
    SPELL_CRUSH_EARTH            = 49026,
    SPELL_TREMORS                = 49027,
    SPELL_SPAWN_TREMOR           = 49028,
    SPELL_RAMPAGING_EARTH_DAMAGE = 49029,
    SPELL_RAMPAGING_EARTH        = 49030,
    SPELL_RAMPAGING_EARTH_CHARGE = 49031,
    SPELL_ATTUNEMENT_FIRST       = 49032,
    SPELL_ATTUNEMENT_LAST        = 49036,
    SPELL_ATTUNE_TO_EARTH        = 49037,
    SPELL_THROW_ROCK             = 49038,
    SPELL_CRASH_LANDING          = 50103,

    NPC_SON_OF_ORMANOS           = 51609
};

struct boss_ormanosAI : public timbermaw_bossAI
{
    explicit boss_ormanosAI(Creature* creature) : timbermaw_bossAI(creature, TYPE_ORMANOS) { boss_ormanosAI::Reset(); }

    uint32 m_erosion, m_crush, m_rampage, m_tremor, m_attune, m_rock;

    void Reset() override
    {
        m_erosion = 4000;
        m_crush = 9000;
        m_rampage = 13900;
        m_tremor = 24000;
        m_attune = 1000;
        m_rock = 4000;
        RemoveAttunement();
    }

    void RemoveAttunement()
    {
        for (uint32 spell = SPELL_ATTUNEMENT_FIRST; spell <= SPELL_ATTUNEMENT_LAST; ++spell)
            m_creature->RemoveAurasDueToSpell(spell);
    }

    void SpellHitTarget(Unit* target, SpellEntry const* spell) override
    {
        if (spell->Id != SPELL_THROW_ROCK || target->GetObjectGuid() != m_rockTarget)
            return;

        // A Son of Ormanos lands where the rock hit.
        m_rockTarget.Clear();
        if (Creature* son = m_creature->SummonCreature(NPC_SON_OF_ORMANOS, target->GetPositionX(), target->GetPositionY(), target->GetPositionZ(), 0.0f, TEMPSUMMON_TIMED_OR_DEAD_DESPAWN, 180000))
        {
            son->CastSpell(son, SPELL_CRASH_LANDING, true);
            son->SetInCombatWithZone();
        }
    }

    void UpdateAI(uint32 const diff) override
    {
        if (!m_creature->SelectHostileTarget() || !m_creature->GetVictim())
            return;

        CastWhenReady(m_erosion, diff, m_creature->GetVictim(), SPELL_EROSION, 20000);
        CastWhenReady(m_tremor, diff, m_creature, SPELL_SPAWN_TREMOR, 43000);
        if (Unit* target = RandomPlayer())
        {
            if (CastWhenReady(m_rampage, diff, target, SPELL_RAMPAGING_EARTH, 41000))
                m_creature->MonsterTextEmote((std::string("Ormanos is preparing to charge ") + target->GetName() + "!").c_str(), target, true);
        }
        CastWhenReady(m_crush, diff, RandomPlayer(), SPELL_CRUSH_EARTH, 10000);

        if (m_creature->GetHealthPercent() < 50.0f)
        {
            CastWhenReady(m_attune, diff, m_creature, SPELL_ATTUNE_TO_EARTH, 20000);
            if (Unit* target = RandomPlayer())
                if (CastWhenReady(m_rock, diff, target, SPELL_THROW_ROCK, 33000))
                    m_rockTarget = target->GetObjectGuid();
        }

        DoMeleeAttackIfReady();
    }

    ObjectGuid m_rockTarget;
};

// The tremor stands where it came up and shakes the ground for a minute.
struct npc_tremor_of_ormanosAI : public Scripted_NoMovementAI
{
    explicit npc_tremor_of_ormanosAI(Creature* creature) : Scripted_NoMovementAI(creature) { npc_tremor_of_ormanosAI::Reset(); }

    uint32 m_start;

    void Reset() override { m_start = 1200; }

    void UpdateAI(uint32 const diff) override
    {
        if (m_start && timbermaw_bossAI::Ready(m_start, diff))
        {
            m_creature->SetInCombatWithZone();
            if (DoCastSpellIfCan(m_creature, SPELL_TREMORS, CF_FORCE_CAST) != CAST_OK)
                m_start = 500;
        }
    }
};

// 49030 - Rampaging Earth: after the warning he charges; the farther he ran the harder the
// impact, and everybody near the target shares it
struct spell_rampaging_earth : public SpellScript
{
    bool OnEffectExecute(Spell* spell, SpellEffectIndex effIdx) const override
    {
        Unit* target = spell->GetUnitTarget();
        Unit* caster = spell->m_casterUnit;
        if (effIdx != EFFECT_INDEX_0 || !caster || !target || !target->IsAlive())
            return false;

        std::list<Player*> players;
        target->GetAlivePlayerListInRange(target, players, 10.0f);
        if (players.empty())
            return false;

        // estimated: 1000 damage a yard, at least 2000 (the logs have 10000 to 39000 together, shared by 4 to 14 players)
        int32 const damage = std::max(2000.0f, caster->GetDistance(target) * 1000.0f) / players.size();
        caster->CastSpell(target, SPELL_RAMPAGING_EARTH_CHARGE, true);
        for (Player* player : players)
            caster->CastCustomSpell(player, SPELL_RAMPAGING_EARTH_DAMAGE, damage, {}, {}, true);
        return false;
    }
};

// 49037 - Attune to Earth: one of the five attunements, also the same again
struct spell_attune_to_earth : public SpellScript
{
    bool OnEffectExecute(Spell* spell, SpellEffectIndex /*effIdx*/) const override
    {
        static char const* const immunity[] = { "Granite, becoming immune to Frost", "Slate, becoming immune to Fire",
            "Basalt, becoming immune to Shadow", "Quartz, becoming immune to Nature", "Marble, becoming immune to Arcane" };

        Unit* caster = spell->m_casterUnit;
        if (!caster)
            return false;

        for (uint32 id = SPELL_ATTUNEMENT_FIRST; id <= SPELL_ATTUNEMENT_LAST; ++id)
            caster->RemoveAurasDueToSpell(id);
        uint32 const attunement = urand(SPELL_ATTUNEMENT_FIRST, SPELL_ATTUNEMENT_LAST);
        caster->CastSpell(caster, attunement, true);
        caster->MonsterTextEmote((std::string("Ormanos attunes to ") + immunity[attunement - SPELL_ATTUNEMENT_FIRST] + " damage!").c_str(), nullptr, true);
        return false;
    }
};

void AddSC_boss_ormanos()
{
    RegisterTimbermawAI<boss_ormanosAI>("boss_ormanos");
    RegisterTimbermawAI<npc_tremor_of_ormanosAI>("npc_tremor_of_ormanos");
    RegisterTimbermawSpell<spell_rampaging_earth>("spell_rampaging_earth");
    RegisterTimbermawSpell<spell_attune_to_earth>("spell_attune_to_earth");
}
