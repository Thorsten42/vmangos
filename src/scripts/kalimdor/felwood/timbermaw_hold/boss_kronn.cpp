#include "scriptPCH.h"
#include "timbermaw_hold.h"

enum
{
    SPELL_PHASEBOUND            = 34766,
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
    SPELL_EMERALD_DREAM_WELCOME = 58117,                    // of the Slumberweave Cloak

    NPC_DREADFUL_MIASMA         = 57646,
    NPC_INVADING_MIASMA         = 57647,
    NPC_XAVIAN_IMAGE            = 57648,
    NPC_XAVIAN_FORM             = 57649,
    NPC_DREAMFORM               = 60699,

    GO_DIMENSIONAL_PORTAL       = 210287,
    MAX_PORTALS                 = 6,                        // estimated, as is their distance
    MAX_BOT_COMPANIONS          = 4,

    DREAMFORM_START_PERCENT     = 35,                       // from the healing it took; after a failed return estimated
    REFORMED_PERCENT            = 30                        // estimated
};

static bool IsInDream(WorldObject const* object) { return object->GetWorldMask() == WORLD_SCRIPTED; }

/* Half of the raid fights Kronn, the other half goes through the portals into the Grotto of
 * Dreams: the same room, but another world with his Dreamform in it. The dream wears down
 * everybody but druids. The Miasma that is left alone there for a minute comes out stronger.
 *
 * His body falls, but it reforms within ten seconds unless his Dreamform returns to it in that
 * time. The Dreamform starts its own ten second cast when it has been healed to full health. */
struct boss_kronnAI : public timbermaw_bossAI
{
    explicit boss_kronnAI(Creature* creature) : timbermaw_bossAI(creature, TYPE_KRONN) { boss_kronnAI::Reset(); }

