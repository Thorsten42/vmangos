#include "scriptPCH.h"
#include "upper_karazhan_halls.h"

enum
{
    SPELL_ENERGY_EMISSION  = 42022,
    SPELL_GENERATE_ENERGY  = 42021,
    SPELL_SPLINTERED_EXILE = 51285,
    SPELL_CRUSHED_ARMOR    = 51288,
    SPELL_THROW_BOULDER    = 51289,
    SPELL_EARTHQUAKE       = 51291,
    SPELL_CREATE_EXILE     = 51293,
    SPELL_SPLINTERED_ARMOR = 51294,
    SPELL_FRAGMENTAL_CLEAVE = 51295,
    SPELL_THROW_ROCK       = 51296,
    SPELL_BURNING_FLESH    = 51297,
    SPELL_IGNITE_ROCK      = 51298,
    SPELL_REFORM           = 51299,
    SPELL_IGNITE_EARTH     = 52040,
    SPELL_ERUPTION         = 52041,
    SPELL_DIRT_MOUND       = 26092,
    SPELL_CRASH_LANDING    = 50103,

    NPC_FELHEART           = 59901,
    NPC_DIRT_MOUND         = 59956,
    NPC_FRAGMENT           = 59957,

    MAX_FRAGMENTS          = 3,
    DIRT_MOUND_LIFETIME    = 15000,
    REFORMED_PERCENT       = 50,                            // estimated
    EVENT_REFORMED         = 1
};

/* Rupturan the Broken. He starts with four Crumbling Exiles. When he breaks, three fragments and
 * the Felheart take his place. The Felheart fills with mana and burns the raid when it is full.
 * A fragment that sees another one die begins to Reform: the others have to fall before it is done. */
struct boss_rupturanAI : public upper_karazhan_bossAI
{
    explicit boss_rupturanAI(Creature* creature) : upper_karazhan_bossAI(creature) { boss_rupturanAI::Reset(); }

    bool m_broken = false;
    bool m_ending = false;
    uint32 m_armor, m_ignite, m_boulder, m_earthquake, m_mound, m_felheart;

    void Reset() override
    {
        Appear();
        m_armor = 8000;
        m_ignite = urand(14000, 15000);
        m_boulder = urand(17000, 18000);
        m_earthquake = urand(35000, 42000);
        m_mound = 13000;
        m_felheart = 0;
    }

