#include "scriptPCH.h"
#include "upper_karazhan_halls.h"

enum
{
    SPELL_INSATIABLE_HUNGER     = 51901,
    SPELL_PAINFUL_INSOMNIA      = 51903,
    SPELL_CARRION_SWARM         = 51906,
    SPELL_NATHREZIM_TERROR      = 51907,
    SPELL_WAKING_NIGHTMARE_CRAWLER = 51908,
    SPELL_WAKING_NIGHTMARE      = 51909,
    SPELL_VAMPIRIC_CORRUPTION   = 51910,
    SPELL_VAMPIRIC_AURA         = 51911,
    SPELL_DOOM_OF_OUTLAND       = 51912,
    SPELL_DREAD_OF_OUTLAND      = 51913,
    SPELL_SLEEP_PARALYSIS_BURST = 51914,
    SPELL_SLEEP_PARALYSIS       = 51915,
    SPELL_SHACKLES_OF_THE_LEGION = 51916,
    SPELL_SHACKLE_SHATTER       = 51917,
    SPELL_DOOM_DOOMGUARD        = 51918,
    SPELL_DREAD_IMP             = 51919,
    SPELL_DOOM_DEATH            = 51920,
    SPELL_DREAD_DEATH           = 51921,
    SPELL_SHARDS_OF_HELLFURY    = 51942,
    SPELL_UNFATHOMED_HATRED     = 51944,
    SPELL_BURNING_HATRED        = 51946,
    SPELL_HELLFURY_CONVERGENCE  = 51947,
    SPELL_RAIN_OF_OUTLAND       = 51982,
    SPELL_RAIN_OF_OUTLAND_IMPS  = 51983,
    SPELL_RAIN_OF_OUTLAND_START = 52672,
    SPELL_ANTI_MAGIC_VISUAL     = 52028,

    NPC_DEMONIC_EYE             = 93334,
    NPC_HELLFIRE_DOOMGUARD      = 93336,
    NPC_HELLFURY_SHARD          = 93338,

    MAX_SHARDS                  = 6,
    SHARD_CHANNEL_TIME          = 25000,
    SHACKLES_TIME               = 6000
};

// Where the shards stood in the original fights.
static Position const SHARD_POSITIONS[MAX_SHARDS] =
{
    { -7078.2f, -2990.3f, 357.1f, 1.45f }, { -7032.8f, -2922.8f, 357.1f, 3.6f }, { -7071.8f, -2896.6f, 357.1f, 4.75f },
    { -7036.0f, -2969.7f, 357.1f, 2.45f }, { -7117.2f, -2964.1f, 357.1f, 0.5f }, { -7114.0f, -2917.2f, 357.1f, 5.65f }
};

/* Mephistroth. The timers are those of two original kills. At half health he takes the centre of
 * his arena for 22 seconds and cannot be hurt; afterwards Shackles, Doom, Dread and Terror join. */
struct boss_mephistrothAI : public upper_karazhan_bossAI
{
    explicit boss_mephistrothAI(Creature* creature) : upper_karazhan_bossAI(creature) { boss_mephistrothAI::Reset(); }

    bool m_rained, m_raining;
    uint32 m_nightmare, m_paralysis, m_swarm, m_vampiric, m_shards, m_terror, m_shackles, m_doom, m_hatred;
    uint32 m_landing, m_wipe, m_imps, m_rainEnd, m_shackled;
    std::vector<std::pair<ObjectGuid, Position>> m_shackledPlayers;

    void Reset() override
    {
        m_rained = m_raining = false;
        m_nightmare = urand(8000, 10000);
        m_swarm = urand(16000, 19000);
        m_shards = urand(18000, 29000);
        m_vampiric = urand(21500, 25000);
        m_paralysis = urand(28000, 30000);
        m_shackles = urand(75000, 85000);
        m_doom = m_shackles + 4000;
        m_terror = m_shackles + 7000;
        m_hatred = 1000;
        m_landing = m_wipe = m_imps = m_rainEnd = m_shackled = 0;
        m_shackledPlayers.clear();
        SetCombatMovement(true);
        SetMeleeAttack(true);
        m_creature->RemoveAurasDueToSpell(SPELL_UNFATHOMED_HATRED);
        m_creature->RemoveAurasDueToSpell(SPELL_RAIN_OF_OUTLAND);
    }

