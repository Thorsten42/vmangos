#include "scriptPCH.h"
#include "timbermaw_hold.h"

enum
{
    SPELL_INTRUDER_OF_THE_DREAM = 34767,
    SPELL_MIASMA                = 34770,
    SPELL_THORN_BURST           = 34773,
    SPELL_LUCID_NIGHTMARE       = 34774,
    SPELL_NIGHTMARE_BURST       = 34775,
    SPELL_DECAYING_MIASMA       = 34776,
    SPELL_RESTORED_STRENGTH     = 34777,
    SPELL_SATYR_STRIKE          = 34778,
    SPELL_ULTIMATE_SACRIFICE    = 34779,
    SPELL_REFORM_BODY           = 34780,
    SPELL_RETURN_TO_BODY        = 34781,

    NPC_DREADFUL_MIASMA         = 57646,
    NPC_INVADING_MIASMA         = 57647,
    NPC_XAVIAN_IMAGE            = 57648,
    NPC_XAVIAN_FORM             = 57649,
    NPC_DREAMFORM               = 60699,

    DREAMFORM_START_PERCENT     = 35,                       // from the healing it took; after a failed return estimated
    REFORMED_PERCENT            = 30                        // estimated
};

/* His body falls, but it reforms within ten seconds unless his Dreamform returns to it in that
 * time. The Dreamform starts its own ten second cast when it has been healed to full health. */
struct boss_kronnAI : public timbermaw_bossAI
{
    explicit boss_kronnAI(Creature* creature) : timbermaw_bossAI(creature, TYPE_KRONN) { boss_kronnAI::Reset(); }

    bool m_fallen = false;
    uint32 m_reform, m_dreamform, m_return;
    uint32 m_burst, m_thorns, m_intruder, m_nightmare, m_dreadful, m_invading, m_image, m_form;
    ObjectGuid m_dreamformGuid;

    void Reset() override
    {
        Rise();
        m_reform = 0;
        m_return = 0;
        m_dreamform = 7500;
        m_burst = 5000;
        m_thorns = 8000;
        m_intruder = 10000;
        m_nightmare = 18000;
        m_dreadful = 17000;
        m_invading = 77000;
        m_image = 17000;
        m_form = 55000;
        m_dreamformGuid.Clear();
    }

