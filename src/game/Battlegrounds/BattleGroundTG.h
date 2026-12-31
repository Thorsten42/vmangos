#ifndef __BATTLEGROUNDTG_H
#define __BATTLEGROUNDTG_H

#include "BattleGround.h"

// Thorn Gorge (map 821): 15 against 15 over four bases and one flag. Players standing at a base move its
// capture bar; the flag in the middle is brought to a base the team holds. The first team to 1600 wins.

enum BG_TG_Nodes
{
    BG_TG_NODE_AMBERHORN_VILLAGE    = 0,
    BG_TG_NODE_FARSEER_SPIRE        = 1,
    BG_TG_NODE_GRIMTOTEM_RUINS      = 2,
    BG_TG_NODE_MAGE_TOWER           = 3,
    BG_TG_NODES_MAX                 = 4
};

enum BG_TG_ObjectType
{
    BG_TG_OBJECT_BANNER             = 0,                    // Alliance, Horde, neutral for each base
    BG_TG_OBJECT_BANNER_AURA        = 12,                   // the same order
    BG_TG_OBJECT_GATE_A             = 24,
    BG_TG_OBJECT_GATE_H             = 25,
    BG_TG_OBJECT_FLAG               = 26,
    BG_TG_OBJECT_BUFF               = 27,                   // speed, regeneration, berserking for each base
    BG_TG_OBJECT_MAX                = 39
};

enum BG_TG_CreatureType
{
    BG_TG_CREATURE_SPIRIT_START_A   = 0,
    BG_TG_CREATURE_SPIRIT_START_H   = 1,
    BG_TG_CREATURE_SPIRIT_NODE      = 2,                    // one for each base
    BG_TG_CREATURE_MAX              = 6
};

enum BG_TG_ObjectId
{
    BG_TG_GO_BANNER_A               = 2020400,
    BG_TG_GO_BANNER_NEUTRAL         = 2020401,
    BG_TG_GO_BANNER_H               = 2020402,
    BG_TG_GO_BANNER_AURA_A          = 2020404,
    BG_TG_GO_BANNER_AURA_H          = 2020405,
    BG_TG_GO_BANNER_AURA_NEUTRAL    = 2020406,
    BG_TG_GO_GATE_A                 = 2020407,
    BG_TG_GO_GATE_H                 = 2020408,
    BG_TG_GO_FLAG                   = 2020421
};

enum BG_TG_CreatureId
{
    BG_TG_NPC_SPIRIT_GUIDE_A        = 13116,
    BG_TG_NPC_SPIRIT_GUIDE_H        = 13117
};

enum BG_TG_Spells
{
    BG_TG_SPELL_FLAG                = 59005,                // on the carrier
    BG_TG_SPELL_FLAG_DROP           = 59006,                // puts the flag on the ground
    BG_TG_SPELL_FLAG_PICKUP         = 59011                 // the 10 second cast at the flag in the middle
};

enum BG_TG_WorldStates
{
    BG_TG_WS_SCORE_ALLIANCE         = 3601,
    BG_TG_WS_SCORE_HORDE            = 3602,
    BG_TG_WS_SCORE_MAX              = 3603,
    BG_TG_WS_NODE_ICONS             = 3606,                 // neutral, Horde, Alliance for each base
    BG_TG_WS_BASES_ALLIANCE         = 3621,
    BG_TG_WS_BASES_HORDE            = 3622,
    BG_TG_WS_BAR_SHOWN              = 3623,
    BG_TG_WS_BAR_VALUE              = 3624,
    BG_TG_WS_BAR_NEUTRAL            = 3625
};

enum BG_TG_Quests
{
    BG_TG_QUEST_WIN_ALLIANCE        = 42098,
    BG_TG_QUEST_WIN_HORDE           = 42099
};

enum BG_TG_FlagState
{
    BG_TG_FLAG_CENTER               = 0,
    BG_TG_FLAG_CARRIED              = 1,
    BG_TG_FLAG_DROPPED              = 2,
    BG_TG_FLAG_RESPAWNING           = 3
};

class BattleGroundTGScore : public BattleGroundScore
{
    public:
        BattleGroundTGScore() : flagCaptures(0) {}
        virtual ~BattleGroundTGScore() {}
        uint32 flagCaptures;
};

class BattleGroundTG : public BattleGround
{
    friend class BattleGroundMgr;

    public:
        BattleGroundTG();
        ~BattleGroundTG() override {}
        void Update(uint32 diff) override;

        void AddPlayer(Player* player) override;
        void RemovePlayer(Player* player, ObjectGuid guid) override;
        void StartingEventCloseDoors() override;
        void StartingEventOpenDoors() override;
        bool SetupBattleGround() override;
        void Reset() override;
        void EndBattleGround(Team winner) override;
        Team GetWinningTeam() const override;
        WorldSafeLocsEntry const* GetClosestGraveYard(Player* player) override;
        void FillInitialWorldStates(std::vector<std::pair<uint32, int32>>& states) override;
        void UpdatePlayerScore(Player* source, uint32 type, uint32 value) override;

        bool HandleAreaTrigger(Player* source, uint32 trigger) override;
        void HandleKillPlayer(Player* pVictim, Player* pKiller) override;

        // The flag: a click on it, the end of the pickup cast, and the object of a dropped one.
        void EventPlayerClickedOnFlag(Player* source, GameObject* targetGo) override;
        void EventPlayerDroppedFlag(Player* source) override;
        void EventFlagPickupDone(Player* source);
        void SetDroppedFlagGuid(ObjectGuid guid) { m_droppedFlagGuid = guid; }

        ObjectGuid GetFlagCarrierGuid() const { return m_flagCarrierGuid; }
        // The flag's object while it can be picked up, otherwise an empty guid.
        ObjectGuid GetFlagObjectGuid() const;
        Team GetNodeOwner(uint8 node) const { return m_nodeOwner[node]; }
        static WorldSafeLocsEntry const* GetNodeLocation(uint8 node);

        // The scoreboard's column for flag captures: the client asks for it with an addon message.
        void SendScoreboard(Player* player) const;

    private:
        void KeepPlayersAtStart();
        void UpdateNodes();
        void UpdateCaptureBars();
        void UpdateFlag(uint32 diff);
        void AddPoints(Team team, uint32 points);
        void NodeOwnerChanged(uint8 node, Team previous);
        void SpawnNodeObjects(uint8 node);
        void TakeFlag(Player* source);
        void CaptureFlag(Player* source);
        void ReturnFlag();
        uint8 GetNodesCount(Team team) const;
        bool CanFightForNode(Player const* player) const;
        static uint32 GetNodeIconState(uint8 node, Team owner);

        int32 m_nodeBar[BG_TG_NODES_MAX];                   // 0 is all Horde, 100 all Alliance
        Team m_nodeOwner[BG_TG_NODES_MAX];
        std::map<ObjectGuid, int32> m_shownBars;            // what each player's capture bar shows, -1 for hidden

        BG_TG_FlagState m_flagState;
        ObjectGuid m_flagCarrierGuid;
        ObjectGuid m_droppedFlagGuid;
        uint32 m_flagTimer;

        uint32 m_captureTimer;
        uint32 m_pointsTimer;
        uint32 m_startAreaTimer;
};

#endif
