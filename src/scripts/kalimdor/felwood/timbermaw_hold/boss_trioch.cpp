#include "scriptPCH.h"
#include "timbermaw_hold.h"
#include "Geometry.h"

enum
{
    SPELL_COORDINATED_STRIKE     = 34710,
    SPELL_FOCUSED_ASSAULT        = 34711,
    SPELL_FLAME_SPEW_SIDES       = 34712,
    SPELL_FLAME_SPEW_BACK        = 34713,
    SPELL_FLAME_SPEW_DAMAGE      = 34714,
    SPELL_FLAME_SPIT             = 34715,
    SPELL_NOXIOUS_CLOUD          = 34716,
    SPELL_POISON_SHOCK_AURA      = 34718,
    SPELL_OOZING_EXPULSION       = 34719,
    SPELL_CORROSIVE_SPIT         = 34720,
    SPELL_FROZEN_SPIT            = 34723,
    SPELL_SEARING_SURGE          = 34724,
    SPELL_ACIDIC_ANNIHILATION    = 34725,
    SPELL_BITING_BLIZZARD        = 34726,
    SPELL_ELEMENTAL_ONSLAUGHT    = 34727,

    NPC_CREEPING_EXPULSION       = 65152
};

struct boss_triochAI : public timbermaw_bossAI
{
    explicit boss_triochAI(Creature* creature) : timbermaw_bossAI(creature, TYPE_TRIOCH) { boss_triochAI::Reset(); }

    uint32 m_phase;                                         // 0 fire, 1 poison, 2 frost, 3 all of them
    uint32 m_strike, m_flameSpit, m_corrosiveSpit, m_frozenSpit, m_spew, m_ooze;

    void Reset() override
    {
        RemoveElement();
        m_phase = 0;
        m_strike = 13900;
        m_flameSpit = 10000;
        m_corrosiveSpit = 15900;
        m_frozenSpit = 16000;
        m_spew = 5900;
        m_ooze = 8000;
    }

    void RemoveElement()
    {
        for (uint32 spell = SPELL_SEARING_SURGE; spell <= SPELL_ELEMENTAL_ONSLAUGHT; ++spell)
            m_creature->RemoveAurasDueToSpell(spell);
    }

    void SetPhase(uint32 phase)
    {
        RemoveElement();
        m_phase = phase;
        DoCastSpellIfCan(m_creature, SPELL_SEARING_SURGE + phase, CF_TRIGGERED);
        if (phase == 1 || phase == 3)
            m_ooze = 8000;
        if (phase == 3)
            m_spew = 6000;
    }

    void Aggro(Unit* who) override
    {
        timbermaw_bossAI::Aggro(who);
        SetPhase(0);
    }

    // Strikes his victim and two others in reach; one alone takes ever harder blows.
    void CoordinatedStrike()
    {
        std::vector<Player*> targets;
        for (Player* player : RandomPlayers(40, 15.0f))
            if (m_creature->CanReachWithMeleeAutoAttack(player))
                targets.push_back(player);
        if (targets.empty())
            return;

        if (targets.size() == 1)
            m_creature->CastSpell(m_creature, SPELL_FOCUSED_ASSAULT, true);

        auto const victim = std::find(targets.begin(), targets.end(), m_creature->GetVictim());
        bool const hasVictim = victim != targets.end();
        if (hasVictim)
            std::iter_swap(targets.begin(), victim);
        while (targets.size() > 3)
            targets.erase(targets.begin() + urand(hasVictim ? 1 : 0, targets.size() - 1));
        for (Player* player : targets)
            m_creature->CastSpell(player, SPELL_COORDINATED_STRIKE, true);
    }