    void Rise()
    {
        if (!m_fallen)
            return;
        m_fallen = false;
        m_creature->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE);
        m_creature->SetStandState(UNIT_STAND_STATE_STAND);
        SetCombatMovement(true);
        SetMeleeAttack(true);
    }

    void Fall()
    {
        m_fallen = true;
        m_reform = 10000;
        m_creature->InterruptNonMeleeSpells(true);
        m_creature->SetHealth(1);
        SetCombatMovement(false);
        SetMeleeAttack(false);
        m_creature->StopMoving();
        m_creature->SetStandState(UNIT_STAND_STATE_KNEEL);
        m_creature->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE);
        DoCastSpellIfCan(m_creature, SPELL_REFORM_BODY, CF_FORCE_CAST);
    }

    void DamageTaken(Unit* /*dealer*/, uint32& damage) override
    {
        if (m_ending)
            return;
        if (m_fallen)
            damage = 0;
        else if (damage >= m_creature->GetHealth())
        {
            damage = 0;
            Fall();
        }
    }

    bool m_ending = false;

    void EndFight()
    {
        // His Dreamform is home again: the corrupted body gives up.
        m_ending = true;
        m_creature->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE);
        m_creature->SetStandState(UNIT_STAND_STATE_STAND);  // or the corpse goes on kneeling
        Unit* killer = m_creature->GetVictim();
        if (!killer)
            killer = RandomPlayer();
        (killer ? killer : m_creature)->DealDamage(m_creature, m_creature->GetHealth(), nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
        m_ending = false;
    }

    void SummonAround(uint32 entry, uint32 count, float distance, uint32 lifetime)
    {
        float const start = frand(0.0f, 2 * M_PI_F);
        for (uint32 i = 0; i < count; ++i)
        {
            float x, y, z;
            m_creature->GetNearPoint(m_creature, x, y, z, 1.0f, distance, start + i * 2 * M_PI_F / count);
            m_creature->SummonCreature(entry, x, y, z, 0.0f, TEMPSUMMON_TIMED_OR_DEAD_DESPAWN, lifetime);
        }
    }

    void UpdateDreamform(uint32 const diff)
    {
        if (m_dreamform)
        {
            if (Ready(m_dreamform, diff))
            {
                float x, y, z;
                m_creature->GetNearPoint(m_creature, x, y, z, 1.0f, 15.0f, frand(0.0f, 2 * M_PI_F));
                if (Creature* dream = m_creature->SummonCreature(NPC_DREAMFORM, x, y, z, 0.0f, TEMPSUMMON_MANUAL_DESPAWN))
                {
                    dream->SetHealthPercent(DREAMFORM_START_PERCENT);
                    m_dreamformGuid = dream->GetObjectGuid();
                }
            }
            return;
        }

        Creature* dream = m_creature->GetMap()->GetCreature(m_dreamformGuid);
        if (!dream || !dream->IsAlive())
        {
            // The nightmare has eaten it: a new one comes after a while (estimated).
            m_return = 0;
            m_dreamform = 15000;
            return;
        }

        if (!m_return)
        {
            if (dream->IsFullHealth())
            {
                m_return = 10000;
                dream->CastSpell(dream, SPELL_RETURN_TO_BODY, false);
            }
        }
        else if (Ready(m_return, diff))
        {
            if (m_fallen)
                EndFight();
            else
                dream->SetHealthPercent(DREAMFORM_START_PERCENT);
        }
    }

    void UpdateAI(uint32 const diff) override
    {
        if (!m_creature->SelectHostileTarget() || !m_creature->GetVictim())
            return;

        UpdateDreamform(diff);
        if (!m_creature->IsAlive())
            return;

        if (m_fallen)
        {
            if (Ready(m_reform, diff))
            {
                // A Dreamform that is on its way in time still gets there.
                if (m_return)
                    return;
                Rise();
                m_creature->SetHealthPercent(REFORMED_PERCENT);
                if (Unit* victim = m_creature->GetVictim())
                    m_creature->GetMotionMaster()->MoveChase(victim);
            }
            return;
        }

        CastWhenReady(m_burst, diff, m_creature, SPELL_NIGHTMARE_BURST, 30000);
        CastWhenReady(m_thorns, diff, m_creature->GetVictim(), SPELL_THORN_BURST, 12000);
        CastWhenReady(m_nightmare, diff, RandomPlayer(SELECT_FLAG_NOT_IN_MELEE_RANGE), SPELL_LUCID_NIGHTMARE, 20000);
        if (Ready(m_intruder, diff))
        {
            for (Player* player : RandomPlayers(2))
                m_creature->CastSpell(player, SPELL_INTRUDER_OF_THE_DREAM, true);
            m_intruder = 10000;
        }
        if (Ready(m_dreadful, diff))
        {
            SummonAround(NPC_DREADFUL_MIASMA, 4, 20.0f, 60000);
            m_dreadful = 16000;
        }
        if (Ready(m_invading, diff))
        {
            SummonAround(NPC_INVADING_MIASMA, 2, 30.0f, 60000);
            m_invading = 16000;
        }
        if (Ready(m_image, diff))
        {
            SummonAround(NPC_XAVIAN_IMAGE, 1, 12.0f, 60000);
            m_image = 35000;
        }
        if (Ready(m_form, diff))
        {
            SummonAround(NPC_XAVIAN_FORM, 1, 12.0f, 60000);
            m_form = 35000;
        }

        DoMeleeAttackIfReady();
    }
};

struct npc_dreamform_of_kronnAI : public Scripted_NoMovementAI
{
    explicit npc_dreamform_of_kronnAI(Creature* creature) : Scripted_NoMovementAI(creature) { npc_dreamform_of_kronnAI::Reset(); }

    void Reset() override
    {
        m_creature->ClearCreatureState(CSTATE_REGEN_HEALTH);
        SetMeleeAttack(false);
    }

