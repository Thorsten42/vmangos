#include "scriptPCH.h"
#include "timbermaw_hold.h"

enum
{
    SPELL_SPIRAL_OF_HELLFIRE        = 36759,
    SPELL_SPIRAL_OF_HELLFIRE_DAMAGE = 36761,
    SPELL_NIGHTMARE_MIASMA          = 36763,
    SPELL_FLAMES_OF_PURGATION       = 36825,
    SPELL_FLAMES_OF_PURGATION_FEAR  = 36826,
    SPELL_ALLURING_POWER            = 36827,
    SPELL_TEARING_DARKNESS          = 36830,
    SPELL_ENERGY_EXPULSION          = 36831,
    SPELL_NIGHTMARISH_ABSORPTION    = 36832,
    SPELL_SATYR_CURSE               = 36833,
    SPELL_DIRK_WARNING              = 36834,
    SPELL_DIRK_STRIKE               = 36835,
    SPELL_DIRK_VISUAL               = 36836,
    SPELL_DIRK_DAMAGE               = 36837,
    SPELL_TAINTED_BLADE             = 36839,
    SPELL_NIGHTMARE_BURST           = 36840,

    NPC_FOULHEART_MANIPULATOR       = 60684,

    SPELL_DISARM                    = 676,
    SPELL_INTERCEPT                 = 20617,

    PHASE_HERALD                    = 0,
    PHASE_DIRKS                     = 1,
    PHASE_VULNERABLE                = 2,

    DIRK_POINTS                     = 15,
    DIRK_DIRECTIONS                 = 24,
    MAX_MANIPULATORS                = 6
};

// Where he stands while he throws the dirks.
static Position const DIRK_CENTER = { -7564.3f, -3707.0f, 375.6f, 3.75f };

// In a ring around the clearing.
static Position const MANIPULATORS[MAX_MANIPULATORS] =
{
    { -7498.3f, -3678.0f, 376.3f, 3.56f },
    { -7550.7f, -3652.4f, 377.3f, 4.47f },
    { -7592.2f, -3672.1f, 378.3f, 5.38f },
    { -7608.5f, -3711.5f, 376.5f, 0.10f },
    { -7558.6f, -3754.9f, 375.7f, 1.69f },
    { -7515.3f, -3717.4f, 376.5f, 2.93f }
};

struct boss_perotharnAI : public timbermaw_bossAI
{
    explicit boss_perotharnAI(Creature* creature) : timbermaw_bossAI(creature, TYPE_PEROTHARN) { boss_perotharnAI::Reset(); }

    uint32 m_phase;
    uint32 m_spiral, m_spiralTick, m_flames, m_miasma, m_burst, m_dirk, m_pause, m_hiredDisarm = 4000, m_hiredLeap = 0;
    bool m_dirkThrown;
    float m_dirkX, m_dirkY, m_dirkZ, m_dirkAngle;
    ObjectGuid m_spiralTarget;

    void Reset() override
    {
        SetCombatMovement(true);
        SetMeleeAttack(true);
        m_creature->RemoveAurasDueToSpell(SPELL_NIGHTMARISH_ABSORPTION);
        m_creature->RemoveAurasDueToSpell(SPELL_TAINTED_BLADE);
        m_phase = PHASE_HERALD;
        m_spiral = 5000;
        m_spiralTick = 2000;
        m_flames = 8000;
        m_miasma = 30000;
        m_burst = 38000;
        m_dirk = 0;
        m_pause = 0;
        m_dirkThrown = false;
        m_dirkX = m_dirkY = m_dirkZ = m_dirkAngle = 0.0f;
        m_spiralTarget.Clear();
    }

    void EnterEvadeMode() override
    {
        // The torch calls him again.
        timbermaw_bossAI::EnterEvadeMode();
        m_creature->DespawnOrUnsummon(5000);
    }

    void JustSummoned(Creature* summon) override
    {
        timbermaw_bossAI::JustSummoned(summon);
        summon->SetInCombatWithZone();
    }

    void SummonManipulators()
    {
        // Six for a full raid.
        uint32 const count = std::min<uint32>(MAX_MANIPULATORS, std::max<uint32>(2, std::ceil(MAX_MANIPULATORS * m_creature->GetRaidHealthScale())));
        uint32 const start = urand(0, MAX_MANIPULATORS - 1);
        for (uint32 i = 0; i < count; ++i)
        {
            Position const& spot = MANIPULATORS[(start + i * MAX_MANIPULATORS / count) % MAX_MANIPULATORS];
            m_creature->SummonCreature(NPC_FOULHEART_MANIPULATOR, spot.x, spot.y, spot.z, spot.o, TEMPSUMMON_TIMED_OR_CORPSE_DESPAWN, 180000);
        }
    }

