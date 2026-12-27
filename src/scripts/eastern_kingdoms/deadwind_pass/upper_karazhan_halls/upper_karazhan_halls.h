#ifndef DEF_UPPER_KARAZHAN_HALLS_H
#define DEF_UPPER_KARAZHAN_HALLS_H

#include "ScriptedInstance.h"
#include "ScriptedAI.h"

enum UpperKarazhanData
{
    // Saved in this order.
    TYPE_GNARLMOON      = 0,
    TYPE_INCANTAGOS     = 1,
    TYPE_ANOMALUS       = 2,
    TYPE_ECHO_OF_MEDIVH = 3,
    TYPE_KING           = 4,
    TYPE_SANV_TASDAL    = 5,
    TYPE_RUPTURAN       = 6,
    TYPE_KRUUL          = 7,
    TYPE_MEPHISTROTH    = 8,
    TYPE_ORB            = 9,                                // the Scepter of Medivh has opened the way to Outland
    MAX_ENCOUNTER       = 10
};

enum UpperKarazhanEntries
{
    NPC_GNARLMOON              = 61939,
    NPC_INCANTAGOS             = 61946,
    NPC_ANOMALUS               = 61951,
    NPC_ECHO_OF_MEDIVH         = 61958,
    NPC_CHESS_KING             = 59967,
    NPC_CHESS_KNIGHT           = 59968,
    NPC_CHESS_ROOK             = 59970,
    NPC_CHESS_BISHOP           = 59971,
    NPC_SANV_TASDAL            = 59981,
    NPC_CRUMBLING_EXILE        = 59960,
    NPC_RUPTURAN               = 59961,
    NPC_KRUUL                  = 59991,
    NPC_MEPHISTROTH            = 93333,

    GO_TRANSLOCATION_ORB       = 2020116,
    GO_GATE_OF_DESOLATION      = 5000241
};

// Bots have a session without a client, those of the core and hired ones.
inline bool IsRealPlayer(Player const* player) { return !player->IsBot() && !player->GetSession()->IsHeadless(); }

class instance_upper_karazhan_halls : public ScriptedInstance
{
    public:
        explicit instance_upper_karazhan_halls(Map* map);

        void Initialize() override;
        bool IsEncounterInProgress() const override;
        void OnCreatureCreate(Creature* creature) override;
        void OnCreatureEnterCombat(Creature* creature) override;
        void OnCreatureEvade(Creature* creature) override;
        void OnCreatureDeath(Creature* creature) override;
        void OnPlayerEnter(Player* player) override;
        void SetData(uint32 type, uint32 data) override;
        uint32 GetData(uint32 type) override;
        char const* Save() override { return m_saveData.c_str(); }
        void Load(char const* data) override;

    private:
        void OpenGateOfDesolation(WorldObject* summoner);

        uint32 m_encounters[MAX_ENCOUNTER];
        ObjectGuid m_gate;
        std::string m_saveData;
};

// What the later bosses share: the helpers they call and the casting on timers. The instance
// follows the state of the encounters by itself.
struct upper_karazhan_bossAI : public ScriptedAI
{
    explicit upper_karazhan_bossAI(Creature* creature) : ScriptedAI(creature) {}

    std::vector<ObjectGuid> m_summons;

    void DespawnSummons()
    {
        std::vector<ObjectGuid> const summons = std::move(m_summons);
        m_summons.clear();
        for (ObjectGuid const& guid : summons)
            if (Creature* summon = m_creature->GetMap()->GetCreature(guid))
                summon->DespawnOrUnsummon();
    }

    void Aggro(Unit* /*who*/) override { m_creature->SetInCombatWithZone(); }

    void EnterEvadeMode() override
    {
        DespawnSummons();
        ScriptedAI::EnterEvadeMode();
    }

    void JustDied(Unit* /*killer*/) override { DespawnSummons(); }

    void JustSummoned(Creature* summon) override { m_summons.push_back(summon->GetObjectGuid()); }

    Unit* RandomPlayer(uint32 flags = 0) const
    {
        return m_creature->SelectAttackingTarget(ATTACKING_TARGET_RANDOM, 0, nullptr, SELECT_FLAG_PLAYER | flags);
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
CreatureAI* GetUpperKarazhanAI(Creature* creature) { return new T(creature); }

template <class T>
AuraScript* GetUpperKarazhanAura(SpellEntry const*) { return new T(); }

template <class T>
void RegisterUpperKarazhanAI(char const* name)
{
    Script* script = new Script;
    script->Name = name;
    script->GetAI = &GetUpperKarazhanAI<T>;
    script->RegisterSelf();
}

template <class T>
void RegisterUpperKarazhanAura(char const* name)
{
    Script* script = new Script;
    script->Name = name;
    script->GetAuraScript = &GetUpperKarazhanAura<T>;
    script->RegisterSelf();
}

#endif
