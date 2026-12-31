#include "Object.h"
#include "Player.h"
#include "BattleGround.h"
#include "BattleGroundTG.h"
#include "BattleGroundMgr.h"
#include "Creature.h"
#include "GameObject.h"
#include "Language.h"
#include "ObjectMgr.h"
#include "Utilities/Random.h"
#include "World.h"

// Seen on the original realm: points for bases every 3 seconds, points for a flag by the bases held, the capture
// bar and its neutral zone. Nobody held all four bases there: those two values are Eye of the Storm's, the
// battleground this one is modelled on, like the limit of five players for the speed of the capture bar.
static uint32 const BG_TG_MAX_SCORE                                 = 1600;
static uint32 const BG_TG_POINTS_INTERVAL                           = 3 * IN_MILLISECONDS;
static uint32 const BG_TG_NodePoints[BG_TG_NODES_MAX + 1]           = { 0, 1, 2, 5, 10 };
static uint32 const BG_TG_FlagPoints[BG_TG_NODES_MAX + 1]           = { 0, 75, 85, 100, 500 };
static uint32 const BG_TG_CAPTURE_INTERVAL                          = 2 * IN_MILLISECONDS;
static int32 const BG_TG_CAPTURE_MAX_PLAYERS                        = 5;
static int32 const BG_TG_BAR_START                                  = 50;
static int32 const BG_TG_BAR_MAX                                    = 100;
static int32 const BG_TG_BAR_NEUTRAL                                = 20;
static float const BG_TG_CAPTURE_RADIUS                             = 30.0f;
static float const BG_TG_FLAG_CAPTURE_RADIUS                        = 5.0f;

// Warsong Gulch's times
static uint32 const BG_TG_FLAG_RESPAWN_TIME                         = 23 * IN_MILLISECONDS;
static uint32 const BG_TG_FLAG_DROP_TIME                            = 30 * IN_MILLISECONDS;

// WorldSafeLocs.dbc
static uint32 const BG_TG_NodeLocations[BG_TG_NODES_MAX]            = { 161, 162, 163, 164 };
static uint32 const BG_TG_NodeGraveyards[BG_TG_NODES_MAX]           = { 167, 168, 169, 170 };
static uint32 const BG_TG_StartLocations[BG_TEAMS_COUNT]            = { 165, 166 };

static uint32 const BG_TG_NodeNames[BG_TG_NODES_MAX]                = { LANG_BG_TG_AMBERHORN_VILLAGE, LANG_BG_TG_FARSEER_SPIRE, LANG_BG_TG_GRIMTOTEM_RUINS, LANG_BG_TG_MAGE_TOWER };

static Position const BG_TG_FlagPosition                            = { 2174.47f, 1569.35f, 1160.46f, 0.0f };

// The gates stand in the doorways of the two starting rooms.
static Position const BG_TG_GatePositions[BG_TEAMS_COUNT] =
{
    { 2511.22f, 1599.02f, 1267.78f, 6.24246f },
    { 1820.49f, 1541.71f, 1264.81f, 3.35758f }
};
static float const BG_TG_StartRadius[BG_TEAMS_COUNT]                = { 55.0f, 35.0f };

// Between each base and the middle
static Position const BG_TG_BuffPositions[BG_TG_NODES_MAX] =
{
    { 2052.73f, 1718.84f, 1188.26f, 0.0f },
    { 2056.61f, 1404.86f, 1194.56f, 0.0f },
    { 2278.56f, 1414.17f, 1196.36f, 0.0f },
    { 2276.96f, 1719.55f, 1185.47f, 0.0f }
};

enum BG_TG_Sounds
{
    BG_TG_SOUND_CAPTURED_ALLIANCE   = 8173,
    BG_TG_SOUND_CAPTURED_HORDE      = 8213,
    BG_TG_SOUND_FLAG_TAKEN_ALLIANCE = 8212,
    BG_TG_SOUND_FLAG_TAKEN_HORDE    = 8174,
    BG_TG_SOUND_FLAG_RESPAWNED      = 8232
};

