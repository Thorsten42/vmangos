#include "scriptPCH.h"
#include "timbermaw_hold.h"

enum
{
    // Rotgrowl
    SPELL_REVIVE_PET          = 30208,
    SPELL_SPIRIT_BOND         = 49039,
    SPELL_BROKEN_BOND         = 49040,
    SPELL_KILL_COMMAND        = 49044,
    SPELL_VOLLEY_OF_ARROWS    = 49047,
    SPELL_HUNTERS_MARK        = 49048,
    SPELL_FIRE_SOAKED_ARROW   = 49569,

    // Kodiak
    SPELL_LACERATE            = 49041,
    SPELL_FEARFUL_ROAR        = 49042,
    SPELL_RAGE_OF_THE_URSA    = 49043,

    KODIAK_DOWN_TIME          = 25000                       // estimated: from his fall to Revive Pet
};

struct boss_kodiakAI : public ScriptedAI
{
    explicit boss_kodiakAI(Creature* creature) : ScriptedAI(creature) { boss_kodiakAI::Reset(); }

    bool m_down = false;
    uint32 m_lacerate, m_roar, m_rage, m_huntTimer;
    ObjectGuid m_hunted;

    void Reset() override
    {
        SetDown(false);
        m_lacerate = 1000;
        m_roar = 12000;
        m_rage = 15800;
        m_huntTimer = 0;
        m_hunted.Clear();
    }

    Creature* GetRotgrowl() const
    {
        ScriptedInstance* instance = static_cast<ScriptedInstance*>(m_creature->GetInstanceData());
        return instance ? instance->GetSingleCreatureFromStorage(NPC_ROTGROWL) : nullptr;
    }

    // He is not killed for good: he lies there until Rotgrowl calls him back or falls himself.
    void SetDown(bool down)
    {
        if (m_down == down)
            return;

        m_down = down;
        if (down)
        {
            m_creature->InterruptNonMeleeSpells(true);
            m_creature->RemoveAllAuras();
            m_creature->AttackStop();
            m_creature->SetHealth(1);
            m_creature->StopMoving();
            m_creature->GetMotionMaster()->Clear(false);
            m_creature->GetMotionMaster()->MoveIdle();
        }
        else if (m_creature->IsAlive())
            m_creature->SetHealth(m_creature->GetMaxHealth());

        m_creature->SetStandState(down ? UNIT_STAND_STATE_DEAD : UNIT_STAND_STATE_STAND);
        if (down)
            m_creature->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE | UNIT_FLAG_SPAWNING);
        else
            m_creature->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE | UNIT_FLAG_SPAWNING);
    }

    void Revive()
    {
        SetDown(false);
        if (Unit* victim = m_creature->GetVictim())
            m_creature->GetMotionMaster()->MoveChase(victim);
        DoCastSpellIfCan(m_creature, SPELL_RAGE_OF_THE_URSA, CF_TRIGGERED);
        m_rage = 40000;
        m_lacerate = 15000;
    }

    void Hunt(Unit* target)
    {
        if (m_down)
            return;
        m_hunted = target->GetObjectGuid();
        m_huntTimer = 6000;                                 // the length of Kill Command
        AttackStart(target);
    }

    void Aggro(Unit* who) override
    {
        if (Creature* rotgrowl = GetRotgrowl())
            if (rotgrowl->IsAlive() && !rotgrowl->IsInCombat())
                rotgrowl->AI()->AttackStart(who);
    }

    void DamageTaken(Unit* /*dealer*/, uint32& damage) override
    {
        if (m_down)
        {
            damage = 0;
            return;
        }
        if (damage < m_creature->GetHealth())
            return;

        Creature* rotgrowl = GetRotgrowl();
        if (!rotgrowl || !rotgrowl->IsAlive())
            return;

        damage = 0;
        SetDown(true);
    }

    void UpdateAI(uint32 const diff) override
    {
        if (m_down || !m_creature->SelectHostileTarget() || !m_creature->GetVictim())
            return;

        if (m_huntTimer)
        {
            Unit* hunted = m_creature->GetMap()->GetUnit(m_hunted);
            if (!hunted || !hunted->IsAlive() || m_huntTimer <= diff)
                m_huntTimer = 0;
            else
            {
                m_huntTimer -= diff;
                if (m_creature->GetVictim() != hunted)
                    AttackStart(hunted);
            }
        }

        if (timbermaw_bossAI::Ready(m_lacerate, diff) && DoCastSpellIfCan(m_creature->GetVictim(), SPELL_LACERATE) == CAST_OK)
            m_lacerate = 15000;
        if (timbermaw_bossAI::Ready(m_roar, diff) && DoCastSpellIfCan(m_creature, SPELL_FEARFUL_ROAR) == CAST_OK)
            m_roar = 45000;
        if (timbermaw_bossAI::Ready(m_rage, diff) && DoCastSpellIfCan(m_creature, SPELL_RAGE_OF_THE_URSA) == CAST_OK)
            m_rage = 40000;

        DoMeleeAttackIfReady();
    }
};