    void Appear()
    {
        if (!m_broken)
            return;
        m_broken = false;
        m_creature->SetVisibility(VISIBILITY_ON);
        m_creature->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE);
        SetCombatMovement(true);
        SetMeleeAttack(true);
    }

    void EnterEvadeMode() override
    {
        // The exiles belong to the fight.
        upper_karazhan_bossAI::EnterEvadeMode();
        std::list<Creature*> exiles;
        m_creature->GetCreatureListWithEntryInGrid(exiles, NPC_CRUMBLING_EXILE, 200.0f);
        for (Creature* exile : exiles)
            if (!exile->IsAlive())
                exile->Respawn();
    }

    void Aggro(Unit* who) override
    {
        upper_karazhan_bossAI::Aggro(who);
        std::list<Creature*> exiles;
        m_creature->GetCreatureListWithEntryInGrid(exiles, NPC_CRUMBLING_EXILE, 60.0f);
        for (Creature* exile : exiles)
            if (exile->IsAlive() && !exile->IsInCombat())
                exile->AI()->AttackStart(who);
    }

    void Break()
    {
        m_broken = true;
        m_creature->MonsterYell("Let the cracks of this world destroy you!");
        m_creature->InterruptNonMeleeSpells(true);
        m_creature->RemoveAurasDueToSpell(SPELL_EARTHQUAKE);
        m_creature->SetHealth(1);
        SetCombatMovement(false);
        SetMeleeAttack(false);
        m_creature->StopMoving();
        m_creature->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE);
        m_creature->SetVisibility(VISIBILITY_OFF);
        for (uint32 i = 0; i < MAX_FRAGMENTS; ++i)
        {
            float x, y, z;
            m_creature->GetNearPoint(m_creature, x, y, z, 1.0f, 3.0f, i * 2 * M_PI_F / MAX_FRAGMENTS);
            if (Creature* fragment = m_creature->SummonCreature(NPC_FRAGMENT, x, y, z, m_creature->GetOrientation(), TEMPSUMMON_CORPSE_TIMED_DESPAWN, 10000))
                fragment->SetInCombatWithZone();
        }
        m_felheart = 1800;
    }

    void DamageTaken(Unit* /*dealer*/, uint32& damage) override
    {
        if (m_ending)
            return;
        if (m_broken)
            damage = 0;
        else if (damage >= m_creature->GetHealth())
        {
            damage = 0;
            Break();
        }
    }

    std::vector<Creature*> GetFragments() const
    {
        std::vector<Creature*> fragments;
        for (ObjectGuid const& guid : m_summons)
            if (Creature* summon = m_creature->GetMap()->GetCreature(guid))
                if (summon->GetEntry() == NPC_FRAGMENT && summon->IsAlive())
                    fragments.push_back(summon);
        return fragments;
    }

    void SummonedCreatureJustDied(Creature* summon) override
    {
        if (!m_broken || summon->GetEntry() != NPC_FRAGMENT)
            return;

        std::vector<Creature*> const fragments = GetFragments();
        if (fragments.empty())
        {
            EndFight();
            return;
        }
        // Whoever is left starts over with each death.
        for (Creature* fragment : fragments)
        {
            fragment->InterruptNonMeleeSpells(true);
            fragment->CastSpell(m_creature, SPELL_REFORM, false);
        }
    }

    void EndFight()
    {
        m_ending = true;
        m_creature->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE);
        m_creature->SetVisibility(VISIBILITY_ON);
        Unit* killer = m_creature->GetVictim();
        if (!killer)
            killer = RandomPlayer();
        (killer ? killer : m_creature)->DealDamage(m_creature, m_creature->GetHealth(), nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
        m_ending = false;
    }

    void OnScriptEventHappened(uint32 event, uint32 /*data*/, WorldObject* /*invoker*/) override
    {
        if (event != EVENT_REFORMED || !m_broken)
            return;
        DespawnSummons();
        Appear();
        m_creature->SetHealthPercent(REFORMED_PERCENT);
        m_felheart = 0;
    }

    void SummonDirtMound()
    {
        Unit* target = RandomPlayer(SELECT_FLAG_NOT_IN_MELEE_RANGE);
        if (!target)
            target = RandomPlayer();
        if (!target)
            return;
        // It breaks out of the ground at the edge of the fight (distance as in the original fights).
        float x, y, z;
        target->GetNearPoint(m_creature, x, y, z, 1.0f, 15.0f, frand(0.0f, 2 * M_PI_F));
        if (Creature* mound = m_creature->SummonCreature(NPC_DIRT_MOUND, x, y, z, 0.0f, TEMPSUMMON_TIMED_DESPAWN, DIRT_MOUND_LIFETIME))
        {
            mound->AI()->AttackStart(target);
            std::string const text = std::string("Rupturan commands the earth to crush ") + target->GetName() + "!";
            m_creature->MonsterTextEmote(text.c_str(), target, true);
        }
    }

    // The highest threat that stands further than 15 yards away.
    static Unit* GetBoulderTarget(Creature* thrower)
    {
        for (auto const& reference : thrower->GetThreatManager().getThreatList())
            if (Unit* target = reference->getTarget())
                if (target->IsPlayer() && thrower->GetDistance(target) > 15.0f && thrower->GetDistance(target) < 45.0f && thrower->IsWithinLOSInMap(target))
                    return target;
        return nullptr;
    }

    void UpdateAI(uint32 const diff) override
    {
        if (!m_creature->SelectHostileTarget() || !m_creature->GetVictim())
            return;

        if (m_broken)
        {
            if (m_felheart && Ready(m_felheart, diff))
                if (Creature* heart = m_creature->SummonCreature(NPC_FELHEART, 0, 0, 0, 0, TEMPSUMMON_MANUAL_DESPAWN, 0))
                    heart->SetInCombatWithZone();
            return;
        }

        if (Ready(m_mound, diff))
        {
            SummonDirtMound();
            m_mound = 7500;
        }

        CastWhenReady(m_armor, diff, m_creature->GetVictim(), SPELL_CRUSHED_ARMOR, urand(6000, 9000));
        CastWhenReady(m_ignite, diff, RandomPlayer(), SPELL_IGNITE_EARTH, urand(14000, 17500));
        if (Ready(m_boulder, diff))
        {
            if (Unit* target = GetBoulderTarget(m_creature))
                CastWhenReady(m_boulder, 0, target, SPELL_THROW_BOULDER, urand(14500, 17500));
            else
                m_boulder = 1000;
        }
        CastWhenReady(m_earthquake, diff, m_creature, SPELL_EARTHQUAKE, urand(35000, 40000));

        DoMeleeAttackIfReady();
    }
};

struct npc_fragment_of_rupturanAI : public upper_karazhan_bossAI
{
    explicit npc_fragment_of_rupturanAI(Creature* creature) : upper_karazhan_bossAI(creature) { npc_fragment_of_rupturanAI::Reset(); }

    uint32 m_rock, m_armor, m_cleave, m_flesh, m_ignite, m_exile;

    void Reset() override
    {
        m_rock = 4300;
        m_armor = 5500;
        m_cleave = 13500;
        m_flesh = 19000;
        m_ignite = 24600;
        m_exile = urand(40000, 90000);                      // one of five fragments that lived long enough
    }

    void SpellHitTarget(Unit* target, SpellEntry const* spell) override
    {
        if (spell->Id == SPELL_REFORM)
            if (Creature* rupturan = target->ToCreature())
                rupturan->AI()->OnScriptEventHappened(EVENT_REFORMED, 0, m_creature);
    }