static ChatMsg GetTeamMessageType(Team team)
{
    return team == ALLIANCE ? CHAT_MSG_BG_SYSTEM_ALLIANCE : CHAT_MSG_BG_SYSTEM_HORDE;
}

BattleGroundTG::BattleGroundTG()
{
    m_buffChange = true;
    m_bgObjects.resize(BG_TG_OBJECT_MAX);
    m_bgCreatures.resize(BG_TG_CREATURE_MAX);

    m_startMessageIds[BG_STARTING_EVENT_FIRST]  = 0;
    m_startMessageIds[BG_STARTING_EVENT_SECOND] = LANG_BG_TG_START_ONE_MINUTE;
    m_startMessageIds[BG_STARTING_EVENT_THIRD]  = LANG_BG_TG_START_HALF_MINUTE;
    m_startMessageIds[BG_STARTING_EVENT_FOURTH] = LANG_BG_TG_HAS_BEGUN;
    m_startMessagesAreMangosStrings = true;
}

void BattleGroundTG::Reset()
{
    BattleGround::Reset();

    for (uint8 i = 0; i < BG_TEAMS_COUNT; ++i)
        m_teamScores[i] = 0;

    for (uint8 node = 0; node < BG_TG_NODES_MAX; ++node)
    {
        m_nodeBar[node] = BG_TG_BAR_START;
        m_nodeOwner[node] = TEAM_NONE;
    }
    m_shownBars.clear();

    m_flagState = BG_TG_FLAG_CENTER;
    m_flagCarrierGuid.Clear();
    m_droppedFlagGuid.Clear();
    m_flagTimer = 0;

    m_captureTimer = 0;
    m_pointsTimer = 0;
    m_startAreaTimer = 0;
}

WorldSafeLocsEntry const* BattleGroundTG::GetNodeLocation(uint8 node)
{
    return sWorldSafeLocsStore.LookupEntry(BG_TG_NodeLocations[node]);
}

uint32 BattleGroundTG::GetNodeIconState(uint8 node, Team owner)
{
    return BG_TG_WS_NODE_ICONS + node * 3 + (owner == ALLIANCE ? 2 : owner == HORDE ? 1 : 0);
}

uint8 BattleGroundTG::GetNodesCount(Team team) const
{
    uint8 count = 0;
    for (Team const owner : m_nodeOwner)
        if (owner == team)
            ++count;
    return count;
}

bool BattleGroundTG::SetupBattleGround()
{
    bool added = true;
    auto addObject = [&](uint32 type, uint32 entry, float x, float y, float z, float o)
    {
        added = added && AddObject(type, entry, x, y, z, o, 0, 0, sin(o / 2), cos(o / 2));
    };

    static uint32 const banners[] = { BG_TG_GO_BANNER_A, BG_TG_GO_BANNER_H, BG_TG_GO_BANNER_NEUTRAL };
    static uint32 const auras[] = { BG_TG_GO_BANNER_AURA_A, BG_TG_GO_BANNER_AURA_H, BG_TG_GO_BANNER_AURA_NEUTRAL };

    for (uint8 node = 0; node < BG_TG_NODES_MAX; ++node)
    {
        WorldSafeLocsEntry const* location = GetNodeLocation(node);
        if (!location || !sWorldSafeLocsStore.LookupEntry(BG_TG_NodeGraveyards[node]))
        {
            sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "BattleGroundTG: The places of base %u are missing in WorldSafeLocs.dbc. Battleground not created!", node);
            return false;
        }

        for (uint8 i = 0; i < 3; ++i)
        {
            addObject(BG_TG_OBJECT_BANNER + node * 3 + i, banners[i], location->x, location->y, location->z, 0.0f);
            addObject(BG_TG_OBJECT_BANNER_AURA + node * 3 + i, auras[i], location->x, location->y, location->z, 0.0f);

            Position const& buff = BG_TG_BuffPositions[node];
            addObject(BG_TG_OBJECT_BUFF + node * 3 + i, g_buffEntries[i], buff.x, buff.y, buff.z, buff.o);
        }
    }

    for (uint8 i = 0; i < BG_TEAMS_COUNT; ++i)
    {
        Position const& gate = BG_TG_GatePositions[i];
        addObject(BG_TG_OBJECT_GATE_A + i, i == BG_TEAM_ALLIANCE ? BG_TG_GO_GATE_A : BG_TG_GO_GATE_H, gate.x, gate.y, gate.z, gate.o);
    }
    addObject(BG_TG_OBJECT_FLAG, BG_TG_GO_FLAG, BG_TG_FlagPosition.x, BG_TG_FlagPosition.y, BG_TG_FlagPosition.z, BG_TG_FlagPosition.o);

    if (!added)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "BattleGroundTG: Failed to spawn some objects. Battleground not created!");
        return false;
    }

    for (uint8 i = 0; i < BG_TEAMS_COUNT; ++i)
    {
        WorldSafeLocsEntry const* start = sWorldSafeLocsStore.LookupEntry(BG_TG_StartLocations[i]);
        if (!start || !AddCreature(i == BG_TEAM_ALLIANCE ? BG_TG_NPC_SPIRIT_GUIDE_A : BG_TG_NPC_SPIRIT_GUIDE_H, BG_TG_CREATURE_SPIRIT_START_A + i, start->x, start->y, start->z, 0.0f))
        {
            sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "BattleGroundTG: Failed to spawn the spirit guides. Battleground not created!");
            return false;
        }
    }

    return true;
}