    void Aggro(Unit* who) override
    {
        upper_karazhan_bossAI::Aggro(who);
        m_creature->MonsterYell("I foresaw your arrival. Your defeat was written long before you set foot in this place!");
    }

    void SpellHit(SpellCaster* /*caster*/, SpellEntry const* spell) override
    {
        if (spell->Id == SPELL_SHARDS_OF_HELLFURY)
            m_landing = 2000;
        else if (spell->Id == SPELL_RAIN_OF_OUTLAND)
        {
            m_raining = true;
            m_imps = 3000;
            m_rainEnd = 26500;
            float x, y, z;
            for (float const angle : { 1.2f, 1.2f + M_PI_F })
            {
                m_creature->GetNearPoint(m_creature, x, y, z, 1.0f, 7.0f, angle);
                if (Creature* guard = m_creature->SummonCreature(NPC_HELLFIRE_DOOMGUARD, x, y, z, angle, TEMPSUMMON_CORPSE_TIMED_DESPAWN, 10000))
                    guard->SetInCombatWithZone();
            }
        }
        else if (spell->Id == SPELL_VAMPIRIC_AURA)
            m_creature->CastSpell(m_creature, SPELL_ANTI_MAGIC_VISUAL, true);
    }

    void SpellHitTarget(Unit* target, SpellEntry const* spell) override
    {
        // Bots cannot hold still: only real players can shatter their shackles (our own rule).
        if (spell->Id == SPELL_SHACKLES_OF_THE_LEGION && target->IsPlayer() && IsRealPlayer(static_cast<Player*>(target)))
        {
            m_shackled = SHACKLES_TIME;
            m_shackledPlayers.emplace_back(target->GetObjectGuid(), target->GetPosition());
        }
        else if (spell->Id == SPELL_SLEEP_PARALYSIS && target->IsPlayer())
        {
            float x, y, z;
            target->GetNearPoint(m_creature, x, y, z, 1.0f, 20.0f, frand(0.0f, 2 * M_PI_F)); // distance estimated
            if (Creature* eye = m_creature->SummonCreature(NPC_DEMONIC_EYE, x, y, z, 0.0f, TEMPSUMMON_TIMED_DESPAWN, 60000))
                eye->AI()->AttackStart(target);
        }
    }

    void UpdateShackles(uint32 diff)
    {
        if (!m_shackled)
            return;
        for (auto itr = m_shackledPlayers.begin(); itr != m_shackledPlayers.end();)
        {
            Player* player = m_creature->GetMap()->GetPlayer(itr->first);
            if (!player || !player->IsAlive() || !player->HasAura(SPELL_SHACKLES_OF_THE_LEGION))
                itr = m_shackledPlayers.erase(itr);
            else if (player->GetDistance(itr->second.x, itr->second.y, itr->second.z) > 0.5f && !player->HasUnitState(UNIT_STATE_LOST_CONTROL))
            {
                player->RemoveAurasDueToSpell(SPELL_SHACKLES_OF_THE_LEGION);
                player->CastSpell(player, SPELL_SHACKLE_SHATTER, true);
                itr = m_shackledPlayers.erase(itr);
            }
            else
                ++itr;
        }
        if (Ready(m_shackled, diff))
            m_shackledPlayers.clear();
    }

    bool IsShardAlive() const
    {
        for (ObjectGuid const& guid : m_summons)
            if (guid.GetEntry() == NPC_HELLFURY_SHARD)
                if (Creature* shard = m_creature->GetMap()->GetCreature(guid))
                    if (shard->IsAlive())
                        return true;
        return false;
    }

