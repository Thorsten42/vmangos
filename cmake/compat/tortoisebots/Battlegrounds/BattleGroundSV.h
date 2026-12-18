#pragma once
// Sunnyglade Valley as the module's battleground tactics read it: the node banners, node world states and the
// positions, with the values of the other core's header. The battleground class itself is not here (mod-sunnyglade
// keeps its own): the stub reports the generals phase as not active, so the module's tactics go for the nodes.
// To be forwarded later to mod-sunnyglade.

#include "Common.h"
#include "SharedDefines.h"
#include "Battlegrounds/BattleGround.h"

enum BG_SV_BattlegroundNodes
{
    BG_SV_HUMAN_TOWER = 0,
    BG_SV_ORC_TOWER = 1,
    BG_SV_HERALD_POINT = 2,

    BG_SV_DYNAMIC_NODES_COUNT = 3,                  // dynamic nodes that can be captured
};

enum BG_SV_ObjectTypes
{
    BG_SV_OBJECTID_BANNER_0 = 180087,               // Neutral Banner
    BG_SV_OBJECTID_BANNER_A = 180058,
    BG_SV_OBJECTID_BANNER_CONT_A = 180059,
    BG_SV_OBJECTID_BANNER_H = 180060,
    BG_SV_OBJECTID_BANNER_CONT_H = 180061,
};

enum BG_SV_NodeStatus
{
    BG_SV_NODE_TYPE_NEUTRAL = 0,
    BG_SV_NODE_TYPE_CONTESTED = 1,
    BG_SV_NODE_STATUS_ALLY_CONTESTED = 1,
    BG_SV_NODE_STATUS_HORDE_CONTESTED = 2,
    BG_SV_NODE_TYPE_OCCUPIED = 3,
    BG_SV_NODE_STATUS_ALLY_OCCUPIED = 3,
    BG_SV_NODE_STATUS_HORDE_OCCUPIED = 4
};

const uint32 BG_SV_NodeWorldStates[3] = { 2534, 2539, 2544 };

const Position BG_SV_NodePositions[BG_SV_DYNAMIC_NODES_COUNT] =
{
    {1661.94f, 307.334f, 143.662f, 1.798f},         // human tower
    {1013.34f, 249.37f, 117.43f, 4.76f},            // orc tower
    {1315.50f, 266.75f, 75.96f, 4.8f},              // herald point
};

const Position BG_SV_LeaderPos[2] =
{
    {1673.8f, 423.3f, 114.9f, 4.66f},
    {968.35f, 175.64f, 100.5f, 0.55f},
};

class BattleGroundSV : public BattleGround
{
public:
    bool IsGeneralsActive() { return false; }
};