    bool m_fallen = false;
    uint32 m_reform, m_dreamform, m_return;
    uint32 m_burst, m_thorns, m_intruder, m_nightmare, m_dreadful, m_image, m_form;
    ObjectGuid m_dreamformGuid;
    std::vector<ObjectGuid> m_portals;
    std::vector<std::pair<ObjectGuid, uint32>> m_miasmas;   // in the dream, and the time until they come out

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
        m_image = 17000;
        m_form = 55000;
        m_dreamformGuid.Clear();
        CloseDream();
    }

    void EnterEvadeMode() override
    {
        CloseDream();
        timbermaw_bossAI::EnterEvadeMode();
    }

    void JustDied(Unit* killer) override
    {
        CloseDream();
        timbermaw_bossAI::JustDied(killer);
    }

    std::vector<Player*> GetDreamers() const
    {
        std::vector<Player*> players;
        if (m_creature->IsInWorld())
            for (auto const& ref : m_creature->GetMap()->GetPlayers())
                if (Player* player = ref.getSource())
                    if (IsInDream(player))
                        players.push_back(player);
        return players;
    }

    void OpenPortals()
    {
        Position const& home = m_creature->GetHomePosition();
        // Both worlds see the portals.
        uint32 const mask = m_creature->GetWorldMask();
        m_creature->SetWorldMask(mask | WORLD_SCRIPTED);
        for (uint32 i = 0; i < MAX_PORTALS; ++i)
        {
            float const angle = home.o + (i + 0.5f) * 2 * M_PI_F / MAX_PORTALS;
            float x = home.x, y = home.y, z = home.z;
            m_creature->GetNearPointAroundPosition(m_creature, x, y, z, 1.0f, 20.0f, angle);
            if (GameObject* portal = m_creature->SummonGameObject(GO_DIMENSIONAL_PORTAL, x, y, z, angle, 0.0f, 0.0f, 0.0f, 0.0f, HOUR, false))
                m_portals.push_back(portal->GetObjectGuid());
        }
        m_creature->SetWorldMask(mask);
    }

    void CloseDream()
    {
        for (Player* player : GetDreamers())
        {
            player->SetWorldMask(WORLD_DEFAULT_CHAR);
            player->RemoveAurasDueToSpell(SPELL_INTRUDER_OF_THE_DREAM);
        }
        for (ObjectGuid const& guid : m_portals)
            if (GameObject* portal = m_creature->GetMap()->GetGameObject(guid))
                portal->AddObjectToRemoveList();
        m_portals.clear();
        m_miasmas.clear();
    }

    Creature* SummonInDream(uint32 entry, float distance, float angle, TempSummonType type, uint32 lifetime)
    {
        Position const& home = m_creature->GetHomePosition();
        float x = home.x, y = home.y, z = home.z;
        m_creature->GetNearPointAroundPosition(m_creature, x, y, z, 1.0f, distance, angle);
        uint32 const mask = m_creature->GetWorldMask();
        m_creature->SetWorldMask(WORLD_SCRIPTED);
        Creature* summon = m_creature->SummonCreature(entry, x, y, z, 0.0f, type, lifetime);
        m_creature->SetWorldMask(mask);
        return summon;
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
        CloseDream();
        m_creature->MonsterYell("The Nightmare has ended!");
        m_creature->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE);
        m_creature->SetStandState(UNIT_STAND_STATE_STAND);  // or the corpse goes on kneeling
        Unit* killer = m_creature->GetVictim();
        if (!killer)
            killer = RandomPlayer();
        (killer ? killer : m_creature)->DealDamage(m_creature, m_creature->GetHealth(), nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
        m_ending = false;
    }

    // What the dreamers leave alive for a minute finds its way out.
    void UpdateMiasmas(uint32 const diff)
    {
        for (auto itr = m_miasmas.begin(); itr != m_miasmas.end();)
        {
            Creature* miasma = m_creature->GetMap()->GetCreature(itr->first);
            bool const alive = miasma && miasma->IsAlive();
            if (alive && !Ready(itr->second, diff))
            {
                ++itr;
                continue;
            }
            itr = m_miasmas.erase(itr);
            if (alive)
            {
                float x, y, z;
                miasma->GetPosition(x, y, z);
                miasma->DespawnOrUnsummon();
                m_creature->SummonCreature(NPC_INVADING_MIASMA, x, y, z, 0.0f, TEMPSUMMON_TIMED_OR_DEAD_DESPAWN, 60000);
            }
        }
    }

    // Every ten seconds the dream turns on its guests; druids are at home there.
    void PunishIntruders()
    {
        std::vector<Player*> const dreamers = GetDreamers();
        bool led = false;
        for (Player* player : dreamers)
            led |= player->IsAlive() && IsRealPlayer(player);
        for (Player* player : dreamers)
        {
            if (!led)
                player->SetWorldMask(WORLD_DEFAULT_CHAR);   // bots do not find the way back alone
            else if (player->IsAlive() && !player->IsGameMaster() && player->GetClass() != CLASS_DRUID && !player->HasAura(SPELL_EMERALD_DREAM_WELCOME))
                player->CastSpell(player, SPELL_INTRUDER_OF_THE_DREAM, true, nullptr, nullptr, m_creature->GetObjectGuid());
        }
    }

    void UpdateDreamform(uint32 const diff)
    {
        if (m_dreamform)
        {
            if (Ready(m_dreamform, diff))
            {
                if (Creature* dream = SummonInDream(NPC_DREAMFORM, 0.0f, 0.0f, TEMPSUMMON_MANUAL_DESPAWN, 0))
                {
                    if (m_portals.empty())
                    {
                        OpenPortals();
                        m_creature->MonsterYell("You will not awaken him.");
                    }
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
                dream->MonsterYell("I can feel it... my strength... returning...");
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
        UpdateMiasmas(diff);
        if (Ready(m_intruder, diff))
        {
            PunishIntruders();
            m_intruder = 10000;
        }

        if (m_fallen)
        {
            if (Ready(m_reform, diff))
            {
                // A Dreamform that is on its way in time still gets there.
                if (m_return)
                    return;
                Rise();
                m_creature->SetHealthPercent(REFORMED_PERCENT);
                m_creature->MonsterYell("The Nightmare conquers all!");
                if (Unit* victim = m_creature->GetVictim())
                    m_creature->GetMotionMaster()->MoveChase(victim);
            }
            return;
        }

        CastWhenReady(m_burst, diff, m_creature, SPELL_NIGHTMARE_BURST, 30000);
        CastWhenReady(m_thorns, diff, m_creature->GetVictim(), SPELL_THORN_BURST, 12000);
        CastWhenReady(m_nightmare, diff, RandomPlayer(SELECT_FLAG_NOT_IN_MELEE_RANGE), SPELL_LUCID_NIGHTMARE, 20000);
        if (Ready(m_dreadful, diff))
        {
            float const start = frand(0.0f, 2 * M_PI_F);
            for (uint32 i = 0; i < 4; ++i)
                if (Creature* miasma = SummonInDream(NPC_DREADFUL_MIASMA, 3.0f, start + i * M_PI_F / 2, TEMPSUMMON_TIMED_OR_DEAD_DESPAWN, 70000))
                    m_miasmas.emplace_back(miasma->GetObjectGuid(), 60000);
            m_dreadful = 16000;
        }
        if (Ready(m_image, diff))
        {
            SummonInDream(NPC_XAVIAN_IMAGE, 6.0f, frand(0.0f, 2 * M_PI_F), TEMPSUMMON_DEAD_DESPAWN, 0);
            m_image = 35000;
        }
        if (Ready(m_form, diff))
        {
            float x, y, z;
            m_creature->GetNearPoint(m_creature, x, y, z, 1.0f, 12.0f, frand(0.0f, 2 * M_PI_F));
            m_creature->SummonCreature(NPC_XAVIAN_FORM, x, y, z, 0.0f, TEMPSUMMON_TIMED_OR_DEAD_DESPAWN, 60000);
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

// Rises around the Dreamform, chokes it for about eleven seconds and drifts away.
struct npc_dreadful_miasmaAI : public ScriptedAI
{
    explicit npc_dreadful_miasmaAI(Creature* creature) : ScriptedAI(creature) { npc_dreadful_miasmaAI::Reset(); }

    bool m_started = false;

    void Reset() override { SetMeleeAttack(false); }
    void EnterEvadeMode() override {}
    void MoveInLineOfSight(Unit* /*who*/) override {}
    void AttackStart(Unit* /*who*/) override {}

    void UpdateAI(uint32 const /*diff*/) override
    {
        if (m_started)
            return;
        m_started = true;
        DoCastSpellIfCan(m_creature, SPELL_MIASMA, CF_TRIGGERED);

        float angle = frand(0.0f, 2 * M_PI_F);
        if (Creature* dream = m_creature->FindNearestCreature(NPC_DREAMFORM, 20.0f))
            angle = dream->GetAngle(m_creature);
        float x, y, z;
        m_creature->GetNearPoint(m_creature, x, y, z, 1.0f, 20.0f, angle);
        m_creature->GetMotionMaster()->MovePoint(0, x, y, z, MOVE_PATHFINDING | MOVE_WALK_MODE, 0.7f);
    }
};

struct npc_invading_miasmaAI : public ScriptedAI
{
    explicit npc_invading_miasmaAI(Creature* creature) : ScriptedAI(creature) { npc_invading_miasmaAI::Reset(); }

    bool m_started = false;
    uint32 m_strike;

    void Reset() override { m_strike = 2000; }

    void UpdateAI(uint32 const diff) override
    {
        if (!m_started)
        {
            m_started = true;
            m_creature->SetInCombatWithZone();
        }

        if (!m_creature->SelectHostileTarget() || !m_creature->GetVictim())
            return;

        if (timbermaw_bossAI::Ready(m_strike, diff))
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

    uint32 m_strike, m_sacrifice, m_search = 0;

    void Reset() override
    {
        m_strike = 2500;
        m_sacrifice = 9500;
    }

    void UpdateAI(uint32 const diff) override
    {
        // The dream may be empty when the Image comes, so it goes on looking for somebody.
        if (!m_creature->IsInCombat() && timbermaw_bossAI::Ready(m_search, diff))
        {
            m_search = 1000;
            if (Player* player = m_creature->FindNearestHostilePlayer(60.0f))
                AttackStart(player);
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

// 210287 - Dimensional Portal: into the dream and back, once in thirty seconds
static bool GOHello_dimensional_portal(Player* player, GameObject* /*portal*/)
{
    if (!player->IsAlive() || player->HasAura(SPELL_PHASEBOUND))
        return true;

    uint32 const mask = IsInDream(player) ? uint32(WORLD_DEFAULT_CHAR) : uint32(WORLD_SCRIPTED);
    // Bots cannot take a portal themselves: the four nearest go with their player (our own rule),
    // but not the one who holds Kronn.
    std::vector<Player*> companions;
    if (Group* group = IsRealPlayer(player) ? player->GetGroup() : nullptr)
        for (GroupReference* ref = group->GetFirstMember(); ref; ref = ref->next())
            if (Player* bot = ref->getSource())
                if (!IsRealPlayer(bot) && bot->IsAlive() && bot->IsWithinDistInMap(player, 60.0f))
                {
                    ScriptedInstance* instance = static_cast<ScriptedInstance*>(player->GetInstanceData());
                    Creature* kronn = instance ? instance->GetSingleCreatureFromStorage(NPC_KRONN) : nullptr;
                    if (!kronn || kronn->GetVictim() != bot)
                        companions.push_back(bot);
                }
    std::sort(companions.begin(), companions.end(), [player](Player* a, Player* b) { return player->GetDistance(a) < player->GetDistance(b); });
    if (companions.size() > MAX_BOT_COMPANIONS)
        companions.resize(MAX_BOT_COMPANIONS);

    companions.push_back(player);
    for (Player* traveller : companions)
    {
        traveller->InterruptNonMeleeSpells(false);
        traveller->AttackStop();
        traveller->SetWorldMask(mask);
        traveller->CastSpell(traveller, SPELL_PHASEBOUND, true);
    }
    return true;
}

void AddSC_boss_kronn()
{
    RegisterTimbermawAI<boss_kronnAI>("boss_kronn");
    RegisterTimbermawAI<npc_dreamform_of_kronnAI>("npc_dreamform_of_kronn");
    RegisterTimbermawAI<npc_dreadful_miasmaAI>("npc_dreadful_miasma");
    RegisterTimbermawAI<npc_invading_miasmaAI>("npc_invading_miasma");
    RegisterTimbermawAI<npc_xavian_formAI>("npc_xavian_form");
    RegisterTimbermawSpell<spell_ultimate_sacrifice>("spell_ultimate_sacrifice");

    Script* script = new Script;
    script->Name = "go_dimensional_portal";
    script->pGOHello = &GOHello_dimensional_portal;
    script->RegisterSelf();
}
