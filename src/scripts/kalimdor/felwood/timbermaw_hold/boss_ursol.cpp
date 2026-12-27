#include "scriptPCH.h"
#include "timbermaw_hold.h"

enum
{
    SPELL_TWISTED_LIGHTNING        = 37073,
    SPELL_SHADOW_NOVA              = 37074,
    SPELL_TOTEM_OF_CORRUPTION      = 37075,
    SPELL_CHAIN_LIGHTNING          = 37076,
    SPELL_ROTTEN_EARTH_SHOCK       = 37077,
    SPELL_NIGHTMARE_FIRE           = 37078,
    SPELL_BRUTALIZING_THRASH       = 37079,
    SPELL_MIND_SHATTERING_RUMBLE   = 37081,
    SPELL_POOL_ON_THE_GROUND       = 37083,
    SPELL_POOL_OF_NIGHTMARES       = 37084,
    SPELL_FIXATE                   = 37085,
    SPELL_POSSESS                  = 37086,
    SPELL_ROAR_OF_TERROR           = 37087,
    SPELL_PRESENCE_OF_THE_WILD_GOD = 37088,
    SPELL_BLESSING_OF_THE_BEAR_GOD = 37089,
    SPELL_GAZE_INTO_THE_VOID       = 37090,
    SPELL_CORRUPTED_SWEEP          = 37091,

    NPC_WITHERMAW_CORRUPTER        = 29480,
    NPC_URSAN_HORROR               = 29481,
    NPC_NIGHTMARE_FIEND            = 29482,
    NPC_TOTEM_OF_CORRUPTION        = 29483,

    PHASE_CORRUPTED                = 0,
    PHASE_PRESENCE                 = 1,                     // all are held while the real Ursol speaks
    PHASE_HORRORS                  = 2,                     // blessed players against the nightmare
    PHASE_LAST                     = 3
};

// They stand beside him; he sleeps on until they are dead or somebody strikes him.
static Position const GUARDS[] =
{
    { -7552.0f, -3700.3f, 375.6f, 2.5f },
    { -7559.6f, -3693.7f, 375.6f, 5.5f }
};

struct boss_ursolAI : public timbermaw_bossAI
{
    explicit boss_ursolAI(Creature* creature) : timbermaw_bossAI(creature, TYPE_URSOL) { boss_ursolAI::Reset(); }

    uint32 m_phase, m_phaseTimer;
    uint32 m_thrash, m_rumble, m_fire, m_corrupter, m_pool, m_fiends, m_horror, m_roar;
    bool m_corrupterCalled;
    bool m_guarded;                                         // the two that corrupt him are there
    ObjectGuid m_guards[2];

    void Reset() override
    {
        SetCombatMovement(true);
        SetMeleeAttack(true);
        m_creature->RemoveAurasDueToSpell(SPELL_PRESENCE_OF_THE_WILD_GOD);
        m_phase = PHASE_CORRUPTED;
        m_phaseTimer = 0;
        m_thrash = 6000;
        m_rumble = 10000;
        m_fire = 24000;
        m_corrupter = 36000;
        m_corrupterCalled = false;
        m_guarded = false;
        m_pool = 57800;
        m_fiends = 0;
        m_horror = 2000;
        m_roar = 14000;
    }

    void SummonAttacker(uint32 entry, float minDistance, float maxDistance)
    {
        float x, y, z;
        m_creature->GetNearPoint(m_creature, x, y, z, 1.0f, frand(minDistance, maxDistance), frand(0.0f, 2 * M_PI_F));
        if (Creature* summon = m_creature->SummonCreature(entry, x, y, z, 0.0f, TEMPSUMMON_TIMED_OR_DEAD_DESPAWN, 300000))
            summon->SetInCombatWithZone();
    }

    // They come again after a failed fight.
    void CallGuards()
    {
        m_guarded = true;
        for (uint32 i = 0; i < 2; ++i)
            if (Creature* guard = m_creature->SummonCreature(NPC_WITHERMAW_CORRUPTER, GUARDS[i].x, GUARDS[i].y, GUARDS[i].z, GUARDS[i].o, TEMPSUMMON_DEAD_DESPAWN, 0))
                m_guards[i] = guard->GetObjectGuid();
    }

    bool IsGuarded() const
    {
        for (ObjectGuid const& guid : m_guards)
        {
            Creature* guard = m_creature->GetMap()->GetCreature(guid);
            if (guard && guard->IsAlive())
                return true;
        }
        return false;
    }