    void UpdateShards(uint32 diff)
    {
        if (m_landing && Ready(m_landing, diff))
        {
            for (Position const& pos : SHARD_POSITIONS)
                m_creature->SummonCreature(NPC_HELLFURY_SHARD, pos.x, pos.y, pos.z, pos.o, TEMPSUMMON_CORPSE_TIMED_DESPAWN, 5000);
            m_wipe = SHARD_CHANNEL_TIME + 1000;
        }
        // The shards have finished their work.
        if (m_wipe && Ready(m_wipe, diff) && IsShardAlive())
            m_creature->CastSpell(m_creature, SPELL_UNFATHOMED_HATRED, true);
    }

    bool UpdateRain(uint32 diff)
    {
        if (!m_raining)
            return false;
        if (Ready(m_imps, diff) && m_creature->HasAura(SPELL_RAIN_OF_OUTLAND))
        {
            if (Unit* target = RandomPlayer())
                m_creature->CastSpell(target, SPELL_RAIN_OF_OUTLAND_IMPS, true);
            m_imps = 3000;
        }
        if (!Ready(m_rainEnd, diff))
            return true;
        m_raining = false;
        SetCombatMovement(true);
        SetMeleeAttack(true);
        return false;
    }

    void CastDoomAndDread()
    {
        Unit* doomed = RandomPlayer();
        if (!doomed)
            return;
        m_creature->CastSpell(doomed, SPELL_DOOM_OF_OUTLAND, true);
        for (uint32 i = 0; i < 5; ++i)
            if (Unit* dreaded = RandomPlayer())
                if (dreaded != doomed)
                {
                    m_creature->CastSpell(dreaded, SPELL_DREAD_OF_OUTLAND, true);
                    break;
                }
    }

    void UpdateAI(uint32 const diff) override
    {
        if (!m_creature->SelectHostileTarget() || !m_creature->GetVictim())
            return;

        UpdateShackles(diff);
        UpdateShards(diff);
        if (UpdateRain(diff))
            return;

        // He spreads his spells: one at a time, and never into the middle of another.
        if (m_creature->IsNonMeleeSpellCasted(false))
            return;

        if (!m_rained && m_creature->GetHealthPercent() < 50.0f && !IsShardAlive() && !m_landing)
        {
            if (DoCastSpellIfCan(m_creature, SPELL_RAIN_OF_OUTLAND_START) == CAST_OK)
            {
                m_rained = true;
                SetCombatMovement(false);
                SetMeleeAttack(false);
                m_creature->StopMoving();
                m_shackles = 500;                           // counted from the end of the rain
                m_doom = 4000;
                m_terror = 6000;
                m_swarm = 4000;
                m_shards = std::max<uint32>(m_shards, 20000);
            }
            return;
        }

        CastWhenReady(m_shackles, diff, m_creature, SPELL_SHACKLES_OF_THE_LEGION, urand(40000, 70000));
        if (m_shards > diff || (m_rained ? m_creature->GetHealthPercent() > 5.0f : m_creature->GetHealthPercent() > 55.0f))
            CastWhenReady(m_shards, diff, m_creature, SPELL_SHARDS_OF_HELLFURY, urand(102000, 114000));
        CastWhenReady(m_terror, diff, m_creature, SPELL_NATHREZIM_TERROR, 31500);
        if (m_creature->GetHealthPercent() < 20.0f)
            CastWhenReady(m_hatred, diff, m_creature, SPELL_BURNING_HATRED, 35000);
        CastWhenReady(m_vampiric, diff, m_creature, SPELL_VAMPIRIC_AURA, urand(23000, 29000));
        CastWhenReady(m_swarm, diff, m_creature, SPELL_CARRION_SWARM, urand(16000, 23000));
        CastWhenReady(m_nightmare, diff, RandomPlayer(), SPELL_WAKING_NIGHTMARE, urand(9000, 16000));
        CastWhenReady(m_paralysis, diff, RandomPlayer(), SPELL_SLEEP_PARALYSIS, urand(18000, 37000));
        if (Ready(m_doom, diff))
        {
            CastDoomAndDread();
            m_doom = urand(14000, 26000);
        }

        DoMeleeAttackIfReady();
    }
};

