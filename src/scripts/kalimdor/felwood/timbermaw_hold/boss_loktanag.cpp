#include "scriptPCH.h"
#include "timbermaw_hold.h"

enum
{
    SPELL_VENOMOUS_VINES       = 52806,
    SPELL_AURA_OF_INFECTION    = 52807,
    SPELL_SPORES_OF_CORRUPTION = 52812,
    SPELL_INFECTED_SECRETION   = 52813,

    // Corrupted Globule
    SPELL_SICKENING_SLUDGE     = 52809,
    SPELL_AGGRESSIVE_CORROSION = 52811
};

struct boss_loktanagAI : public timbermaw_bossAI
{
    explicit boss_loktanagAI(Creature* creature) : timbermaw_bossAI(creature, TYPE_LOKTANAG) { boss_loktanagAI::Reset(); }

    uint32 m_vines, m_secretion, m_spores;

    void Reset() override
    {
        m_vines = 3100;
        m_secretion = 4700;
        m_spores = 45500;
    }

    void Aggro(Unit* who) override
    {
        timbermaw_bossAI::Aggro(who);
        DoCastSpellIfCan(m_creature, SPELL_AURA_OF_INFECTION, CF_TRIGGERED);
    }

    void EnterEvadeMode() override
    {
        m_creature->RemoveAurasDueToSpell(SPELL_AURA_OF_INFECTION);
        timbermaw_bossAI::EnterEvadeMode();
    }

    void UpdateAI(uint32 const diff) override
    {
        if (!m_creature->SelectHostileTarget() || !m_creature->GetVictim())
            return;

        CastWhenReady(m_vines, diff, m_creature->GetVictim(), SPELL_VENOMOUS_VINES, urand(11000, 14500));
        CastWhenReady(m_secretion, diff, RandomPlayer(), SPELL_INFECTED_SECRETION, urand(12000, 14500));
        CastWhenReady(m_spores, diff, m_creature, SPELL_SPORES_OF_CORRUPTION, 45000);

        DoMeleeAttackIfReady();
    }
};

struct npc_corrupted_globuleAI : public ScriptedAI
{
    explicit npc_corrupted_globuleAI(Creature* creature) : ScriptedAI(creature) { npc_corrupted_globuleAI::Reset(); }

    uint32 m_corrosion;
    bool m_hunting;

    void Reset() override
    {
        m_corrosion = urand(6000, 12000);
        m_hunting = false;
    }

    void UpdateAI(uint32 const diff) override
    {
        if (!m_hunting)
        {
            m_hunting = true;
            DoCastSpellIfCan(m_creature, SPELL_SICKENING_SLUDGE, CF_TRIGGERED | CF_AURA_NOT_PRESENT);
            m_creature->SetInCombatWithZone();
        }

        if (!m_creature->SelectHostileTarget() || !m_creature->GetVictim())
            return;

        if (timbermaw_bossAI::Ready(m_corrosion, diff) && DoCastSpellIfCan(m_creature->GetVictim(), SPELL_AGGRESSIVE_CORROSION) == CAST_OK)
            m_corrosion = urand(12000, 18000);

        DoMeleeAttackIfReady();
    }
};

void AddSC_boss_loktanag()
{
    RegisterTimbermawAI<boss_loktanagAI>("boss_loktanag");
    RegisterTimbermawAI<npc_corrupted_globuleAI>("npc_corrupted_globule");
}