    // Whoever stands beside the carrier burns.
    void UpdateSpiral(uint32 const diff)
    {
        if (!Ready(m_spiralTick, diff))
            return;
        m_spiralTick = 2000;
        Player* carrier = m_creature->GetMap()->GetPlayer(m_spiralTarget);
        if (!carrier || !carrier->HasAura(SPELL_SPIRAL_OF_HELLFIRE))
            return;
        std::list<Player*> players;
        carrier->GetAlivePlayerListInRange(carrier, players, 5.0f);
        for (Player* player : players)
            if (player != carrier)
                m_creature->CastSpell(player, SPELL_SPIRAL_OF_HELLFIRE_DAMAGE, true);
    }

    void BeginDirks()
    {
        m_phase = PHASE_DIRKS;
        m_dirk = 2000;
        m_dirkThrown = false;
        m_hiredDisarm = 4000;
        m_creature->InterruptNonMeleeSpells(true);
        SetCombatMovement(false);
        SetMeleeAttack(false);
        m_creature->StopMoving();
        m_creature->NearTeleportTo(DIRK_CENTER.x, DIRK_CENTER.y, DIRK_CENTER.z, m_creature->GetOrientation());
        m_creature->CastSpell(m_creature, SPELL_NIGHTMARISH_ABSORPTION, true);
    }

    void CastAlongDirk(uint32 spell)
    {
        for (uint32 i = 1; i <= DIRK_POINTS; ++i)
        {
            float const x = m_dirkX + i * 3.0f * std::cos(m_dirkAngle);
            float const y = m_dirkY + i * 3.0f * std::sin(m_dirkAngle);
            float z = m_dirkZ;
            m_creature->UpdateGroundPositionZ(x, y, z);
            m_creature->CastSpell(x, y, z, spell, true);
        }
    }

    // A line is marked on the ground; two seconds later the dirk flies along it.
    void UpdateDirks(uint32 const diff)
    {
        if (!Ready(m_dirk, diff))
            return;

        if (!m_dirkThrown)
        {
            // One of 24 directions, wherever the players are.
            m_dirkX = DIRK_CENTER.x;
            m_dirkY = DIRK_CENTER.y;
            m_dirkZ = DIRK_CENTER.z;
            m_dirkAngle = urand(0, DIRK_DIRECTIONS - 1) * 2 * M_PI_F / DIRK_DIRECTIONS;
            m_creature->SetFacingTo(m_dirkAngle);
            CastAlongDirk(SPELL_DIRK_WARNING);
            m_dirkThrown = true;
            m_dirk = 2000;
            return;
        }

        m_dirkThrown = false;
        m_dirk = 500;
        CastAlongDirk(SPELL_DIRK_STRIKE);
        for (Player* player : RandomPlayers(40))
        {
            float const dx = player->GetPositionX() - m_dirkX;
            float const dy = player->GetPositionY() - m_dirkY;
            float const along = dx * std::cos(m_dirkAngle) + dy * std::sin(m_dirkAngle);
            float const beside = std::abs(dy * std::cos(m_dirkAngle) - dx * std::sin(m_dirkAngle));
            if (along >= 0.0f && along <= DIRK_POINTS * 3.0f + 2.0f && beside <= 2.5f)
            {
                m_creature->SendSpellGo(player, SPELL_DIRK_VISUAL);
                if (CanBeCharmed(m_creature, player))
                {
                    // The spell has ten seconds, in the fight it lasts until the next dirk.
                    m_creature->CastSpell(player, SPELL_SATYR_CURSE, true);
                    player->RefreshAura(SPELL_SATYR_CURSE, 2500);
                }
            }
        }
        m_creature->CastSpell(m_creature, SPELL_DIRK_DAMAGE, true);
    }

    // Hired warriors do not know this trick by themselves. Without a real warrior in the raid one of
    // them disarms him, a few seconds after the shield is broken (our own rule).
    void UpdateHiredDisarm(uint32 const diff)
    {
        if (m_creature->HasAura(SPELL_NIGHTMARISH_ABSORPTION))
        {
            m_hiredDisarm = 4000;
            return;
        }
        Ready(m_hiredLeap, diff);
        if (!Ready(m_hiredDisarm, diff))
            return;

        Player* hired = nullptr;
        for (Player* player : RandomPlayers(40))
        {
            if (player->GetClass() != CLASS_WARRIOR || player->IsCharmed())
                continue;
            if (IsRealPlayer(player))
                return;
            if (!hired || player->GetDistance(m_creature) < hired->GetDistance(m_creature))
                hired = player;
        }
        if (!hired)
            return;
        if (hired->CanReachWithMeleeAutoAttack(m_creature))
        {
            hired->CastSpell(m_creature, SPELL_DISARM, true);
            m_hiredDisarm = 1500;
        }
        // His own movement leads him away again, so he strikes as soon as he lands.
        else if (!m_hiredLeap)
        {
            m_hiredLeap = 4000;
            if (hired->CastSpell(m_creature, SPELL_INTERCEPT, true) != SPELL_CAST_OK)
                hired->GetMotionMaster()->MoveChase(m_creature);
        }
    }

    // His shield keeps the dirk in his hand. Once it is broken, a disarm ends his throwing.
    void SpellHit(SpellCaster* /*caster*/, SpellEntry const* spell) override
    {
        if (m_phase == PHASE_DIRKS && !m_creature->HasAura(SPELL_NIGHTMARISH_ABSORPTION) && spell->HasAura(SPELL_AURA_MOD_DISARM))
            BecomeVulnerable();
    }