void BattleGroundTG::StartingEventCloseDoors()
{
    DoorClose(m_bgObjects[BG_TG_OBJECT_GATE_A]);
    DoorClose(m_bgObjects[BG_TG_OBJECT_GATE_H]);

    for (uint32 i = BG_TG_OBJECT_BANNER; i < BG_TG_OBJECT_GATE_A; ++i)
        SpawnBGObject(m_bgObjects[i], RESPAWN_NEVER);
    for (uint32 i = BG_TG_OBJECT_FLAG; i < BG_TG_OBJECT_MAX; ++i)
        SpawnBGObject(m_bgObjects[i], RESPAWN_NEVER);
}

void BattleGroundTG::StartingEventOpenDoors()
{
    DoorOpen(m_bgObjects[BG_TG_OBJECT_GATE_A]);
    DoorOpen(m_bgObjects[BG_TG_OBJECT_GATE_H]);

    for (uint8 node = 0; node < BG_TG_NODES_MAX; ++node)
    {
        SpawnNodeObjects(node);
        SpawnBGObject(m_bgObjects[BG_TG_OBJECT_BUFF + node * 3 + urand(0, 2)], RESPAWN_IMMEDIATELY);
    }
    SpawnBGObject(m_bgObjects[BG_TG_OBJECT_FLAG], RESPAWN_IMMEDIATELY);
}

void BattleGroundTG::AddPlayer(Player* player)
{
    BattleGround::AddPlayer(player);
    m_playerScores[player->GetObjectGuid()] = new BattleGroundTGScore;
}

void BattleGroundTG::RemovePlayer(Player* player, ObjectGuid guid)
{
    m_shownBars.erase(guid);

    if (guid != m_flagCarrierGuid)
        return;

    if (player)
        EventPlayerDroppedFlag(player);
    else
    {
        m_flagCarrierGuid.Clear();
        ReturnFlag();
    }
}