    void AttackedBy(Unit* attacker) override
    {
        m_creature->SetReactState(REACT_AGGRESSIVE);
        timbermaw_bossAI::AttackedBy(attacker);
    }

    void HoldBreath()
    {
        m_phase = PHASE_PRESENCE;
        m_phaseTimer = 30000;
        m_creature->InterruptNonMeleeSpells(true);
        DespawnSummons();
        SetCombatMovement(false);
        SetMeleeAttack(false);
        m_creature->StopMoving();
        m_creature->CastSpell(m_creature, SPELL_PRESENCE_OF_THE_WILD_GOD, true);
        for (Player* player : RandomPlayers(40))
            player->CastSpell(player, SPELL_PRESENCE_OF_THE_WILD_GOD, true);
    }

    void Bless()
    {
        m_phase = PHASE_HORRORS;
        m_phaseTimer = 98000;
        m_horror = 2000;
        for (Player* player : GetPlayers())
        {
            player->RemoveAurasDueToSpell(SPELL_PRESENCE_OF_THE_WILD_GOD);
            if (player->IsAlive())
                player->CastSpell(player, SPELL_BLESSING_OF_THE_BEAR_GOD, true);
        }
    }

    // The held ones cannot be attacked, so ask the map and not the threat list.
    std::vector<Player*> GetPlayers() const
    {
        std::vector<Player*> players;
        for (auto const& ref : m_creature->GetMap()->GetPlayers())
            if (Player* player = ref.getSource())
                players.push_back(player);
        return players;
    }

    void ReleasePlayers()
    {
        for (Player* player : GetPlayers())
            player->RemoveAurasDueToSpell(SPELL_PRESENCE_OF_THE_WILD_GOD);
    }

    void EnterEvadeMode() override
    {
        ReleasePlayers();
        timbermaw_bossAI::EnterEvadeMode();
    }

    void JustDied(Unit* killer) override
    {
        ReleasePlayers();
        timbermaw_bossAI::JustDied(killer);
    }

    void Resume()
    {
        m_phase = PHASE_LAST;
        m_creature->RemoveAurasDueToSpell(SPELL_PRESENCE_OF_THE_WILD_GOD);
        SetCombatMovement(true);
        SetMeleeAttack(true);
        if (Unit* victim = m_creature->GetVictim())
            m_creature->GetMotionMaster()->MoveChase(victim);
        m_thrash = 6000;
        m_rumble = 20000;
        m_fire = 12000;
        m_pool = 24000;
        m_fiends = 0;
        m_horror = 1000;
        m_roar = 14000;
    }

    void DamageTaken(Unit* /*dealer*/, uint32& damage) override
    {
        if (m_phase == PHASE_PRESENCE || m_phase == PHASE_HORRORS)
            damage = 0;
        // Nobody skips the talk with the real Ursol.
        else if (m_phase == PHASE_CORRUPTED && damage >= m_creature->GetHealth())
            damage = m_creature->GetHealth() - 1;
    }

    // While Ursol is held the fight goes on as long as somebody stands.
    bool IsAnybodyAlive() const
    {
        for (Player* player : GetPlayers())
            if (player->IsAlive() && !player->IsGameMaster() && player->IsWithinDist(m_creature, 150.0f))
                return true;
        return false;
    }