    void UpdateAI(uint32 const diff) override
    {
        if (!m_creature->SelectHostileTarget() || !m_creature->GetVictim())
            return;

        float const health = m_creature->GetHealthPercent();
        uint32 const phase = health > 75.0f ? 0 : health > 50.0f ? 1 : health > 25.0f ? 2 : 3;
        if (phase > m_phase)
            SetPhase(phase);

        if (m_phase == 0 || m_phase == 3)
            if (CastWhenReady(m_spew, diff, m_creature, urand(0, 1) ? SPELL_FLAME_SPEW_SIDES : SPELL_FLAME_SPEW_BACK, 19000))
                m_creature->StopMoving();
        if (m_phase == 1 || m_phase == 3)
            CastWhenReady(m_ooze, diff, m_creature, SPELL_OOZING_EXPULSION, 40000);

        CastWhenReady(m_flameSpit, diff, RandomPlayer(), SPELL_FLAME_SPIT, 10000);
        CastWhenReady(m_corrosiveSpit, diff, RandomPlayer(), SPELL_CORROSIVE_SPIT, 10000);
        CastWhenReady(m_frozenSpit, diff, m_creature->GetVictim(), SPELL_FROZEN_SPIT, 10000);
        if (Ready(m_strike, diff) && !m_creature->IsNonMeleeSpellCasted(false))
        {
            CoordinatedStrike();
            m_strike = 6000;
        }

        DoMeleeAttackIfReady();
    }
};

struct npc_creeping_expulsionAI : public ScriptedAI
{
    explicit npc_creeping_expulsionAI(Creature* creature) : ScriptedAI(creature) { npc_creeping_expulsionAI::Reset(); }

    bool m_started;

    void Reset() override { m_started = false; }

    void JustDied(Unit* /*killer*/) override
    {
        m_creature->CastSpell(m_creature, SPELL_NOXIOUS_CLOUD, true);
    }

    void UpdateAI(uint32 const /*diff*/) override
    {
        if (!m_started)
        {
            m_started = true;
            DoCastSpellIfCan(m_creature, SPELL_POISON_SHOCK_AURA, CF_TRIGGERED);
            m_creature->SetInCombatWithZone();
        }

        if (m_creature->SelectHostileTarget() && m_creature->GetVictim())
            DoMeleeAttackIfReady();
    }
};

// 34712, 34713 - Flame Spew: three heads, three cones; the free one lies behind or at the sides
struct spell_trioch_flame_spew : public SpellScript
{
    bool OnEffectExecute(Spell* spell, SpellEffectIndex /*effIdx*/) const override
    {
        Unit* caster = spell->m_casterUnit;
        if (!caster)
            return false;

        bool const sides = spell->m_spellInfo->Id == SPELL_FLAME_SPEW_SIDES;
        std::list<Player*> players;
        caster->GetAlivePlayerListInRange(caster, players, 40.0f);
        for (Player* player : players)
        {
            float angle = std::abs(Geometry::NormalizeOrientation(caster->GetAngle(player) - caster->GetOrientation() + M_PI_F) - M_PI_F);
            bool const burnt = angle < M_PI_F / 4 || (sides ? angle < 3 * M_PI_F / 4 : angle > 3 * M_PI_F / 4);
            if (burnt)
                caster->CastSpell(player, SPELL_FLAME_SPEW_DAMAGE, true);
        }
        return false;
    }
};

// 34719 - Oozing Expulsion
struct spell_oozing_expulsion : public SpellScript
{
    bool OnEffectExecute(Spell* spell, SpellEffectIndex /*effIdx*/) const override
    {
        if (Unit* caster = spell->m_casterUnit)
            for (int i = 0; i < 3; ++i)
            {
                float x, y, z;
                caster->GetNearPoint(caster, x, y, z, 1.0f, 8.0f, caster->GetOrientation() + i * 2 * M_PI_F / 3);
                caster->SummonCreature(NPC_CREEPING_EXPULSION, x, y, z, 0.0f, TEMPSUMMON_TIMED_OR_CORPSE_DESPAWN, 120000);
            }
        return false;
    }
};

void AddSC_boss_trioch()
{
    RegisterTimbermawAI<boss_triochAI>("boss_trioch");
    RegisterTimbermawAI<npc_creeping_expulsionAI>("npc_creeping_expulsion");
    RegisterTimbermawSpell<spell_trioch_flame_spew>("spell_trioch_flame_spew");
    RegisterTimbermawSpell<spell_oozing_expulsion>("spell_oozing_expulsion");
}
