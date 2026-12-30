#include "scriptPCH.h"
#include "blackwing_lair.h"

enum
{
    SPELL_ACID_BOMB            = 30194,
    SPELL_ACID_POOL            = 30195,
    SPELL_CHEMICAL_RAGE        = 30196,
    SPELL_COLLIDE              = 30197,
    SPELL_FALLING_DEBRIS       = 30198,
    SPELL_CRUMBLING_FOUNDATION = 30199,
    SPELL_CAVE_IN              = 30201,
    SPELL_CONCUSSION           = 30202,
    SPELL_PILLAR_BREAKER       = 30203,
    SPELL_TRANSMUTE_TO_GOLD    = 30204,
    SPELL_CHARGE_WARNING       = 30205,

    GO_STRUCTURAL_PILLAR       = 379551,

    POINT_CHARGE               = 1,
    DEBRIS_DAMAGE              = 900
};

// Ezzel rides the ogre Ton'Raka. His charges have to end at one of the hall's pillars: only that
// stops his rage, but every pillar that breaks makes the ceiling worse.
struct boss_ezzel_darkbrewerAI : public ScriptedAI
{
    explicit boss_ezzel_darkbrewerAI(Creature* creature) : ScriptedAI(creature) { boss_ezzel_darkbrewerAI::Reset(); }

    // The timers are estimates, no recording of the fight is known.
    uint32 m_acidBomb;
    uint32 m_charge;
    uint32 m_chargeEnd;
    uint32 m_rages;
    bool m_chargeReady;
    bool m_charging;
    bool m_transmuted;
    ObjectGuid m_chargeTarget;
    ObjectGuid m_chargePillar;

    void Reset() override
    {
        m_acidBomb = 8000;
        m_charge = 25000;
        m_chargeEnd = 0;
        m_rages = 0;
        m_chargeReady = false;
        m_charging = false;
        m_transmuted = false;
        m_chargeTarget.Clear();
        m_chargePillar.Clear();
    }

    std::list<GameObject*> GetPillars() const
    {
        std::list<GameObject*> pillars;
        m_creature->GetGameObjectListWithEntryInGrid(pillars, GO_STRUCTURAL_PILLAR, 150.0f);
        return pillars;
    }

    void RestorePillars() const
    {
        for (GameObject* pillar : GetPillars())
            if (!pillar->isSpawned())
                pillar->Respawn();
    }

    void Aggro(Unit* /*who*/) override { m_creature->SetInCombatWithZone(); }

    void EnterEvadeMode() override
    {
        RestorePillars();
        ScriptedAI::EnterEvadeMode();
    }

    void JustRespawned() override
    {
        RestorePillars();
        ScriptedAI::JustRespawned();
    }

    Unit* RandomPlayer() const
    {
        return m_creature->SelectAttackingTarget(ATTACKING_TARGET_RANDOM, 0, nullptr, SELECT_FLAG_PLAYER);
    }

    static bool Ready(uint32& timer, uint32 diff)
    {
        timer = timer > diff ? timer - diff : 0;
        return !timer;
    }

    // The first standing pillar on the way.
    GameObject* FindPillarOnTheWay(float x, float y) const
    {
        float const startX = m_creature->GetPositionX();
        float const startY = m_creature->GetPositionY();
        float const length = std::hypot(x - startX, y - startY);
        if (length < 1.0f)
            return nullptr;

        float const dirX = (x - startX) / length;
        float const dirY = (y - startY) / length;
        GameObject* first = nullptr;
        float nearest = length;
        for (GameObject* pillar : GetPillars())
        {
            if (!pillar->isSpawned())
                continue;
            float const offX = pillar->GetPositionX() - startX;
            float const offY = pillar->GetPositionY() - startY;
            float const along = offX * dirX + offY * dirY;
            if (along > 0.0f && along < nearest && std::fabs(offX * dirY - offY * dirX) < 3.5f)
            {
                nearest = along;
                first = pillar;
            }
        }
        return first;
    }