// They channel into Mephistroth from the edge of the arena.
struct npc_hellfury_shardAI : public ScriptedAI
{
    explicit npc_hellfury_shardAI(Creature* creature) : ScriptedAI(creature)
    {
        SetCombatMovement(false);
        SetMeleeAttack(false);
    }

    uint32 m_start = 800;

    void Reset() override {}
    void AttackStart(Unit* /*who*/) override {}
    void MoveInLineOfSight(Unit* /*who*/) override {}

    void UpdateAI(uint32 const diff) override
    {
        if (!m_start)
            return;
        if (m_start > diff)
        {
            m_start -= diff;
            return;
        }
        m_start = 0;
        if (Creature* mephistroth = m_creature->FindNearestCreature(NPC_MEPHISTROTH, 150.0f))
            m_creature->CastSpell(mephistroth, SPELL_HELLFURY_CONVERGENCE, true);
    }
};

// Walks slowly to the sleeper. It bursts where it is when he is woken, or it kills him.
struct npc_demonic_eyeAI : public ScriptedAI
{
    explicit npc_demonic_eyeAI(Creature* creature) : ScriptedAI(creature) { SetMeleeAttack(false); }

    ObjectGuid m_sleeper;
    uint32 m_check = 1000;

    void Reset() override {}
    void MoveInLineOfSight(Unit* /*who*/) override {}

    void AttackStart(Unit* who) override
    {
        if (!m_sleeper.IsEmpty() || !who)
            return;
        m_sleeper = who->GetObjectGuid();
        m_creature->SetWalk(true);
        m_creature->SetSpeedRate(MOVE_WALK, 0.8f);    // estimated
        m_creature->GetMotionMaster()->MoveFollow(who, 0.5f, 0.0f);
    }

    void UpdateAI(uint32 const diff) override
    {
        if (m_check > diff)
        {
            m_check -= diff;
            return;
        }
        m_check = 250;
        Player* sleeper = m_creature->GetMap()->GetPlayer(m_sleeper);
        bool const asleep = sleeper && sleeper->IsAlive() && sleeper->HasAura(SPELL_SLEEP_PARALYSIS);
        if (asleep && m_creature->GetDistance(sleeper) > 1.0f)
            return;

        m_check = 60000;
        m_creature->CastSpell(m_creature, SPELL_SLEEP_PARALYSIS_BURST, true);
        if (asleep)
            sleeper->CastSpell(sleeper, SPELL_DOOM_DEATH, true);
        m_creature->DespawnOrUnsummon(1000);
    }
};

struct npc_nightmare_crawlerAI : public upper_karazhan_bossAI
{
    explicit npc_nightmare_crawlerAI(Creature* creature) : upper_karazhan_bossAI(creature) { npc_nightmare_crawlerAI::Reset(); }

    uint32 m_insomnia, m_hunger;

    void Reset() override
    {
        m_insomnia = urand(2700, 4900);
        m_hunger = 6000;                                    // 3.5 seconds at the earliest, mostly later
    }

    void UpdateAI(uint32 const diff) override
    {
        if (!m_creature->SelectHostileTarget() || !m_creature->GetVictim())
            return;
        CastWhenReady(m_insomnia, diff, RandomPlayer(), SPELL_PAINFUL_INSOMNIA, 12000); // repeat estimated
        CastWhenReady(m_hunger, diff, m_creature, SPELL_INSATIABLE_HUNGER, 10000);      // repeat estimated
        DoMeleeAttackIfReady();
    }
};