void BattleGroundTG::Update(uint32 diff)
{
    if (GetStatus() == STATUS_WAIT_JOIN && GetPlayersSize())
    {
        m_startAreaTimer += diff;
        if (m_startAreaTimer >= IN_MILLISECONDS)
        {
            m_startAreaTimer = 0;
            KeepPlayersAtStart();
        }
    }
    else if (GetStatus() == STATUS_IN_PROGRESS)
    {
        UpdateFlag(diff);

        m_captureTimer += diff;
        if (m_captureTimer >= BG_TG_CAPTURE_INTERVAL && GetStatus() == STATUS_IN_PROGRESS)
        {
            m_captureTimer %= BG_TG_CAPTURE_INTERVAL;
            UpdateNodes();
        }

        m_pointsTimer += diff;
        if (m_pointsTimer >= BG_TG_POINTS_INTERVAL)
        {
            m_pointsTimer %= BG_TG_POINTS_INTERVAL;
            AddPoints(ALLIANCE, BG_TG_NodePoints[GetNodesCount(ALLIANCE)]);
            AddPoints(HORDE, BG_TG_NodePoints[GetNodesCount(HORDE)]);
        }
    }

    // Last, since it can delete the battleground.
    BattleGround::Update(diff);
}

// The gates do not stop everybody (blinks, for example).
void BattleGroundTG::KeepPlayersAtStart()
{
    for (auto const& itr : m_players)
    {
        Player* player = GetBgMap()->GetPlayer(itr.first);
        if (!player || player->IsGameMaster() || player->IsBeingTeleported())
            continue;

        BattleGroundTeamIndex const team = GetTeamIndexByTeamId(itr.second.playerTeam);
        WorldSafeLocsEntry const* start = sWorldSafeLocsStore.LookupEntry(BG_TG_StartLocations[team]);
        Position const& gate = BG_TG_GatePositions[team];

        bool const behindGate = (gate.x - start->x) * (player->GetPositionX() - gate.x) + (gate.y - start->y) * (player->GetPositionY() - gate.y) > 0.0f;
        if (behindGate || !player->IsWithinDist3d(start->x, start->y, start->z, BG_TG_StartRadius[team]))
            player->NearTeleportTo(start->x, start->y, start->z, player->GetOrientation());
    }
}

bool BattleGroundTG::CanFightForNode(Player const* player) const
{
    return player->IsAlive() && !player->IsGameMaster() && !player->IsBeingTeleported() &&
           !player->HasStealthAura() && !player->HasInvisibilityAura();
}

void BattleGroundTG::UpdateNodes()
{
    for (uint8 node = 0; node < BG_TG_NODES_MAX; ++node)
    {
        WorldSafeLocsEntry const* location = GetNodeLocation(node);
        int32 advantage = 0;
        for (auto const& itr : m_players)
        {
            Player const* player = GetBgMap()->GetPlayer(itr.first);
            if (player && CanFightForNode(player) && player->IsWithinDist3d(location->x, location->y, location->z, BG_TG_CAPTURE_RADIUS))
                advantage += itr.second.playerTeam == ALLIANCE ? 1 : -1;
        }
        if (!advantage)
            continue;

        advantage = std::max(-BG_TG_CAPTURE_MAX_PLAYERS, std::min(BG_TG_CAPTURE_MAX_PLAYERS, advantage));
        m_nodeBar[node] = std::max(0, std::min(BG_TG_BAR_MAX, m_nodeBar[node] + advantage));

        Team owner = TEAM_NONE;
        if (m_nodeBar[node] > BG_TG_BAR_START + BG_TG_BAR_NEUTRAL / 2)
            owner = ALLIANCE;
        else if (m_nodeBar[node] < BG_TG_BAR_START - BG_TG_BAR_NEUTRAL / 2)
            owner = HORDE;

        if (owner != m_nodeOwner[node])
        {
            Team const previous = m_nodeOwner[node];
            m_nodeOwner[node] = owner;
            NodeOwnerChanged(node, previous);
        }
    }

    UpdateCaptureBars();
}