    void BecomeVulnerable()
    {
        m_phase = PHASE_VULNERABLE;
        m_creature->MonsterTextEmote("Peroth'arn becomes vulnerable!", nullptr, true);
        m_creature->CastSpell(m_creature, SPELL_TAINTED_BLADE, true);
        SetCombatMovement(true);
        SetMeleeAttack(true);
        if (Unit* victim = m_creature->GetVictim())
            m_creature->GetMotionMaster()->MoveChase(victim);
        // The other timers go on where the dirks stopped them.
        m_pause = 8000;
        m_burst = 33300;
    }

    void UpdateAI(uint32 const diff) override
    {
        if (!m_creature->SelectHostileTarget() || !m_creature->GetVictim())
            return;

        UpdateSpiral(diff);

        // The last line is still struck after the disarm.
        if (m_phase == PHASE_DIRKS || m_dirkThrown)
            UpdateDirks(diff);
        if (m_phase == PHASE_DIRKS)
            UpdateHiredDisarm(diff);
        if (m_phase == PHASE_DIRKS)
            return;
        if (m_pause)
        {
            Ready(m_pause, diff);
            DoMeleeAttackIfReady();
            return;
        }
        if (m_phase == PHASE_HERALD && m_creature->GetHealthPercent() <= 50.0f)
        {
            BeginDirks();
            return;
        }

        if (m_phase == PHASE_VULNERABLE)
            CastWhenReady(m_burst, diff, m_creature, SPELL_NIGHTMARE_BURST, 30000);

        if (CastWhenReady(m_miasma, diff, m_creature, SPELL_NIGHTMARE_MIASMA, 50000))
            SummonManipulators();

        if (Ready(m_spiral, diff))
            if (Unit* target = RandomPlayer())
            {
                m_creature->CastSpell(target, SPELL_SPIRAL_OF_HELLFIRE, true);
                m_spiralTarget = target->GetObjectGuid();
                m_spiral = 15000;
            }
        if (Ready(m_flames, diff))
        {
            for (Player* player : RandomPlayers(4))
                m_creature->CastSpell(player, SPELL_FLAMES_OF_PURGATION, true);
            m_creature->MonsterTextEmote("Peroth'arn casts Flames of Purgation!", nullptr, true);
            m_flames = 27000;
        }

        DoMeleeAttackIfReady();
    }
};

struct npc_foulheart_manipulatorAI : public ScriptedAI
{
    explicit npc_foulheart_manipulatorAI(Creature* creature) : ScriptedAI(creature) { npc_foulheart_manipulatorAI::Reset(); }

    uint32 m_bolt, m_charm;

    void Reset() override
    {
        SetCombatMovement(false);
        m_bolt = 200;
        m_charm = urand(6000, 16000);
    }

    void JustDied(Unit* /*killer*/) override
    {
        m_creature->CastSpell(m_creature, SPELL_ENERGY_EXPULSION, true);
    }

    void UpdateAI(uint32 const diff) override
    {
        if (!m_creature->SelectHostileTarget() || !m_creature->GetVictim())
            return;

        if (timbermaw_bossAI::Ready(m_charm, diff))
        {
            Unit* target = m_creature->SelectAttackingTarget(ATTACKING_TARGET_RANDOM, 1, SPELL_ALLURING_POWER, SELECT_FLAG_PLAYER);
            if (target && timbermaw_bossAI::CanBeCharmed(m_creature, target->ToPlayer()) && DoCastSpellIfCan(target, SPELL_ALLURING_POWER) == CAST_OK)
                m_charm = 20000;
        }
        if (timbermaw_bossAI::Ready(m_bolt, diff))
            if (Unit* target = m_creature->SelectAttackingTarget(ATTACKING_TARGET_RANDOM, 0, SPELL_TEARING_DARKNESS, SELECT_FLAG_PLAYER))
                if (DoCastSpellIfCan(target, SPELL_TEARING_DARKNESS) == CAST_OK)
                    m_bolt = 2000;
    }
};

// 36825 - Flames of Purgation: who still burns at the end runs in fear
struct spell_flames_of_purgation : public AuraScript
{
    void OnAfterApply(Aura* aura, bool apply) override
    {
        if (apply || aura->GetEffIndex() != EFFECT_INDEX_0 || aura->GetRemoveMode() != AURA_REMOVE_BY_EXPIRE)
            return;
        Unit* caster = aura->GetCaster();
        if (caster && caster->IsAlive() && aura->GetTarget()->IsAlive())
            caster->CastSpell(aura->GetTarget(), SPELL_FLAMES_OF_PURGATION_FEAR, true);
    }
};

void AddSC_boss_perotharn()
{
    RegisterTimbermawAI<boss_perotharnAI>("boss_perotharn");
    RegisterTimbermawAI<npc_foulheart_manipulatorAI>("npc_foulheart_manipulator");
    RegisterTimbermawAura<spell_flames_of_purgation>("spell_flames_of_purgation");
}
