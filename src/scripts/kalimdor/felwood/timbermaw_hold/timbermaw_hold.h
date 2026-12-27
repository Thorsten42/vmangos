#ifndef DEF_TIMBERMAW_HOLD_H
#define DEF_TIMBERMAW_HOLD_H

#include "ScriptedInstance.h"
#include "ScriptedAI.h"

enum TimbermawHoldData
{
    // Encounters and braziers are saved in this order.
    TYPE_KARRSH         = 0,
    TYPE_ROTGROWL       = 1,
    TYPE_LOKTANAG       = 2,
    TYPE_ORMANOS        = 3,
    TYPE_KRONN          = 4,
    TYPE_PARTATH        = 5,
    TYPE_TRIOCH         = 6,
    TYPE_SELENAXX       = 7,
    TYPE_URSOL          = 8,
    TYPE_PEROTHARN      = 9,
    TYPE_BRAZIER_FIRST  = 10,
    MAX_BRAZIER         = 4,
    MAX_ENCOUNTER       = TYPE_BRAZIER_FIRST + MAX_BRAZIER
};

enum TimbermawHoldEntries
{
    NPC_KARRSH          = 62934,
    NPC_ROTGROWL        = 62936,
    NPC_KODIAK          = 62937,
    NPC_LOKTANAG        = 2139,
    NPC_ORMANOS         = 62935,
    NPC_KRONN           = 62938,
    NPC_PARTATH         = 62941,
    NPC_ILLUMINATOR     = 62942,
    NPC_TRIOCH          = 62946,
    NPC_SELENAXX        = 62940,
    NPC_CORRUPTED_GEODE = 59816,
    NPC_URSOL           = 62947,
    NPC_PEROTHARN       = 60686,

    GO_BRAZIER_FIRST    = 300602,                           // Corruption, Defilement, Decay, Putrification
    GO_BARRIER_OF_URSOL = 300606
};

// Bots have a session without a client, those of the core and hired ones.
inline bool IsRealPlayer(Player const* player) { return !player->IsBot() && !player->GetSession()->IsHeadless(); }

class instance_timbermaw_hold : public ScriptedInstance
{
    public:
        explicit instance_timbermaw_hold(Map* map);

        void Initialize() override;
        bool IsEncounterInProgress() const override;
        void OnCreatureCreate(Creature* creature) override;
        void OnObjectCreate(GameObject* go) override;
        void SetData(uint32 type, uint32 data) override;
        uint32 GetData(uint32 type) override;
        char const* Save() override { return m_saveData.c_str(); }
        void Load(char const* data) override;

        bool CanDouseBrazier(GameObject const* go) const;
        void DouseBrazier(GameObject* go);
        bool CanCallPerotharn(Player const* player) const;
        void CallPerotharn(Player* player);

    private:
        bool AreBraziersDoused() const;
        void ShowDoused(uint32 brazier);
        void UpdateBarrier();

        uint32 m_encounters[MAX_ENCOUNTER];
        std::string m_saveData;
};

// What all bosses of the raid share: the state of the encounter and the helpers they call.
struct timbermaw_bossAI : public ScriptedAI
{
    timbermaw_bossAI(Creature* creature, uint32 encounter) : ScriptedAI(creature), m_encounter(encounter),
        m_instance(static_cast<instance_timbermaw_hold*>(creature->GetInstanceData())) {}

    uint32 const m_encounter;
    instance_timbermaw_hold* const m_instance;
    std::vector<ObjectGuid> m_summons;

    void SetEncounter(uint32 state)
    {
        if (m_instance && m_instance->GetData(m_encounter) != DONE)
            m_instance->SetData(m_encounter, state);
    }

    void DespawnSummons()
    {
        std::vector<ObjectGuid> const summons = std::move(m_summons);
        m_summons.clear();
        for (ObjectGuid const& guid : summons)
            if (Creature* summon = m_creature->GetMap()->GetCreature(guid))
                summon->DespawnOrUnsummon();
    }

    void Aggro(Unit* /*who*/) override
    {
        SetEncounter(IN_PROGRESS);
        m_creature->SetInCombatWithZone();
    }

    void EnterEvadeMode() override
    {
        DespawnSummons();
        SetEncounter(FAIL);
        ScriptedAI::EnterEvadeMode();
    }

    void JustDied(Unit* /*killer*/) override
    {
        DespawnSummons();
        SetEncounter(DONE);
    }

    void JustSummoned(Creature* summon) override { m_summons.push_back(summon->GetObjectGuid()); }

    Unit* RandomPlayer(uint32 flags = 0) const
    {
        return m_creature->SelectAttackingTarget(ATTACKING_TARGET_RANDOM, 0, nullptr, SELECT_FLAG_PLAYER | flags);
    }

    // Up to count different players of the fight.
    std::vector<Player*> RandomPlayers(uint32 count, float range = 100.0f) const
    {
        std::list<Player*> list;
        m_creature->GetAlivePlayerListInRange(m_creature, list, range);
        std::vector<Player*> players;
        for (Player* player : list)
            if (!player->IsGameMaster() && m_creature->IsValidAttackTarget(player))
                players.push_back(player);
        while (players.size() > count)
            players.erase(players.begin() + urand(0, players.size() - 1));
        return players;
    }

    // Counts a timer down; true when it has run out.
    static bool Ready(uint32& timer, uint32 diff)
    {
        if (timer > diff)
        {
            timer -= diff;
            return false;
        }
        timer = 0;
        return true;
    }

    // Somebody has to stay free, or the enemies lose the fight's last opponent.
    static bool CanBeCharmed(Creature const* charmer, Player const* target)
    {
        if (target->IsCharmed() || !target->IsAlive())
            return false;
        std::list<Player*> players;
        charmer->GetAlivePlayerListInRange(charmer, players, 100.0f);
        for (Player* player : players)
            if (player != target && !player->IsCharmed() && !player->IsGameMaster())
                return true;
        return false;
    }

    // Casts when the timer has run out and starts it again if the cast went off.
    bool CastWhenReady(uint32& timer, uint32 diff, Unit* target, uint32 spell, uint32 repeat, uint32 flags = 0)
    {
        if (!Ready(timer, diff) || !target || DoCastSpellIfCan(target, spell, flags) != CAST_OK)
            return false;
        timer = repeat;
        return true;
    }
};

template <class T>
CreatureAI* GetTimbermawAI(Creature* creature) { return new T(creature); }

template <class T>
SpellScript* GetTimbermawSpell(SpellEntry const*) { return new T(); }

template <class T>
AuraScript* GetTimbermawAura(SpellEntry const*) { return new T(); }

template <class T>
void RegisterTimbermawAI(char const* name)
{
    Script* script = new Script;
    script->Name = name;
    script->GetAI = &GetTimbermawAI<T>;
    script->RegisterSelf();
}

template <class T>
void RegisterTimbermawSpell(char const* name)
{
    Script* script = new Script;
    script->Name = name;
    script->GetSpellScript = &GetTimbermawSpell<T>;
    script->RegisterSelf();
}

template <class T>
void RegisterTimbermawAura(char const* name)
{
    Script* script = new Script;
    script->Name = name;
    script->GetAuraScript = &GetTimbermawAura<T>;
    script->RegisterSelf();
}

#endif