// Each player sees the bar of the base next to them.
void BattleGroundTG::UpdateCaptureBars()
{
    for (auto const& itr : m_players)
    {
        Player* player = GetBgMap()->GetPlayer(itr.first);
        if (!player)
            continue;

        int32 bar = -1;
        for (uint8 node = 0; node < BG_TG_NODES_MAX; ++node)
        {
            WorldSafeLocsEntry const* location = GetNodeLocation(node);
            if (player->IsAlive() && player->IsWithinDist3d(location->x, location->y, location->z, BG_TG_CAPTURE_RADIUS))
                bar = m_nodeBar[node];
        }

        int32& shown = m_shownBars.emplace(itr.first, -1).first->second;
        if (bar == shown)
            continue;

        if (bar >= 0)
        {
            UpdateWorldStateForPlayer(BG_TG_WS_BAR_NEUTRAL, BG_TG_BAR_NEUTRAL, player);
            UpdateWorldStateForPlayer(BG_TG_WS_BAR_VALUE, bar, player);
        }
        if ((bar >= 0) != (shown >= 0))
            UpdateWorldStateForPlayer(BG_TG_WS_BAR_SHOWN, bar >= 0 ? 1 : 0, player);
        shown = bar;
    }
}

void BattleGroundTG::SpawnNodeObjects(uint8 node)
{
    Team const owner = m_nodeOwner[node];
    uint8 const shown = owner == ALLIANCE ? 0 : owner == HORDE ? 1 : 2;
    for (uint8 i = 0; i < 3; ++i)
    {
        SpawnBGObject(m_bgObjects[BG_TG_OBJECT_BANNER + node * 3 + i], i == shown ? RESPAWN_IMMEDIATELY : RESPAWN_NEVER);
        SpawnBGObject(m_bgObjects[BG_TG_OBJECT_BANNER_AURA + node * 3 + i], i == shown ? RESPAWN_IMMEDIATELY : RESPAWN_NEVER);
    }
}

void BattleGroundTG::NodeOwnerChanged(uint8 node, Team previous)
{
    Team const owner = m_nodeOwner[node];
    SpawnNodeObjects(node);

    UpdateWorldState(GetNodeIconState(node, previous), 0);
    UpdateWorldState(GetNodeIconState(node, owner), 1);
    UpdateWorldState(BG_TG_WS_BASES_ALLIANCE, GetNodesCount(ALLIANCE));
    UpdateWorldState(BG_TG_WS_BASES_HORDE, GetNodesCount(HORDE));

    WorldSafeLocsEntry const* graveyard = sWorldSafeLocsStore.LookupEntry(BG_TG_NodeGraveyards[node]);
    DelCreature(BG_TG_CREATURE_SPIRIT_NODE + node);

    // Ghosts waiting at a lost graveyard go to the closest one their team still has.
    if (previous != TEAM_NONE)
    {
        for (auto const& itr : m_players)
        {
            Player* player = GetBgMap()->GetPlayer(itr.first);
            if (player && itr.second.playerTeam == previous && !player->IsAlive() && player->HasFlag(PLAYER_FLAGS, PLAYER_FLAGS_GHOST) &&
                player->IsWithinDist3d(graveyard->x, graveyard->y, graveyard->z, 40.0f))
                player->RepopAtGraveyard();
        }
    }

    if (owner == TEAM_NONE)
        return;

    AddCreature(owner == ALLIANCE ? BG_TG_NPC_SPIRIT_GUIDE_A : BG_TG_NPC_SPIRIT_GUIDE_H, BG_TG_CREATURE_SPIRIT_NODE + node, graveyard->x, graveyard->y, graveyard->z, 0.0f);
    SendMessage2ToAll(LANG_BG_TG_NODE_CLAIMED, GetTeamMessageType(owner), nullptr, BG_TG_NodeNames[node], owner == ALLIANCE ? LANG_BG_ALLY : LANG_BG_HORDE);
    PlaySoundToAll(owner == ALLIANCE ? BG_TG_SOUND_CAPTURED_ALLIANCE : BG_TG_SOUND_CAPTURED_HORDE);
}

void BattleGroundTG::AddPoints(Team team, uint32 points)
{
    if (!points || GetStatus() != STATUS_IN_PROGRESS)
        return;

    int32& score = m_teamScores[GetTeamIndexByTeamId(team)];
    score = std::min<int32>(score + points, BG_TG_MAX_SCORE);
    UpdateWorldState(team == ALLIANCE ? BG_TG_WS_SCORE_ALLIANCE : BG_TG_WS_SCORE_HORDE, score);

    if (score >= int32(BG_TG_MAX_SCORE))
        EndBattleGround(team);
}