    void UpdateAI(uint32 const diff) override
    {
        if (m_phase == PHASE_PRESENCE || m_phase == PHASE_HORRORS)
        {
            if (!IsAnybodyAlive())
            {
                EnterEvadeMode();
                return;
            }
            bool const over = Ready(m_phaseTimer, diff);
            if (m_phase == PHASE_PRESENCE)
            {
                if (over)
                    Bless();
            }
            else if (over)
                Resume();
            else if (m_phaseTimer > 10000 && Ready(m_horror, diff))
            {
                // One every three seconds for a full raid.
                m_horror = 3000 / std::max(0.2f, m_creature->GetRaidHealthScale());
                SummonAttacker(NPC_URSAN_HORROR, 20.0f, 30.0f);
            }
            return;
        }

        if (!m_creature->IsInCombat() && !m_creature->IsInEvadeMode())
        {
            if (!m_guarded)
                CallGuards();
            m_creature->SetReactState(IsGuarded() ? REACT_PASSIVE : REACT_AGGRESSIVE);
        }

        if (!m_creature->SelectHostileTarget() || !m_creature->GetVictim())
            return;

        if (m_phase == PHASE_CORRUPTED)
        {
            if (m_creature->GetHealthPercent() <= 30.0f)
            {
                HoldBreath();
                return;
            }
            if (!m_corrupterCalled && Ready(m_corrupter, diff))
            {
                m_corrupterCalled = true;
                SummonAttacker(NPC_WITHERMAW_CORRUPTER, 25.0f, 30.0f);
            }
        }
        else
        {
            if (m_roar && Ready(m_roar, diff))
            {
                if (DoCastSpellIfCan(m_creature, SPELL_ROAR_OF_TERROR) == CAST_OK)
                    m_creature->MonsterTextEmote("Ursol bellows a mighty roar!", nullptr, true);
                else
                    m_roar = 1000;
            }
            // Two every ten seconds for a full raid.
            if (Ready(m_horror, diff))
            {
                m_horror = 10000;
                for (uint32 i = std::max<uint32>(1, std::ceil(2 * m_creature->GetRaidHealthScale())); i > 0; --i)
                    SummonAttacker(NPC_URSAN_HORROR, 20.0f, 30.0f);
            }
        }

        CastWhenReady(m_thrash, diff, m_creature, SPELL_BRUTALIZING_THRASH, 16000);
        if (CastWhenReady(m_rumble, diff, m_creature, SPELL_MIND_SHATTERING_RUMBLE, 34000))
            m_creature->MonsterTextEmote("Ursol bellows a tormented roar!", nullptr, true);
        CastWhenReady(m_fire, diff, m_creature->GetVictim(), SPELL_NIGHTMARE_FIRE, 24000);

        if (m_fiends && Ready(m_fiends, diff))
        {
            // One rises from every pool, and a pool stays for a minute.
            std::vector<DynamicObject*> pools;
            m_creature->GetDynObjects(SPELL_POOL_ON_THE_GROUND, EFFECT_INDEX_0, pools);
            for (DynamicObject const* pool : pools)
                if (Creature* fiend = m_creature->SummonCreature(NPC_NIGHTMARE_FIEND, pool->GetPositionX(), pool->GetPositionY(), pool->GetPositionZ(), 0.0f, TEMPSUMMON_TIMED_OR_DEAD_DESPAWN, 300000))
                    fiend->SetInCombatWithZone();
        }
        if (Ready(m_pool, diff))
        {
            for (Player* player : RandomPlayers(2))
                m_creature->CastSpell(player, SPELL_POOL_OF_NIGHTMARES, true);
            m_fiends = 3000;
            m_pool = 15000;
        }

        DoMeleeAttackIfReady();
    }
};

struct npc_withermaw_corrupterAI : public ScriptedAI
{
    explicit npc_withermaw_corrupterAI(Creature* creature) : ScriptedAI(creature) { npc_withermaw_corrupterAI::Reset(); }

    uint32 m_lightning, m_chain, m_totem, m_shock;

    void Reset() override
    {
        m_lightning = 600;
        m_chain = 13000;
        m_totem = 19000;
        m_shock = 23000;
    }

    void UpdateAI(uint32 const diff) override
    {
        if (!m_creature->SelectHostileTarget() || !m_creature->GetVictim())
            return;

        if (timbermaw_bossAI::Ready(m_totem, diff) && DoCastSpellIfCan(m_creature, SPELL_TOTEM_OF_CORRUPTION) == CAST_OK)
            m_totem = 20500;
        if (timbermaw_bossAI::Ready(m_shock, diff) && DoCastSpellIfCan(m_creature->GetVictim(), SPELL_ROTTEN_EARTH_SHOCK) == CAST_OK)
            m_shock = 24000;
        Unit* target = m_creature->SelectAttackingTarget(ATTACKING_TARGET_RANDOM, 0, SPELL_CHAIN_LIGHTNING, SELECT_FLAG_PLAYER);
        if (target && timbermaw_bossAI::Ready(m_chain, diff) && DoCastSpellIfCan(target, SPELL_CHAIN_LIGHTNING) == CAST_OK)
            m_chain = 15000;
        if (target && timbermaw_bossAI::Ready(m_lightning, diff) && DoCastSpellIfCan(target, SPELL_TWISTED_LIGHTNING) == CAST_OK)
            m_lightning = 3200;

        DoMeleeAttackIfReady();
    }
};