// What the summoned demons share: straight to the raid.
struct npc_mephistroth_demonAI : public ScriptedAI
{
    explicit npc_mephistroth_demonAI(Creature* creature) : ScriptedAI(creature) { m_creature->SetInCombatWithZone(); }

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

// 51909 - Waking Nightmare: the sleeper wakes, and a crawler comes out of his dream
struct spell_waking_nightmare : public AuraScript
{
    void OnAfterApply(Aura* aura, bool apply) override
    {
        if (apply || aura->GetRemoveMode() == AURA_REMOVE_BY_DEATH)
            return;
        if (Unit* caster = aura->GetCaster())
            if (caster->IsAlive() && caster->IsInCombat())
                caster->CastSpell(aura->GetTarget(), SPELL_WAKING_NIGHTMARE_CRAWLER, true);
    }
};

// 51911 - Vampiric Aura: whoever dispels it makes him faster
struct spell_vampiric_aura : public AuraScript
{
    void OnAfterApply(Aura* aura, bool apply) override
    {
        Unit* target = aura->GetTarget();
        if (apply || aura->GetEffIndex() != EFFECT_INDEX_0 || aura->GetCasterGuid() != target->GetObjectGuid())
            return;
        target->RemoveAurasDueToSpell(SPELL_ANTI_MAGIC_VISUAL);
        if (aura->GetRemoveMode() == AURA_REMOVE_BY_DISPEL)
            target->CastSpell(target, SPELL_VAMPIRIC_CORRUPTION, true);
    }
};

// 51945 - Burning Hatred: each second of the channel burns 250 more than the one before
struct spell_burning_hatred : public SpellScript
{
    void OnEffectDamageCalculate(Spell* spell, SpellEffectIndex /*effIdx*/, float& damage) const override
    {
        if (Unit* caster = spell->m_casterUnit)
            if (Aura* aura = caster->GetAura(SPELL_BURNING_HATRED, EFFECT_INDEX_0))
                damage += 250.0f * aura->GetAuraTicks();
    }
};

SpellScript* GetBurningHatredScript(SpellEntry const*)
{
    return new spell_burning_hatred();
}

// 51912 - Doom of Outland: kills unless it is dispelled, which calls a doomguard
// 51913 - Dread of Outland: kills when it is dispelled, otherwise an imp comes
struct spell_curse_of_outland : public AuraScript
{
    void OnAfterApply(Aura* aura, bool apply) override
    {
        AuraRemoveMode const mode = aura->GetRemoveMode();
        if (apply || (mode != AURA_REMOVE_BY_DISPEL && mode != AURA_REMOVE_BY_EXPIRE))
            return;
        Unit* target = aura->GetTarget();
        Unit* caster = aura->GetCaster();
        if (!caster || !caster->IsAlive() || !caster->IsInCombat())
            return;

        bool const doom = aura->GetId() == SPELL_DOOM_OF_OUTLAND;
        if (doom == (mode == AURA_REMOVE_BY_EXPIRE))
            target->CastSpell(target, doom ? SPELL_DOOM_DEATH : SPELL_DREAD_DEATH, true);
        else
            caster->CastSpell(target, doom ? SPELL_DOOM_DOOMGUARD : SPELL_DREAD_IMP, true);
    }
};

void AddSC_boss_mephistroth()
{
    RegisterUpperKarazhanAI<boss_mephistrothAI>("boss_mephistroth");
    RegisterUpperKarazhanAI<npc_hellfury_shardAI>("npc_hellfury_shard");
    RegisterUpperKarazhanAI<npc_demonic_eyeAI>("npc_demonic_eye");
    RegisterUpperKarazhanAI<npc_nightmare_crawlerAI>("npc_nightmare_crawler");
    RegisterUpperKarazhanAI<npc_mephistroth_demonAI>("npc_mephistroth_demon");
    RegisterUpperKarazhanAura<spell_waking_nightmare>("spell_waking_nightmare");
    RegisterUpperKarazhanAura<spell_vampiric_aura>("spell_vampiric_aura");
    RegisterUpperKarazhanAura<spell_curse_of_outland>("spell_curse_of_outland");

    Script* script = new Script;
    script->Name = "spell_burning_hatred";
    script->GetSpellScript = &GetBurningHatredScript;
    script->RegisterSelf();
}