void BattleGroundTG::UpdateFlag(uint32 diff)
{
    switch (m_flagState)
    {
        case BG_TG_FLAG_CENTER:
            break;
        case BG_TG_FLAG_CARRIED:
        {
            Player* carrier = GetBgMap()->GetPlayer(m_flagCarrierGuid);
            if (!carrier)
            {
                m_flagCarrierGuid.Clear();
                ReturnFlag();
                break;
            }

            Team const team = GetPlayerTeam(m_flagCarrierGuid);
            for (uint8 node = 0; node < BG_TG_NODES_MAX; ++node)
            {
                WorldSafeLocsEntry const* location = GetNodeLocation(node);
                if (m_nodeOwner[node] == team && carrier->IsAlive() && carrier->IsWithinDist3d(location->x, location->y, location->z, BG_TG_FLAG_CAPTURE_RADIUS))
                {
                    CaptureFlag(carrier);
                    break;
                }
            }
            break;
        }
        case BG_TG_FLAG_DROPPED:
        case BG_TG_FLAG_RESPAWNING:
        {
            if (m_flagTimer > diff)
            {
                m_flagTimer -= diff;
                break;
            }

            m_flagTimer = 0;
            if (GameObject* dropped = GetBgMap()->GetGameObject(m_droppedFlagGuid))
                dropped->Delete();
            m_droppedFlagGuid.Clear();

            m_flagState = BG_TG_FLAG_CENTER;
            SpawnBGObject(m_bgObjects[BG_TG_OBJECT_FLAG], RESPAWN_IMMEDIATELY);
            PSendMessageToAll(LANG_BG_TG_FLAG_RESPAWNED, CHAT_MSG_BG_SYSTEM_NEUTRAL, nullptr);
            PlaySoundToAll(BG_TG_SOUND_FLAG_RESPAWNED);
            break;
        }
    }
}

void BattleGroundTG::ReturnFlag()
{
    m_flagState = BG_TG_FLAG_RESPAWNING;
    m_flagTimer = BG_TG_FLAG_RESPAWN_TIME;
}

ObjectGuid BattleGroundTG::GetFlagObjectGuid() const
{
    switch (m_flagState)
    {
        case BG_TG_FLAG_CENTER:
            return m_bgObjects[BG_TG_OBJECT_FLAG];
        case BG_TG_FLAG_DROPPED:
            return m_droppedFlagGuid;
        default:
            return ObjectGuid();
    }
}

void BattleGroundTG::EventPlayerClickedOnFlag(Player* source, GameObject* targetGo)
{
    if (GetStatus() != STATUS_IN_PROGRESS || targetGo->GetObjectGuid() != GetFlagObjectGuid())
        return;

    if (m_flagState == BG_TG_FLAG_CENTER)
        source->CastSpell(source, BG_TG_SPELL_FLAG_PICKUP, false);
    else
        TakeFlag(source);
}

void BattleGroundTG::EventFlagPickupDone(Player* source)
{
    // Somebody else can have been faster.
    if (GetStatus() != STATUS_IN_PROGRESS || m_flagState != BG_TG_FLAG_CENTER || !source->CanUseBattleGroundObject() ||
        !source->IsWithinDist3d(BG_TG_FlagPosition.x, BG_TG_FlagPosition.y, BG_TG_FlagPosition.z, 10.0f))
        return;

    TakeFlag(source);
}

void BattleGroundTG::TakeFlag(Player* source)
{
    if (m_flagState == BG_TG_FLAG_CENTER)
        SpawnBGObject(m_bgObjects[BG_TG_OBJECT_FLAG], RESPAWN_NEVER);
    else if (GameObject* dropped = GetBgMap()->GetGameObject(m_droppedFlagGuid))
        dropped->Delete();
    m_droppedFlagGuid.Clear();

    m_flagState = BG_TG_FLAG_CARRIED;
    m_flagCarrierGuid = source->GetObjectGuid();
    m_flagTimer = 0;
    source->CastSpell(source, BG_TG_SPELL_FLAG, true);

    Team const team = GetPlayerTeam(source->GetObjectGuid());
    PSendMessageToAll(LANG_BG_TG_FLAG_TAKEN, GetTeamMessageType(team), source);
    PlaySoundToAll(team == ALLIANCE ? BG_TG_SOUND_FLAG_TAKEN_ALLIANCE : BG_TG_SOUND_FLAG_TAKEN_HORDE);
}

