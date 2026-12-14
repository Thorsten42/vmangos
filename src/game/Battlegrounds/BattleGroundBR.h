#ifndef __BATTLEGROUNDBR_H
#define __BATTLEGROUNDBR_H

#include "BattleGround.h"

#define BG_BR_NODES_MAX 2
#define DOOR_ENTRY 180636

enum BRArenaNodes
{
    ARENA_OBJECT_DOOR = 0,
};

const float ARENA_BR_DoorPositions[BG_BR_NODES_MAX][4] =
{
    { -117.381f, 149.775f, -40.384f, 0.0340097f },     // alliance
    { -76.9176f, 149.735f, -40.384f, 3.144212f },      // horde
};

class BattleGroundBRScore : public BattleGroundScore
{
public:
    BattleGroundBRScore() {};
    virtual ~BattleGroundBRScore() {};
private:
};

class BattleGroundBR : public BattleGround
{
    friend class BattleGroundMgr;

    public:
        /* Construction */
        BattleGroundBR();
        BattleGroundBR(const BattleGroundBR& br);
        void Update(uint32 diff) override;

        static uint32 GetNextArenaId();

        /* inherited from BattlegroundClass */
        virtual void AddPlayer(Player *plr) override;
        virtual void StartingEventCloseDoors() override;
        virtual void StartingEventOpenDoors() override;

        /* Battleground Events */
        void RemovePlayer(Player *plr, ObjectGuid guid) override;
        bool HandleAreaTrigger(Player* Source, uint32 Trigger) override;
        void HandleKillPlayer(Player *player, Player *killer) override;
        virtual bool SetupBattleGround() override;
        virtual void Reset() override;
        void EndBattleGround(Team winner) override;
        virtual WorldSafeLocsEntry const* GetClosestGraveYard(Player* player) override;

        void UpdateTeamScore(Team team);
        void UpdatePlayerScore(Player *Source, uint32 type, uint32 value) override;
        void FillInitialWorldStates(std::vector<std::pair<uint32, int32>>& states) override;

        Team GetWinningTeam() const override;

        /* Scorekeeping */
        uint32 GetTeamScore(Team team) const { return m_teamScores[GetTeamIndexByTeamId(team)]; }
        void AddPoint(Team team, uint32 Points = 1) { m_teamScores[GetTeamIndexByTeamId(team)] += Points; }
        void SetTeamPoint(Team team, uint32 Points = 0) { m_teamScores[GetTeamIndexByTeamId(team)] = Points; }
        void RemovePoint(Team team, uint32 Points = 1) { m_teamScores[GetTeamIndexByTeamId(team)] -= Points; }
    private:
        uint32 m_AllianceDeaths = 0;
        uint32 m_HordeDeaths = 0;
        uint32 m_totalTime = 0;
        uint32 m_arenaId = 0;
};
#endif