    void StartCharge()
    {
        Unit* target = m_creature->GetMap()->GetUnit(m_chargeTarget);
        if (!target || !target->IsAlive())
            return;

        float x, y, z;
        target->GetPosition(x, y, z);
        m_chargePillar.Clear();
        if (GameObject* pillar = FindPillarOnTheWay(x, y))
        {
            m_chargePillar = pillar->GetObjectGuid();
            pillar->GetNearPoint(m_creature, x, y, z, 0.0f, 2.0f, pillar->GetAngle(m_creature));
        }

        m_charging = true;
        m_chargeEnd = m_creature->GetDistance2d(x, y) < 3.0f ? 500 : 6000;
        m_creature->AttackStop();
        m_creature->GetMotionMaster()->MovePoint(POINT_CHARGE, x, y, z, MOVE_PATHFINDING | MOVE_RUN_MODE, 35.0f);
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type == POINT_MOTION_TYPE && id == POINT_CHARGE && m_charging)
            FinishCharge();
    }

    void FinishCharge()
    {
        m_charging = false;
        GameObject* pillar = m_creature->GetMap()->GetGameObject(m_chargePillar);
        if (pillar && pillar->isSpawned() && m_creature->GetDistance2d(pillar) < 8.0f)
            HitPillar(pillar);
        else if (Player* player = m_creature->GetMap()->GetPlayer(m_chargeTarget))
        {
            if (player->IsAlive() && m_creature->GetDistance2d(player) < 8.0f)
                m_creature->CastSpell(player, SPELL_COLLIDE, true);
        }
        m_chargeTarget.Clear();
        m_chargePillar.Clear();
    }

    void HitPillar(GameObject* pillar)
    {
        uint32 stacks = 0;
        if (SpellAuraHolder const* foundation = m_creature->GetSpellAuraHolder(SPELL_CRUMBLING_FOUNDATION))
            stacks = foundation->GetStackAmount();

        pillar->Despawn();
        m_creature->RemoveAurasDueToSpell(SPELL_CHEMICAL_RAGE);
        m_creature->CastSpell(m_creature, SPELL_PILLAR_BREAKER, true);
        m_creature->CastCustomSpell(m_creature, SPELL_FALLING_DEBRIS, int32(DEBRIS_DAMAGE * (100 + 20 * stacks) / 100), {}, {}, true);
        m_creature->CastSpell(m_creature, SPELL_CRUMBLING_FOUNDATION, true);
        m_creature->CastSpell(m_creature, SPELL_CONCUSSION, true);
    }

    bool IsPillarLeft() const
    {
        for (GameObject const* pillar : GetPillars())
            if (pillar->isSpawned())
                return true;
        return false;
    }

    void UpdateAI(uint32 const diff) override
    {
        // Whoever he warned is charged when the cast is over, immune or not.
        if (m_chargeReady && !m_creature->IsNonMeleeSpellCasted(false))
        {
            m_chargeReady = false;
            StartCharge();
        }

        // Nobody may turn him around on his way. A target right next to him leaves no way to run.
        if (m_charging)
        {
            if (!Ready(m_chargeEnd, diff))
                return;
            FinishCharge();
        }

        if (!m_creature->SelectHostileTarget() || !m_creature->GetVictim())
            return;

        if (m_creature->HasUnitState(UNIT_STATE_STUNNED) || m_creature->IsNonMeleeSpellCasted(false))
            return;

        if (!m_transmuted && m_creature->GetHealthPercent() < 10.0f)
        {
            if (DoCastSpellIfCan(m_creature, SPELL_TRANSMUTE_TO_GOLD) == CAST_OK)
                m_transmuted = true;
            return;
        }

        // At 75, 50 and 25 percent
        if (m_rages < 3 && m_creature->GetHealthPercent() < 75.0f - 25.0f * m_rages)
        {
            if (DoCastSpellIfCan(m_creature, SPELL_CHEMICAL_RAGE, CF_TRIGGERED) == CAST_OK)
            {
                ++m_rages;
                m_charge = std::min<uint32>(m_charge, 4000);
            }
        }

        if (Ready(m_charge, diff))
        {
            if (!IsPillarLeft())
            {
                // Nothing holds the ceiling any more.
                if (DoCastSpellIfCan(m_creature, SPELL_CAVE_IN) == CAST_OK)
                    m_charge = 10000;
            }
            else if (Unit* target = RandomPlayer())
            {
                if (DoCastSpellIfCan(target, SPELL_CHARGE_WARNING) == CAST_OK)
                {
                    m_creature->MonsterTextEmote((std::string("Ton'Raka is preparing to charge ") + target->GetName() + "!").c_str(), target, true);
                    m_chargeTarget = target->GetObjectGuid();
                    m_chargeReady = true;
                    m_charge = m_creature->HasAura(SPELL_CHEMICAL_RAGE) ? 15000 : 30000;
                    return;
                }
            }
        }

        if (Ready(m_acidBomb, diff))
        {
            if (Unit* target = RandomPlayer())
            {
                float const x = target->GetPositionX(), y = target->GetPositionY(), z = target->GetPositionZ();
                if (m_creature->CastSpell(x, y, z, SPELL_ACID_BOMB, false) == SPELL_CAST_OK)
                {
                    m_creature->CastSpell(x, y, z, SPELL_ACID_POOL, true);
                    m_acidBomb = 12000;
                }
            }
        }

        DoMeleeAttackIfReady();
    }
};

CreatureAI* GetAI_boss_ezzel_darkbrewer(Creature* creature)
{
    return new boss_ezzel_darkbrewerAI(creature);
}

void AddSC_boss_ezzel_darkbrewer()
{
    Script* script = new Script;
    script->Name = "boss_ezzel_darkbrewer";
    script->GetAI = &GetAI_boss_ezzel_darkbrewer;
    script->RegisterSelf();
}