void BattleGroundTG::CaptureFlag(Player* source)
{
    Team const team = GetPlayerTeam(source->GetObjectGuid());

    m_flagCarrierGuid.Clear();                              // before the aura goes: its end drops the flag
    source->RemoveAurasDueToSpell(BG_TG_SPELL_FLAG);
    ReturnFlag();

    PSendMessageToAll(LANG_BG_TG_FLAG_CAPTURED, GetTeamMessageType(team), source);
    PlaySoundToAll(team == ALLIANCE ? BG_TG_SOUND_CAPTURED_ALLIANCE : BG_TG_SOUND_CAPTURED_HORDE);

    UpdatePlayerScore(source, SCORE_FLAG_CAPTURES, 1);
    RewardHonorToTeam(40, team);
    AddPoints(team, BG_TG_FlagPoints[GetNodesCount(team)]);
}

void BattleGroundTG::EventPlayerDroppedFlag(Player* source)
{
    if (source->GetObjectGuid() != m_flagCarrierGuid)
        return;

    m_flagCarrierGuid.Clear();
    source->RemoveAurasDueToSpell(BG_TG_SPELL_FLAG);

    if (GetStatus() != STATUS_IN_PROGRESS)
        return;

    source->CastSpell(source, BG_TG_SPELL_FLAG_DROP, true);
    if (m_droppedFlagGuid)
    {
        m_flagState = BG_TG_FLAG_DROPPED;
        m_flagTimer = BG_TG_FLAG_DROP_TIME;
    }
    else
        ReturnFlag();

    PSendMessageToAll(LANG_BG_TG_FLAG_DROPPED, GetTeamMessageType(GetPlayerTeam(source->GetObjectGuid())), source);
}

bool BattleGroundTG::HandleAreaTrigger(Player* /*source*/, uint32 trigger)
{
    // The four bases: the flag is captured by the carrier's position.
    return trigger >= 5652 && trigger <= 5655;
}

void BattleGroundTG::HandleKillPlayer(Player* pVictim, Player* pKiller)
{
    if (GetStatus() != STATUS_IN_PROGRESS)
        return;

    EventPlayerDroppedFlag(pVictim);
    BattleGround::HandleKillPlayer(pVictim, pKiller);
}

Team BattleGroundTG::GetWinningTeam() const
{
    int32 const alliance = m_teamScores[BG_TEAM_ALLIANCE];
    int32 const horde = m_teamScores[BG_TEAM_HORDE];
    return alliance == horde ? TEAM_NONE : alliance > horde ? ALLIANCE : HORDE;
}

void BattleGroundTG::EndBattleGround(Team winner)
{
    if (Player* carrier = GetBgMap()->GetPlayer(m_flagCarrierGuid))
    {
        m_flagCarrierGuid.Clear();
        carrier->RemoveAurasDueToSpell(BG_TG_SPELL_FLAG);
    }

    // Everybody gets 100, the winners 200 more.
    RewardHonorToTeam(100, ALLIANCE);
    RewardHonorToTeam(100, HORDE);
    if (winner != TEAM_NONE)
    {
        RewardHonorToTeam(200, winner);

        uint32 const quest = winner == ALLIANCE ? BG_TG_QUEST_WIN_ALLIANCE : BG_TG_QUEST_WIN_HORDE;
        for (auto const& itr : m_players)
        {
            Player* player = GetBgMap()->GetPlayer(itr.first);
            if (player && itr.second.playerTeam == winner && player->GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE)
                player->AreaExploredOrEventHappens(quest);
        }
    }

    BattleGround::EndBattleGround(winner);

    for (auto const& itr : m_players)
        if (Player* player = GetBgMap()->GetPlayer(itr.first))
            SendScoreboard(player);
}