struct boss_rotgrowlAI : public timbermaw_bossAI
{
    explicit boss_rotgrowlAI(Creature* creature) : timbermaw_bossAI(creature, TYPE_ROTGROWL) { boss_rotgrowlAI::Reset(); }

    uint32 m_volley, m_mark, m_killCommand, m_revive;
    ObjectGuid m_marked;

    void Reset() override
    {
        m_volley = 7700;
        m_mark = 9800;
        m_killCommand = 25000;                              // estimated: not in the log
        m_revive = 0;
        m_marked.Clear();
        m_creature->RemoveAurasDueToSpell(SPELL_BROKEN_BOND);
    }

    boss_kodiakAI* GetKodiak() const
    {
        Creature* kodiak = m_instance ? m_instance->GetSingleCreatureFromStorage(NPC_KODIAK) : nullptr;
        return kodiak && kodiak->IsAlive() ? dynamic_cast<boss_kodiakAI*>(kodiak->AI()) : nullptr;
    }

    void Aggro(Unit* who) override
    {
        timbermaw_bossAI::Aggro(who);
        DoCastSpellIfCan(m_creature, SPELL_SPIRIT_BOND, CF_TRIGGERED);
        if (boss_kodiakAI* kodiak = GetKodiak())
            if (!kodiak->m_creature->IsInCombat())
                kodiak->AttackStart(who);
    }

    void EnterEvadeMode() override
    {
        if (boss_kodiakAI* kodiak = GetKodiak())
        {
            kodiak->SetDown(false);
            kodiak->EnterEvadeMode();
        }
        timbermaw_bossAI::EnterEvadeMode();
    }

    void JustDied(Unit* killer) override
    {
        timbermaw_bossAI::JustDied(killer);
        if (boss_kodiakAI* kodiak = GetKodiak())
        {
            kodiak->SetDown(false);
            kodiak->m_creature->DealDamage(kodiak->m_creature, kodiak->m_creature->GetHealth(), nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
        }
    }

    void UpdateAI(uint32 const diff) override
    {
        if (!m_creature->SelectHostileTarget() || !m_creature->GetVictim())
            return;

        if (boss_kodiakAI* kodiak = GetKodiak())
        {
            if (kodiak->m_down)
            {
                if (!m_revive)
                {
                    m_revive = KODIAK_DOWN_TIME;
                    m_creature->RemoveAurasDueToSpell(SPELL_SPIRIT_BOND);
                    DoCastSpellIfCan(m_creature, SPELL_BROKEN_BOND, CF_TRIGGERED);
                }
                else if (Ready(m_revive, diff))
                {
                    m_creature->SendSpellGo(kodiak->m_creature, SPELL_REVIVE_PET);
                    kodiak->Revive();
                    m_creature->RemoveAurasDueToSpell(SPELL_BROKEN_BOND);
                    DoCastSpellIfCan(m_creature, SPELL_SPIRIT_BOND, CF_TRIGGERED);
                }
            }
            else if (Ready(m_killCommand, diff))
                if (Unit* target = RandomPlayer())
                {
                    m_creature->SendSpellGo(target, SPELL_KILL_COMMAND);
                    kodiak->Hunt(target);
                    m_killCommand = 30000;
                }
        }

        if (!m_creature->IsNonMeleeSpellCasted(false))
        {
            if (!m_marked.IsEmpty())
            {
                Unit* marked = m_creature->GetMap()->GetUnit(m_marked);
                m_marked.Clear();
                if (marked && marked->IsAlive())
                    DoCastSpellIfCan(marked, SPELL_FIRE_SOAKED_ARROW);
            }
            else if (Ready(m_mark, diff))
            {
                if (Unit* target = RandomPlayer())
                    if (DoCastSpellIfCan(target, SPELL_HUNTERS_MARK, CF_TRIGGERED) == CAST_OK)
                    {
                        m_marked = target->GetObjectGuid();
                        m_mark = 25000;
                    }
            }
            else
                CastWhenReady(m_volley, diff, RandomPlayer(), SPELL_VOLLEY_OF_ARROWS, 10000);
        }
        else
        {
            m_mark -= std::min(m_mark, diff);
            m_volley -= std::min(m_volley, diff);
        }

        DoMeleeAttackIfReady();
    }
};

void AddSC_boss_rotgrowl()
{
    RegisterTimbermawAI<boss_rotgrowlAI>("boss_rotgrowl");
    RegisterTimbermawAI<boss_kodiakAI>("boss_kodiak");
}