    void UpdateAI(uint32 const diff) override
    {
        if (!m_creature->SelectHostileTarget() || !m_creature->GetVictim())
            return;
        if (m_creature->IsNonMeleeSpellCasted(false))
            return;

        CastWhenReady(m_armor, diff, m_creature->GetVictim(), SPELL_SPLINTERED_ARMOR, urand(6500, 14500));
        CastWhenReady(m_cleave, diff, m_creature->GetVictim(), SPELL_FRAGMENTAL_CLEAVE, 13000);
        CastWhenReady(m_flesh, diff, RandomPlayer(), SPELL_BURNING_FLESH, 20000);     // repeat estimated
        CastWhenReady(m_ignite, diff, RandomPlayer(), SPELL_IGNITE_ROCK, 20000);      // repeat estimated
        CastWhenReady(m_exile, diff, m_creature, SPELL_CREATE_EXILE, 40000);          // repeat estimated
        if (Ready(m_rock, diff))
        {
            if (Unit* target = boss_rupturanAI::GetBoulderTarget(m_creature))
                CastWhenReady(m_rock, 0, target, SPELL_THROW_ROCK, urand(14500, 17500));
            else
                m_rock = 1000;
        }

        DoMeleeAttackIfReady();
    }
};

struct npc_felheartAI : public upper_karazhan_bossAI
{
    explicit npc_felheartAI(Creature* creature) : upper_karazhan_bossAI(creature)
    {
        SetCombatMovement(false);
        SetMeleeAttack(false);
        m_creature->SetMaxPower(POWER_MANA, 12000);
        m_creature->SetPower(POWER_MANA, 0);
        npc_felheartAI::Reset();
    }

    uint32 m_generate, m_emission;

    void Reset() override
    {
        m_generate = 7800;
        m_emission = 0;
    }

    void UpdateAI(uint32 const diff) override
    {
        if (!m_creature->SelectHostileTarget() || !m_creature->GetVictim())
            return;

        // Full: it burns the raid until somebody drains it or nobody is left.
        if (m_creature->GetPower(POWER_MANA) >= m_creature->GetMaxPower(POWER_MANA))
        {
            CastWhenReady(m_emission, diff, m_creature, SPELL_ENERGY_EMISSION, 2000, CF_TRIGGERED); // repeat estimated
            return;
        }

        if (CastWhenReady(m_generate, diff, m_creature, SPELL_GENERATE_ENERGY, 30000))
            m_creature->MonsterTextEmote("The Felheart begins to siphon the energy of Outland!", nullptr, true);
    }
};

struct npc_crumbling_exileAI : public ScriptedAI
{
    explicit npc_crumbling_exileAI(Creature* creature) : ScriptedAI(creature) { npc_crumbling_exileAI::Reset(); }

    void Reset() override { m_creature->CastSpell(m_creature, SPELL_SPLINTERED_EXILE, true); }

    void JustDied(Unit* /*killer*/) override { m_creature->CastSpell(m_creature, SPELL_ERUPTION, true); }

    void UpdateAI(uint32 const diff) override
    {
        if (!m_creature->SelectHostileTarget() || !m_creature->GetVictim())
            return;
        UpdateSpellsList(diff);
        DoMeleeAttackIfReady();
    }
};

// Follows the player it was called on and shakes the ground below it.
struct npc_dirt_mound_rupturanAI : public ScriptedAI
{
    explicit npc_dirt_mound_rupturanAI(Creature* creature) : ScriptedAI(creature)
    {
        SetMeleeAttack(false);
        m_creature->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE);
        m_creature->CastSpell(m_creature, SPELL_DIRT_MOUND, true);
    }

    ObjectGuid m_target;

    void Reset() override {}
    void MoveInLineOfSight(Unit* /*who*/) override {}

    void AttackStart(Unit* who) override
    {
        if (!m_target.IsEmpty() || !who)
            return;
        m_target = who->GetObjectGuid();
        m_creature->GetMotionMaster()->MoveFollow(who, 0.5f, 0.0f);
    }

    void UpdateAI(uint32 const /*diff*/) override {}
};

// The stones that a boulder leaves behind.
struct npc_living_stoneAI : public ScriptedAI
{
    explicit npc_living_stoneAI(Creature* creature) : ScriptedAI(creature)
    {
        m_creature->CastSpell(m_creature, SPELL_CRASH_LANDING, true);
        m_creature->SetInCombatWithZone();
    }

    void Reset() override {}

    void UpdateAI(uint32 const diff) override
    {
        if (!m_creature->SelectHostileTarget() || !m_creature->GetVictim())
            return;
        if (!m_CreatureSpells.empty())
            UpdateSpellsList(diff);
        DoMeleeAttackIfReady();
    }
};

void AddSC_boss_rupturan()
{
    RegisterUpperKarazhanAI<boss_rupturanAI>("boss_rupturan");
    RegisterUpperKarazhanAI<npc_fragment_of_rupturanAI>("npc_fragment_of_rupturan");
    RegisterUpperKarazhanAI<npc_felheartAI>("npc_felheart");
    RegisterUpperKarazhanAI<npc_crumbling_exileAI>("npc_crumbling_exile");
    RegisterUpperKarazhanAI<npc_dirt_mound_rupturanAI>("npc_dirt_mound_rupturan");
    RegisterUpperKarazhanAI<npc_living_stoneAI>("npc_living_stone");
}