WorldSafeLocsEntry const* BattleGroundTG::GetClosestGraveYard(Player* player)
{
    Team const team = player->GetTeam();
    WorldSafeLocsEntry const* closest = sWorldSafeLocsStore.LookupEntry(BG_TG_StartLocations[GetTeamIndexByTeamId(team)]);
    if (GetStatus() != STATUS_IN_PROGRESS)
        return closest;

    float distance = closest ? player->GetDistance3dToCenter(closest->x, closest->y, closest->z) : FLT_MAX;
    for (uint8 node = 0; node < BG_TG_NODES_MAX; ++node)
    {
        if (m_nodeOwner[node] != team)
            continue;

        WorldSafeLocsEntry const* graveyard = sWorldSafeLocsStore.LookupEntry(BG_TG_NodeGraveyards[node]);
        float const nodeDistance = player->GetDistance3dToCenter(graveyard->x, graveyard->y, graveyard->z);
        if (nodeDistance < distance)
        {
            distance = nodeDistance;
            closest = graveyard;
        }
    }
    return closest;
}

void BattleGroundTG::UpdatePlayerScore(Player* source, uint32 type, uint32 value)
{
    if (type != SCORE_FLAG_CAPTURES)
    {
        BattleGround::UpdatePlayerScore(source, type, value);
        return;
    }

    auto itr = m_playerScores.find(source->GetObjectGuid());
    if (itr != m_playerScores.end())
        static_cast<BattleGroundTGScore*>(itr->second)->flagCaptures += value;
}

void BattleGroundTG::FillInitialWorldStates(std::vector<std::pair<uint32, int32>>& states)
{
    states.emplace_back(BG_TG_WS_SCORE_ALLIANCE, m_teamScores[BG_TEAM_ALLIANCE]);
    states.emplace_back(BG_TG_WS_SCORE_HORDE, m_teamScores[BG_TEAM_HORDE]);
    states.emplace_back(BG_TG_WS_SCORE_MAX, BG_TG_MAX_SCORE);
    states.emplace_back(BG_TG_WS_BASES_ALLIANCE, GetNodesCount(ALLIANCE));
    states.emplace_back(BG_TG_WS_BASES_HORDE, GetNodesCount(HORDE));

    for (uint8 node = 0; node < BG_TG_NODES_MAX; ++node)
        for (Team const team : { TEAM_NONE, HORDE, ALLIANCE })
            states.emplace_back(GetNodeIconState(node, team), m_nodeOwner[node] == team);

    states.emplace_back(BG_TG_WS_BAR_SHOWN, 0);
    states.emplace_back(BG_TG_WS_BAR_VALUE, BG_TG_BAR_START);
    states.emplace_back(BG_TG_WS_BAR_NEUTRAL, BG_TG_BAR_NEUTRAL);
}

// "S2C_SCOREBOARD;<ended>;<winner>;<battleground>;<players>", a player being "name|...|captures" with the captures
// in the seventh field. The client counts players that are not listed as having none.
void BattleGroundTG::SendScoreboard(Player* player) const
{
    std::string players;
    for (auto const& itr : m_playerScores)
    {
        uint32 const captures = static_cast<BattleGroundTGScore const*>(itr.second)->flagCaptures;
        if (!captures)
            continue;

        std::string name;
        if (!sObjectMgr.GetPlayerNameByGUID(itr.first, name))
            continue;

        if (!players.empty())
            players += ':';
        players += name + "|0|0|0|0|0|" + std::to_string(captures);
    }

    player->SendAddonMessage("TW_BG", "S2C_SCOREBOARD;" + std::to_string(GetStatus() == STATUS_WAIT_LEAVE ? 1 : 0) + ";" +
                             std::to_string(uint32(GetWinner())) + ";" + std::to_string(uint32(GetTypeID())) + ";" + players);
}