struct npc_totem_of_corruptionAI : public Scripted_NoMovementAI
{
    explicit npc_totem_of_corruptionAI(Creature* creature) : Scripted_NoMovementAI(creature) { npc_totem_of_corruptionAI::Reset(); }

    uint32 m_nova;

    void Reset() override { m_nova = 200; }
    void MoveInLineOfSight(Unit* /*who*/) override {}
    void AttackStart(Unit* /*who*/) override {}

    void UpdateAI(uint32 const diff) override
    {
        if (timbermaw_bossAI::Ready(m_nova, diff) && DoCastSpellIfCan(m_creature, SPELL_SHADOW_NOVA) == CAST_OK)
            m_nova = 3200;
    }
};

// Walks after one player and takes that player over when it gets there.
struct npc_nightmare_fiendAI : public ScriptedAI
{
    explicit npc_nightmare_fiendAI(Creature* creature) : ScriptedAI(creature) { npc_nightmare_fiendAI::Reset(); }

    ObjectGuid m_prey;
    uint32 m_reach;

    void Reset() override
    {
        m_prey.Clear();
        m_reach = 1000;
    }

    void MoveInLineOfSight(Unit* /*who*/) override {}

    void UpdateAI(uint32 const diff) override
    {
        Player* prey = m_creature->GetMap()->GetPlayer(m_prey);
        if (prey && prey->IsCharmed() && prey->GetCharmerGuid() == m_creature->GetObjectGuid())
            return;

        if (!prey || !prey->IsAlive() || prey->IsCharmed())
        {
            std::list<Player*> players;
            m_creature->GetAlivePlayerListInRange(m_creature, players, 60.0f);
            players.remove_if([this](Player* player) { return player->IsGameMaster() || player->IsCharmed() || !m_creature->IsValidAttackTarget(player); });
            if (players.empty())
                return;
            auto itr = players.begin();
            std::advance(itr, urand(0, players.size() - 1));
            prey = *itr;
            m_prey = prey->GetObjectGuid();
            m_reach = 1000;
            m_creature->CastSpell(prey, SPELL_FIXATE, true);
            AttackStart(prey);
            m_creature->GetMotionMaster()->MoveChase(prey);
        }

        if (timbermaw_bossAI::Ready(m_reach, diff) && m_creature->CanReachWithMeleeAutoAttack(prey) && timbermaw_bossAI::CanBeCharmed(m_creature, prey))
        {
            prey->RemoveAurasByCasterSpell(SPELL_FIXATE, m_creature->GetObjectGuid());
            m_creature->CastSpell(prey, SPELL_POSSESS, true);
            m_reach = 5000;
        }
    }
};

struct npc_ursan_horrorAI : public ScriptedAI
{
    explicit npc_ursan_horrorAI(Creature* creature) : ScriptedAI(creature) { npc_ursan_horrorAI::Reset(); }

    uint32 m_sweep, m_gaze;

    void Reset() override
    {
        m_sweep = urand(4000, 7000);
        m_gaze = urand(6000, 12000);
    }

    void UpdateAI(uint32 const diff) override
    {
        if (!m_creature->SelectHostileTarget() || !m_creature->GetVictim())
            return;

        if (timbermaw_bossAI::Ready(m_sweep, diff) && DoCastSpellIfCan(m_creature->GetVictim(), SPELL_CORRUPTED_SWEEP) == CAST_OK)
            m_sweep = urand(7000, 10000);
        if (timbermaw_bossAI::Ready(m_gaze, diff))
        {
            if (Unit* target = m_creature->SelectAttackingTarget(ATTACKING_TARGET_RANDOM, 0, SPELL_GAZE_INTO_THE_VOID, SELECT_FLAG_PLAYER | SELECT_FLAG_POWER_MANA))
                DoCastSpellIfCan(target, SPELL_GAZE_INTO_THE_VOID);
            m_gaze = urand(10000, 15000);
        }

        DoMeleeAttackIfReady();
    }
};

void AddSC_boss_ursol()
{
    RegisterTimbermawAI<boss_ursolAI>("boss_ursol");
    RegisterTimbermawAI<npc_withermaw_corrupterAI>("npc_withermaw_corrupter");
    RegisterTimbermawAI<npc_totem_of_corruptionAI>("npc_totem_of_corruption");
    RegisterTimbermawAI<npc_nightmare_fiendAI>("npc_nightmare_fiend");
    RegisterTimbermawAI<npc_ursan_horrorAI>("npc_ursan_horror");
}