    void EnterEvadeMode() override {}                       // its health is the players' work
    void MoveInLineOfSight(Unit* /*who*/) override {}
    void UpdateAI(uint32 const /*diff*/) override {}
};

// Dreadful Miasma drifts to the players, Invading Miasma also strikes.
struct npc_kronn_miasmaAI : public ScriptedAI
{
    explicit npc_kronn_miasmaAI(Creature* creature) : ScriptedAI(creature) { npc_kronn_miasmaAI::Reset(); }

    bool m_started;
    uint32 m_strike;

    void Reset() override
    {
        m_started = false;
        m_strike = 2000;
    }

    void UpdateAI(uint32 const diff) override
    {
        bool const invading = m_creature->GetEntry() == NPC_INVADING_MIASMA;
        if (!m_started)
        {
            m_started = true;
            if (!invading)
                DoCastSpellIfCan(m_creature, SPELL_MIASMA, CF_TRIGGERED);
            m_creature->SetInCombatWithZone();
        }

        if (!m_creature->SelectHostileTarget() || !m_creature->GetVictim())
            return;

        if (invading && timbermaw_bossAI::Ready(m_strike, diff))
        {
            if (Unit* target = m_creature->SelectAttackingTarget(ATTACKING_TARGET_RANDOM, 0, SPELL_DECAYING_MIASMA, SELECT_FLAG_PLAYER))
                DoCastSpellIfCan(target, SPELL_DECAYING_MIASMA);
            m_strike = 2000;
        }
    }
};

struct npc_xavian_formAI : public ScriptedAI
{
    explicit npc_xavian_formAI(Creature* creature) : ScriptedAI(creature) { npc_xavian_formAI::Reset(); }

    bool m_started;
    uint32 m_strike, m_sacrifice;

    void Reset() override
    {
        m_started = false;
        m_strike = 2500;
        m_sacrifice = 9500;
    }

    void UpdateAI(uint32 const diff) override
    {
        if (!m_started)
        {
            m_started = true;
            m_creature->SetInCombatWithZone();
        }

        if (!m_creature->SelectHostileTarget() || !m_creature->GetVictim())
            return;

        if (m_creature->GetEntry() == NPC_XAVIAN_FORM)
        {
            if (timbermaw_bossAI::Ready(m_strike, diff) && DoCastSpellIfCan(m_creature->GetVictim(), SPELL_SATYR_STRIKE) == CAST_OK)
                m_strike = 10000;
            if (timbermaw_bossAI::Ready(m_sacrifice, diff))
            {
                ScriptedInstance* instance = static_cast<ScriptedInstance*>(m_creature->GetInstanceData());
                Creature* kronn = instance ? instance->GetSingleCreatureFromStorage(NPC_KRONN) : nullptr;
                if (!kronn || !kronn->IsAlive() || DoCastSpellIfCan(kronn, SPELL_ULTIMATE_SACRIFICE) == CAST_OK)
                    m_sacrifice = 9500;
            }
        }

        DoMeleeAttackIfReady();
    }
};

// 34779 - Ultimate Sacrifice: gives its life to restore Kronn
struct spell_ultimate_sacrifice : public SpellScript
{
    bool OnEffectExecute(Spell* spell, SpellEffectIndex effIdx) const override
    {
        if (effIdx != EFFECT_INDEX_0)
            return true;
        if (Unit* kronn = spell->GetUnitTarget())
            if (kronn->GetEntry() == NPC_KRONN && kronn->IsAlive())
                kronn->CastSpell(kronn, SPELL_RESTORED_STRENGTH, true);
        return false;
    }
};

void AddSC_boss_kronn()
{
    RegisterTimbermawAI<boss_kronnAI>("boss_kronn");
    RegisterTimbermawAI<npc_dreamform_of_kronnAI>("npc_dreamform_of_kronn");
    RegisterTimbermawAI<npc_kronn_miasmaAI>("npc_kronn_miasma");
    RegisterTimbermawAI<npc_xavian_formAI>("npc_xavian_form");
    RegisterTimbermawSpell<spell_ultimate_sacrifice>("spell_ultimate_sacrifice");
}
