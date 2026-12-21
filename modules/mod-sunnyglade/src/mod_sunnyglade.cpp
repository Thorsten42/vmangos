// SPDX-License-Identifier: GPL-2.0-or-later
// Sunnyglade Valley (battleground type 5, map 27): two towers and a herald point, Time Sparks turned in
// at the herald, NPC skirmishes over the valley and the two leaders as the final fight. The core gives
// the type registry (BattleGroundMgr::RegisterBattleGroundType, BattlegroundScript::CreateBattleground),
// the banner click for a registered type and the premature finish winner (MCM_HOOK_BG_PREMATURE_WINNER);
// this module is the battleground itself and the creature scripts npc_sv_*.
#include "scriptPCH.h"
#include "Config/Config.h"
#include "BattleGround.h"
#include "BattleGroundMgr.h"
#include "HonorMgr.h"
#include "Language.h"
#include "ObjectAccessor.h"
#include "ScriptObjects.h"
#include "World.h"
#include "WorldStates.h"
#include "Mcm/McmExtensions.h"
#include "Mcm/McmHooks.h"
#include <atomic>
#include <sstream>
#include <cmath>

namespace mod_sunnyglade
{
    BattleGroundTypeId const BATTLEGROUND_SV = BattleGroundTypeId(5);
    BattleGroundQueueTypeId const BATTLEGROUND_QUEUE_SV = BattleGroundQueueTypeId(5);
    uint32 const MAP_SUNNYGLADE = 27;
    HolidayIds const HOLIDAY_CALL_TO_ARMS_SV = HolidayIds(287);

    // the spark count that starts the final fight (mod-sunnyglade.MaxSparks)
    std::atomic<uint32> g_maxSparks(100);

    // mangos_string rows
    enum
    {
        LANG_BG_SV_START_ONE_MINUTE         = 10051,
        LANG_BG_SV_START_HALF_MINUTE        = 10052,
        LANG_BG_SV_HAS_BEGUN                = 10053,
        LANG_BG_SV_NODE_TAKEN               = 10054,
        LANG_BG_SV_NODE_DEFENDED            = 10055,
        LANG_BG_SV_NODE_ASSAULTED           = 10056,
        LANG_BG_SV_NODE_CLAIMED             = 10057,
        LANG_BG_SV_DEFEAT_TEXT              = 10058,
        LANG_BG_SV_END_TEXT                 = 10059,
        LANG_BG_SV_SUMMON_DRAGON            = 10060,
        LANG_BG_SV_HUMAN_TOWER              = 10061,
        LANG_BG_SV_ORC_TOWER                = 10062,
        LANG_BG_SV_HERALD_POINT             = 10063,
    };

    enum BG_SV_BattlegroundNodes
    {
        BG_SV_HUMAN_TOWER = 0,
        BG_SV_ORC_TOWER = 1,
        BG_SV_HERALD_POINT = 2,

        BG_SV_DYNAMIC_NODES_COUNT = 3,                    // dynamic nodes that can be captured
    };

    enum BG_SV_ObjectTypes
    {
        BG_SV_OBJECTID_BANNER_0 = 180087,       // Neutral Banner
        BG_SV_OBJECTID_BANNER_A = 180058,
        BG_SV_OBJECTID_BANNER_CONT_A = 180059,
        BG_SV_OBJECTID_BANNER_H = 180060,
        BG_SV_OBJECTID_BANNER_CONT_H = 180061,
        BG_SV_OBJECTID_FLAG_STAND = 2000381,
    };

    enum BG_SV_BuffObjects
    {
        BG_SV_OBJECTID_SPEEDBUFF = 179871,
        BG_SV_OBJECTID_REGENBUFF = 179904,
        BG_SV_OBJECTID_BERSERKERBUFF = 179905,
        BG_SV_OBJECTID_CHEST = 179311,
    };

    enum BG_SV_ObjectType
    {
        // banners[5] * 3
        BG_SV_OBJECT_BANNER_NEUTRAL   = 0,
        BG_SV_OBJECT_BANNER_CONT_A    = 1,
        BG_SV_OBJECT_BANNER_CONT_H    = 2,
        BG_SV_OBJECT_BANNER_ALLY      = 3,
        BG_SV_OBJECT_BANNER_HORDE     = 4,
        // flagstands * 3
        BG_SV_OBJECT_BANNER_FLAGSTAND = 15,
        // buffs[3] * 6
        BG_SV_OBJECT_SPEEDBUFF        = 18,
        BG_SV_OBJECT_REGENBUFF        = 19,
        BG_SV_OBJECT_BERSERKBUFF      = 20,
        // chest * 6
        BG_SV_OBJECT_CHEST            = 36,
        // 2 gates possible
        BG_SV_OBJECT_MAX              = 42
    };

    enum BG_SV_CreatureType
    {
        BG_SV_CREATURE_SPIRITGUIDE_A   = 0,
        BG_SV_CREATURE_SPIRITGUIDE_H   = 1,
        BG_SV_CREATURE_HERALD          = 2,
        BG_SV_CREATURE_DRAGON          = 3,
        BG_SV_CREATURE_HUMAN_LEADER    = 4,
        BG_SV_CREATURE_ORC_LEADER      = 5,
        BG_SV_CREATURE_TOWER_GUARDS_A  = 6,
        BG_SV_CREATURE_TOWER_GUARDS_H  = 11,
        BG_SV_CREATURE_LEADER_GUARDS_A = 16,
        BG_SV_CREATURE_LEADER_GUARDS_H = 22,
        BG_SV_CREATURE_HUMAN_ARMY      = 28,
        BG_SV_CREATURE_ORC_ARMY        = 68,
        BG_SV_CREATURE_MAX             = 108
    };

    // bit 23 of the aura interrupt flags: removed by entering PvP combat (no name in the core)
    uint32 const AURA_INTERRUPT_ENTER_PVP_COMBAT_CANCELS = 0x00800000;

    enum BG_SV_Timers
    {
        BG_SV_FLAG_CAPTURING_TIME = 60000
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

    enum BG_SV_WorldStates
    {
        BG_SV_SPARKS_COUNT_ALLIANCE = 2530,
        BG_SV_SPARKS_COUNT_HORDE = 2531,
    };

    uint32 const BG_SV_NodeWorldStates[3] = { 2534, 2539, 2544 };

    enum BG_SV_NPC
    {
        NPC_HERALD = 13760,

        NPC_MARSHAL_GREYWALL = 93000,
        NPC_HUMAN_FOOTMAN = 93001,
        NPC_HUMAN_ARCHER = 93002,
        NPC_HUMAN_CONJURER = 93003,
        NPC_HUMAN_CLERIC = 93004,

        NPC_WARLORD_BLACKSKULL = 93005,
        NPC_ORC_GRUNT = 93006,
        NPC_ORC_SPEARMAN = 93007,
        NPC_ORC_NECROLYTE = 93008,
        NPC_ORC_WARLOCK = 93009,

        NPC_SPIRIT_GUIDE_A = 13116,
        NPC_SPIRIT_GUIDE_H = 13117,
    };

    enum BG_SV_Sounds
    {
        BG_SV_SOUND_NODE_CLAIMED = 8192,
        BG_SV_SOUND_NODE_CAPTURED_ALLIANCE = 8173,
        BG_SV_SOUND_NODE_CAPTURED_HORDE = 8213,
        BG_SV_SOUND_NODE_ASSAULTED_ALLIANCE = 8212,
        BG_SV_SOUND_NODE_ASSAULTED_HORDE = 8174,
    };

    enum BG_SV_Spells
    {
        SV_SPELL_NORTH_TOWER = 45925,
        SV_SPELL_SOUTH_TOWER = 45926,
    };

    enum BG_SV_Items
    {
        ITEM_FLICKERING_TIME_SPARK = 81390,
        ITEM_VAMPIRE_HEART = 50244,
        ITEM_CRYSTAL_OF_VENGEANCE = 50245,
        ITEM_CONCENTRATED_POWER_OF_WILL = 50246,
        ITEM_SUPERCONDUCTING_MAGNET = 50247,
        ITEM_BLACK_WIDOW_EGGS = 50248,
    };

    enum BG_SV_Locations
    {
        SV_BASE_HUMAN = 130,
        SV_BASE_ORC = 131,
        SV_GRAVEYARD_HUMAN = 132,
        SV_GRAVEYARD_ORC = 133,
    };

    enum
    {
        FACTION_TIMEWARDENS = 1007,         // the reputation of the valley

        // quests to kill the mini bosses, given anew in every match
        QUEST_SV_MINI_BOSS_1 = 1140820,
        QUEST_SV_MINI_BOSS_2 = 140821,

        CHEST_RESPAWN_DELAY = 10 * MINUTE,  // seconds
    };

    struct SVPosition
    {
        float x, y, z, o;
    };

    SVPosition const BG_SV_NodePositions[BG_SV_DYNAMIC_NODES_COUNT] =
    {
        {1661.94f, 307.334f, 143.662f, 1.798f},         // human tower
        {1013.34f, 249.37f, 117.43f, 4.76f},            // orc tower
        {1315.50f, 266.75f, 75.96f, 4.8f},              // herald point
    };

    uint8 const BG_SV_CaptureNodesSparkTicks[3] = { 0, 1, 2 };

    SVPosition const BG_SV_BuffPositions[6] =
    {
        {1632.22f, 143.54f, 104.7f, 0.79f},  // tree
        {1356.95f, -117.16f, 103.5f, 1.19f}, // mine
        {1240.48f, 178.16f, 67.6f, 3.98f},   // stables
        {1077.14f, 412.6f, 93.7f, 5.38f},    // well
        {1324.09f, 578.5f, 105.2f, 3.95f},   // mine 2
        {1444.28f, 306.99f, 71.9f, 0.23f},   // wind
    };

    SVPosition const BG_SV_HeraldPos = { 1318.8f, 255.87f, 75.6f, 1.68f };

    SVPosition const BG_SV_SpiritGuidePos[2] =
    {
        {1697.1f, 504.9f, 122.9f, 0.7f},                 // human graveyard
        {926.7f, 77.4f, 129.7f, 0.5f}                    // orc graveyard
    };

    SVPosition const BG_SV_TowerGuardsPos[2][5] =
    {
        {
            {1683.88f, 310.95f, 108.7f, 0.02f},
            {1683.14f, 321.88f, 108.7f, 0.07f},
            {1658.05f, 322.5f, 143.9f, 1.77f},
            {1652.53f, 312.7f, 143.9f, 3.4f},
            {1667.07f, 316.8f, 143.9f, 0.18f}
        },
        {
            {1003.6f, 250.1f, 96.0f, 1.7f},
            {1011.9f, 251.16f, 96.0f, 1.7f},
            {1015.3f, 241.0f, 111.0f, 4.8f},
            {1012.47f, 257.9f, 117.5f, 1.6f},
            {1014.05f, 240.2f, 117.5f, 4.8f}
        }
    };

    SVPosition const BG_SV_LeaderPos[2]
    {
        {1673.8f, 423.3f, 114.9f, 4.66f},
        {968.35f, 175.64f, 100.5f, 0.55f},
    };

    struct NPCData
    {
        uint32 entry = 0;
        float x = 0.0f;
        float y = 0.0f;
        float z = 0.0f;
        float o = 0.0f;
    };

    NPCData const BG_SV_LeaderGuardsPos[2][6] =
    {
        // footman, conjurer, cleric
        {
            {NPC_HUMAN_FOOTMAN, 1678.05f, 422.08f, 115.0f, 4.66f},
            {NPC_HUMAN_FOOTMAN, 1669.69f, 422.52f, 115.0f, 4.66f},
            {NPC_HUMAN_CONJURER, 1679.98f, 424.64f, 115.0f, 4.66f},
            {NPC_HUMAN_CONJURER, 1668.3f, 425.0f, 115.0f, 4.66f},
            {NPC_HUMAN_CLERIC, 1676.1f, 424.46f, 115.0f, 4.66f},
            {NPC_HUMAN_CLERIC, 1671.1f, 424.5f, 115.0f, 4.66f}
        },
        // grunt, warlock, necrolyte
        {
            {NPC_ORC_GRUNT, 967.55f, 178.71f, 100.5f, 0.55f},
            {NPC_ORC_GRUNT, 970.25f, 172.6f, 100.5f, 0.55f},
            {NPC_ORC_WARLOCK, 970.45f, 169.9f, 100.5f, 0.55f},
            {NPC_ORC_WARLOCK, 964.44f, 179.4f, 100.5f, 0.55f},
            {NPC_ORC_NECROLYTE, 965.9f, 177.0f, 100.5f, 0.55f},
            {NPC_ORC_NECROLYTE, 967.8f, 173.0f, 100.5f, 0.55f}
        }
    };

    SVPosition const BG_SV_FightPos[2][40] =
    {
        {
            { 1089.871948f, 372.608307f, 91.255173f, 5.754815f },
            { 1081.790649f, 404.379578f, 92.567368f, 5.267868f },
            { 1084.334106f, 439.242340f, 91.942886f, 4.985120f },
            { 1042.665649f, 395.495087f, 94.316727f, 3.956248f },
            { 989.172241f, 255.421692f, 95.693085f, 4.674886f },
            { 976.175293f, 211.822861f, 96.586990f, 4.439268f },
            { 1234.576660f, 202.980011f, 65.979385f, 4.351304f },
            { 1256.719849f, 165.886093f, 66.571434f, 3.817233f },
            { 1268.657959f, 131.205658f, 70.258514f, 1.814472f },
            { 1273.959351f, 138.282730f, 69.222992f, 0.923045f },
            { 1403.285034f, 197.126740f, 64.125320f, 5.610307f },
            { 1350.325684f, 242.668793f, 64.319946f, 1.942497f },
            { 1313.840454f, 263.703461f, 75.824715f, 4.825696f },
            { 1419.615356f, 343.403198f, 71.202370f, 2.226024f },
            { 1434.250610f, 301.345276f, 70.590858f, 1.025943f },
            { 1295.766602f, 267.966095f, 63.743332f, 2.702769f },
            { 1256.202637f, 282.512848f, 64.326279f, 2.812725f },
            { 1229.005371f, 300.379425f, 67.581604f, 2.569251f },
            { 1196.940552f, 324.518341f, 73.066986f, 2.518986f },
            { 1168.967041f, 340.266937f, 79.776794f, 2.613233f },
            { 1136.969482f, 355.691345f, 84.055824f, 2.707481f },
            { 1275.016113f, 507.645355f, 103.673340f, 0.584551f },
            { 1304.102539f, 489.817963f, 98.785088f, 5.501150f },
            { 1322.966553f, 513.243347f, 104.263680f, 1.292985f },
            { 1396.675903f, 385.845337f, 79.164177f, 5.743834f },
            { 1526.267212f, 96.045013f, 96.623749f, 5.577320f },
            { 1554.320923f, 107.403976f, 100.069595f, 0.370126f },
            { 1588.575073f, 122.741158f, 100.417450f, 0.044187f },
            { 1604.986938f, 104.659576f, 100.415154f, 4.827269f },
            { 1587.302246f, 81.621399f, 100.248505f, 3.354648f },
            { 1649.818604f, 169.488495f, 104.880051f, 1.079350f },
            { 1672.687988f, 208.792633f, 106.256439f, 1.102126f },
            { 1692.544922f, 251.684601f, 107.606331f, 1.212867f },
            { 1702.531372f, 300.295074f, 108.806625f, 1.586717f },
            { 1688.246094f, 401.499725f, 115.054756f, 1.478332f },
            { 1651.893433f, 437.606110f, 113.888535f, 1.890666f },
            { 1417.227539f, -31.152784f, 100.150642f, 3.192072f },
            { 1376.570557f, -13.058056f, 98.066856f, 2.830003f },
            { 1343.113647f, -53.676384f, 102.391373f, 4.619922f },
            { 1309.177124f, -33.359138f, 100.106384f, 2.956449f },
        },
        {
            { 1090.377319f, 373.794861f, 91.255173f, 5.754815f },
            { 1082.513062f, 404.985931f, 92.567368f, 5.267868f },
            { 1085.305908f, 440.242828f, 91.942886f, 4.985120f },
            { 1041.461060f, 398.127411f, 94.316727f, 3.956248f },
            { 991.187622f, 257.690887f, 95.693085f, 4.674886f },
            { 976.274109f, 211.861252f, 96.586990f, 4.439268f },
            { 1235.866089f, 203.982040f, 65.979385f, 4.351304f },
            { 1256.774170f, 166.367798f, 66.571434f, 3.817233f },
            { 1266.751831f, 132.285156f, 70.258514f, 1.814472f },
            { 1273.189087f, 139.101990f, 69.222992f, 0.923045f },
            { 1402.651367f, 197.308578f, 64.125320f, 5.610307f },
            { 1350.300903f, 243.449005f, 64.319946f, 1.942497f },
            { 1314.067383f, 264.214844f, 75.824715f, 4.825696f },
            { 1414.283813f, 349.298706f, 71.202370f, 2.226024f },
            { 1437.535156f, 304.852814f, 70.590858f, 1.025943f },
            { 1291.414673f, 273.871490f, 63.743332f, 2.702769f },
            { 1256.476685f, 288.602509f, 64.326279f, 2.812725f },
            { 1232.650635f, 302.517303f, 67.581604f, 2.569251f },
            { 1196.746460f, 325.492401f, 73.066986f, 2.518986f },
            { 1172.995605f, 343.229523f, 79.776794f, 2.613233f },
            { 1134.821533f, 357.254547f, 84.055824f, 2.707481f },
            { 1274.604248f, 507.848846f, 103.673340f, 0.584551f },
            { 1304.026123f, 489.821991f, 98.785088f, 5.501150f },
            { 1322.681641f, 513.404297f, 104.263680f, 1.292985f },
            { 1392.957520f, 388.720612f, 79.164177f, 5.743834f },
            { 1529.335205f, 99.281876f, 96.623749f, 5.577320f },
            { 1549.278320f, 112.652344f, 100.069595f, 0.370126f },
            { 1590.085693f, 123.791809f, 100.417450f, 0.044187f },
            { 1605.776978f, 106.861557f, 100.415154f, 4.827269f },
            { 1587.540894f, 81.830276f, 100.248505f, 3.354648f },
            { 1649.874756f, 172.911682f, 104.880051f, 1.079350f },
            { 1676.329956f, 213.055725f, 106.256439f, 1.102126f },
            { 1692.684570f, 251.742859f, 107.606331f, 1.212867f },
            { 1703.002808f, 300.449127f, 108.806625f, 1.586717f },
            { 1691.393677f, 406.502106f, 115.054756f, 1.478332f },
            { 1652.160889f, 438.454468f, 113.888535f, 1.890666f },
            { 1417.064453f, -30.271542f, 100.150642f, 3.192072f },
            { 1375.353149f, -8.266575f, 98.066856f, 2.830003f },
            { 1343.197266f, -53.644531f, 102.391373f, 4.619922f },
            { 1310.082275f, -33.152271f, 100.106384f, 2.956449f },
        }
    };

    struct BG_SV_BannerTimer
    {
        uint32 timer = 0;
        uint8 type = 0;
        uint8 teamIndex = 0;
    };

    class BattleGroundSVScore : public BattleGroundScore
    {
    };

    // ---------------------------------------------------------------------------------------------
    // the battleground

    class BattleGroundSV : public BattleGround
    {
        public:
            BattleGroundSV()
            {
                Init();
            }

            BattleGroundSV(BattleGroundSV const& other) : BattleGround(other)
            {
                Init();
            }

            uint32 GetTeamSparks(TeamId team) const { return m_resources[team]; }
            bool IsGeneralsActive() const { return m_generalsActive; }

            Team GetWinningTeam() const
            {
                uint32 hordeSparks = GetTeamSparks(TEAM_HORDE);
                uint32 allianceSparks = GetTeamSparks(TEAM_ALLIANCE);

                if (hordeSparks == allianceSparks)
                    return TEAM_NONE;

                return hordeSparks > allianceSparks ? HORDE : ALLIANCE;
            }

            Team GetHeraldControlledTeam() const
            {
                uint8 nodeStatus = m_nodes[BG_SV_HERALD_POINT];

                if (nodeStatus == BG_SV_NODE_STATUS_ALLY_OCCUPIED)
                    return ALLIANCE;
                else if (nodeStatus == BG_SV_NODE_STATUS_HORDE_OCCUPIED)
                    return HORDE;

                return TEAM_NONE;
            }

            void SendStartMessage(int32 textId) override
            {
                if (textId)
                    SendMessageToAll(textId, CHAT_MSG_BG_SYSTEM_NEUTRAL);
            }

            void Update(uint32 diff) override
            {
                if (GetStatus() == STATUS_IN_PROGRESS)
                {
                    uint8 controlledNodesCount[BG_TEAMS_COUNT] = { 0, 0 };

                    for (uint8 node = 0; node < BG_SV_DYNAMIC_NODES_COUNT; ++node)
                    {
                        // 2 sec delay to spawn new banner instead previous despawned one
                        if (m_bannerTimers[node].timer)
                        {
                            if (m_bannerTimers[node].timer > diff)
                                m_bannerTimers[node].timer -= diff;
                            else
                            {
                                m_bannerTimers[node].timer = 0;
                                CreateBanner(node, m_bannerTimers[node].type, m_bannerTimers[node].teamIndex, false);
                            }
                        }

                        // 1-minute to occupy a tower from contested state
                        if (m_nodeTimers[node])
                        {
                            if (m_nodeTimers[node] > diff)
                                m_nodeTimers[node] -= diff;
                            else
                            {
                                m_nodeTimers[node] = 0;
                                // Change from contested to occupied !
                                uint8 teamIndex = m_nodes[node] - 1;
                                m_prevNodes[node] = m_nodes[node];
                                m_nodes[node] += 2;
                                // burn current contested banner
                                DelBanner(node, BG_SV_NODE_TYPE_CONTESTED, teamIndex);
                                // create new occupied banner
                                CreateBanner(node, BG_SV_NODE_TYPE_OCCUPIED, teamIndex, true);
                                NodeOccupied(node, (teamIndex == 0) ? ALLIANCE : HORDE);

                                bool isBGWeekend = BattleGroundMgr::IsBgWeekend(GetTypeID());
                                RewardBonusHonorToTeam(isBGWeekend ? 7 : 4, (teamIndex == BG_TEAM_ALLIANCE) ? ALLIANCE : HORDE, 0);

                                UpdateNodeWorldState(node);

                                // Message to chatlog
                                if (teamIndex == 0)
                                {
                                    SendMessage2ToAll(LANG_BG_SV_NODE_TAKEN, CHAT_MSG_BG_SYSTEM_ALLIANCE, nullptr, LANG_BG_ALLY, GetTowerNameId(node));
                                    PlaySoundToAll(BG_SV_SOUND_NODE_CAPTURED_ALLIANCE);
                                }
                                else
                                {
                                    SendMessage2ToAll(LANG_BG_SV_NODE_TAKEN, CHAT_MSG_BG_SYSTEM_HORDE, nullptr, LANG_BG_HORDE, GetTowerNameId(node));
                                    PlaySoundToAll(BG_SV_SOUND_NODE_CAPTURED_HORDE);
                                }
                            }
                        }

                        if (node >= BG_SV_HERALD_POINT)
                            continue;

                        if (uint32 buffSpell = GetAuraForTower(node))
                        {
                            switch (m_nodes[node])
                            {
                                case BG_SV_NODE_STATUS_ALLY_OCCUPIED:
                                    ApplyTowerBuffOnTeam(buffSpell, ALLIANCE);
                                    break;
                                case BG_SV_NODE_STATUS_HORDE_OCCUPIED:
                                    ApplyTowerBuffOnTeam(buffSpell, HORDE);
                                    break;
                            }
                        }

                        for (uint8 team = 0; team < BG_TEAMS_COUNT; ++team)
                            if (m_nodes[node] == team + BG_SV_NODE_TYPE_OCCUPIED)
                                ++controlledNodesCount[team];
                    }

                    // Accumulate sparks
                    for (uint8 team = 0; team < BG_TEAMS_COUNT; ++team)
                    {
                        uint8 nodesCount = controlledNodesCount[team];

                        if (!nodesCount)
                            continue;

                        m_lastTick[team] += diff;

                        if (m_lastTick[team] > 1 * MINUTE * IN_MILLISECONDS)
                        {
                            m_lastTick[team] -= 1 * MINUTE * IN_MILLISECONDS;
                            AddTeamSparks((TeamId)team, BG_SV_CaptureNodesSparkTicks[nodesCount]);
                        }
                    }
                }

                // Execute this at the end, since it can delete the BattleGround object!
                BattleGround::Update(diff);
            }

            void StartingEventCloseDoors() override
            {
                // despawn all banners
                for (uint8 i = 0; i < BG_SV_DYNAMIC_NODES_COUNT; ++i)
                {
                    for (uint8 j = 0; j < 5; j++)
                        SpawnObject(BG_SV_OBJECT_BANNER_NEUTRAL + j + (i * 5), RESPAWN_NEVER);
                }
                // despawn all buffs
                for (uint8 i = 0; i < 6; ++i)
                {
                    for (uint8 j = 0; j < 3; j++)
                        SpawnObject(BG_SV_OBJECT_SPEEDBUFF + j + (i * 3), RESPAWN_NEVER);
                }
                // despawn all chests
                for (uint8 i = 0; i < 6; ++i)
                    SpawnObject(BG_SV_OBJECT_CHEST + i, RESPAWN_NEVER);
            }

            void StartingEventOpenDoors() override
            {
                OpenDoorEvent(BG_EVENT_DOOR);

                for (auto const& itr : GetPlayers())
                {
                    if (Player* plr = sObjectMgr.GetPlayer(itr.first))
                        plr->SetRooted(false);
                }

                // spawn neutral banners
                for (uint8 banner = BG_SV_OBJECT_BANNER_NEUTRAL, i = 0; i < BG_SV_DYNAMIC_NODES_COUNT; banner += 5, ++i)
                    SpawnObject(banner, RESPAWN_IMMEDIATELY);

                // spawn chests
                for (uint8 i = 0; i < 6; ++i)
                    SpawnObject(BG_SV_OBJECT_CHEST + i, RESPAWN_IMMEDIATELY);
            }

            void AddPlayer(Player* plr) override
            {
                BattleGround::AddPlayer(plr);

                //create score and add it to map, default values are set in constructor
                BattleGroundSVScore* sc = new BattleGroundSVScore;
                m_playerScores[plr->GetObjectGuid()] = sc;

                if (GetStatus() != STATUS_IN_PROGRESS)
                    plr->SetRooted(true);

                auto RemoveQuestFromPlayer = [](Player* player, uint32 entry)
                {
                    player->RemoveQuest(entry);
                    player->SetQuestStatus(entry, QUEST_STATUS_NONE);
                    player->getQuestStatusMap()[entry].m_rewarded = false;
                };

                // reset quests to kill mini bosses
                RemoveQuestFromPlayer(plr, QUEST_SV_MINI_BOSS_1);
                RemoveQuestFromPlayer(plr, QUEST_SV_MINI_BOSS_2);
            }

            void HandleKillUnit(Creature* creature, Player* /*killer*/) override
            {
                if (GetStatus() != STATUS_IN_PROGRESS)
                    return;

                // Kill one leader
                if (creature->GetEntry() == NPC_MARSHAL_GREYWALL)
                    EndBattleGround(HORDE);
                else if (creature->GetEntry() == NPC_WARLORD_BLACKSKULL)
                    EndBattleGround(ALLIANCE);
            }

            bool SetupBattleGround() override
            {
                /*banners*/
                for (uint8 i = 0; i < BG_SV_DYNAMIC_NODES_COUNT; ++i)
                {
                    SVPosition const& p = BG_SV_NodePositions[i];
                    float const r2 = sin(p.o / 2), r3 = cos(p.o / 2);
                    if (!AddObject(BG_SV_OBJECT_BANNER_NEUTRAL + i * 5, BG_SV_OBJECTID_BANNER_0, p.x, p.y, p.z, p.o, 0, 0, r2, r3)
                        || !AddObject(BG_SV_OBJECT_BANNER_CONT_A + i * 5, BG_SV_OBJECTID_BANNER_CONT_A, p.x, p.y, p.z, p.o, 0, 0, r2, r3)
                        || !AddObject(BG_SV_OBJECT_BANNER_CONT_H + i * 5, BG_SV_OBJECTID_BANNER_CONT_H, p.x, p.y, p.z, p.o, 0, 0, r2, r3)
                        || !AddObject(BG_SV_OBJECT_BANNER_ALLY + i * 5, BG_SV_OBJECTID_BANNER_A, p.x, p.y, p.z, p.o, 0, 0, r2, r3)
                        || !AddObject(BG_SV_OBJECT_BANNER_HORDE + i * 5, BG_SV_OBJECTID_BANNER_H, p.x, p.y, p.z, p.o, 0, 0, r2, r3))
                    {
                        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "BatteGroundSV: Failed to spawn banners. Battleground not created!");
                        return false;
                    }
                }
                /*flagstands*/
                for (uint8 i = 0; i < BG_SV_DYNAMIC_NODES_COUNT; ++i)
                {
                    SVPosition const& p = BG_SV_NodePositions[i];
                    if (!AddObject(BG_SV_OBJECT_BANNER_FLAGSTAND + i, BG_SV_OBJECTID_FLAG_STAND, p.x, p.y, p.z, p.o, 0, 0, sin(p.o / 2), cos(p.o / 2)))
                    {
                        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "BatteGroundSV: Failed to spawn flag stands. Battleground not created!");
                        return false;
                    }
                }
                /*chests*/
                for (uint8 i = 0; i < 6; ++i)
                {
                    SVPosition const& p = BG_SV_BuffPositions[i];
                    if (!AddObject(BG_SV_OBJECT_CHEST + i, BG_SV_OBJECTID_CHEST, p.x, p.y, p.z, p.o, 0, 0, sin(p.o / 2), cos(p.o / 2)))
                    {
                        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "BatteGroundSV: Failed to spawn chests. Battleground not created!");
                        return false;
                    }
                }
                /*spiritguides*/
                if (!AddCreature(NPC_SPIRIT_GUIDE_A, BG_SV_CREATURE_SPIRITGUIDE_A, BG_SV_SpiritGuidePos[0])
                    || !AddCreature(NPC_SPIRIT_GUIDE_H, BG_SV_CREATURE_SPIRITGUIDE_H, BG_SV_SpiritGuidePos[1]))
                {
                    sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "BatteGroundSV: Failed to spawn spiritguides. Battleground not created!");
                    return false;
                }
                /*herald*/
                Creature* herald = AddCreature(NPC_HERALD, BG_SV_CREATURE_HERALD, BG_SV_HeraldPos);
                if (!herald)
                {
                    sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "BatteGroundSV: Failed to spawn herald. Battleground not created!");
                    return false;
                }
                herald->SetFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);

                /*skirmishes (NPC fights)*/
                SetupSkirmishes();

                return true;
            }

            void Reset() override
            {
                //call parent's class reset
                BattleGround::Reset();

                for (uint32 i = 0; i < BG_TEAMS_COUNT; ++i)
                {
                    m_teamScores[i] = 0;
                    m_lastTick[i] = 0;
                    m_resources[i] = 0;
                }

                for (uint8 i = 0; i < BG_SV_DYNAMIC_NODES_COUNT; ++i)
                {
                    m_nodes[i] = 0;
                    m_prevNodes[i] = 0;
                    m_nodeTimers[i] = 0;
                    m_bannerTimers[i].timer = 0;
                }

                m_generalsActive = false;

                for (uint8 i = 0; i < BG_SV_CREATURE_MAX; ++i)
                    if (m_bgCreatures[i])
                        DelCreature(i);
            }

            void EndBattleGround(Team winner) override
            {
                Team loser = (winner == ALLIANCE) ? HORDE : ALLIANCE;

                // rewards
                bool isBGWeekend = BattleGroundMgr::IsBgWeekend(GetTypeID());
                RewardReputationToTeam(FACTION_TIMEWARDENS, isBGWeekend ? 150 : 75, winner);
                RewardBonusHonorToTeam(isBGWeekend ? 150 : 75, winner, 0);
                RewardBonusHonorToTeam(isBGWeekend ? 80 : 40, loser, 0);

                BattleGround::EndBattleGround(winner);
            }

            void HandleKillPlayer(Player* player, Player* killer) override
            {
                if (GetStatus() != STATUS_IN_PROGRESS)
                    return;

                BattleGround::HandleKillPlayer(player, killer);

                // The core passes no killer when a creature kills the player.
                if (!killer)
                    return;

                player->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_SKINNABLE);

                auto TransferItem = [player, killer](uint32 itemId, uint32 minCount)
                {
                    // remove item from victim
                    uint32 itemCount = player->GetItemCount(itemId);
                    if (itemCount)
                        player->DestroyItemCount(itemId, itemCount, true);

                    // add item to killer
                    if (itemCount || minCount)
                    {
                        if (ItemPrototype const* pItem = sObjectMgr.GetItemPrototype(itemId))
                        {
                            uint32 color = ItemQualityColors[pItem->Quality];
                            std::ostringstream itemStr;
                            itemStr << "%s steals ";
                            itemStr << "|c" << std::hex << color << "|Hitem:" << std::to_string(pItem->ItemId) << ":0:0:0:0:0:0:0|h[" << pItem->Name1 << "]|h|r";
                            itemStr << " from $n.";
                            killer->MonsterTextEmote(itemStr.str().c_str(), player);
                        }
                        killer->AddItem(itemId, itemCount ? itemCount : minCount);
                    }
                };

                TransferItem(ITEM_FLICKERING_TIME_SPARK, 1);
                TransferItem(ITEM_VAMPIRE_HEART, 0);
                TransferItem(ITEM_CRYSTAL_OF_VENGEANCE, 0);
                TransferItem(ITEM_CONCENTRATED_POWER_OF_WILL, 0);
                TransferItem(ITEM_SUPERCONDUCTING_MAGNET, 0);
                TransferItem(ITEM_BLACK_WIDOW_EGGS, 0);
            }

            void EventPlayerClickedOnFlag(Player* source, GameObject* /*targetGo*/) override
            {
                if (GetStatus() != STATUS_IN_PROGRESS)
                    return;

                uint8 node = BG_SV_HUMAN_TOWER;
                while ((node < BG_SV_DYNAMIC_NODES_COUNT) && (!source->IsWithinDist3d(BG_SV_NodePositions[node].x, BG_SV_NodePositions[node].y, BG_SV_NodePositions[node].z, 10)))
                    ++node;

                // this means our player isn't close to any of banners - maybe cheater ??
                if (node == BG_SV_DYNAMIC_NODES_COUNT)
                    return;

                BattleGroundTeamIndex teamIndex = GetTeamIndexByTeamId(source->GetTeam());

                // Check if player really could use this banner, not cheated
                if (!(m_nodes[node] == 0 || teamIndex == m_nodes[node] % 2))
                    return;

                source->RemoveAurasWithInterruptFlags(AURA_INTERRUPT_ENTER_PVP_COMBAT_CANCELS);
                uint32 sound = 0;
                // If node is neutral, change to contested
                if (m_nodes[node] == BG_SV_NODE_TYPE_NEUTRAL)
                {
                    m_prevNodes[node] = m_nodes[node];
                    m_nodes[node] = teamIndex + 1;
                    // burn current neutral banner
                    DelBanner(node, BG_SV_NODE_TYPE_NEUTRAL, 0);
                    // create new contested banner
                    CreateBanner(node, BG_SV_NODE_TYPE_CONTESTED, teamIndex, true);
                    m_nodeTimers[node] = BG_SV_FLAG_CAPTURING_TIME;

                    UpdateNodeWorldState(node);

                    if (teamIndex == 0)
                        SendMessage2ToAll(LANG_BG_SV_NODE_CLAIMED, CHAT_MSG_BG_SYSTEM_ALLIANCE, source, GetTowerNameId(node), LANG_BG_ALLY);
                    else
                        SendMessage2ToAll(LANG_BG_SV_NODE_CLAIMED, CHAT_MSG_BG_SYSTEM_HORDE, source, GetTowerNameId(node), LANG_BG_HORDE);

                    sound = BG_SV_SOUND_NODE_CLAIMED;
                }
                // If node is contested
                else if ((m_nodes[node] == BG_SV_NODE_STATUS_ALLY_CONTESTED) || (m_nodes[node] == BG_SV_NODE_STATUS_HORDE_CONTESTED))
                {
                    // If last state is NOT occupied, change node to enemy-contested
                    if (m_prevNodes[node] < BG_SV_NODE_TYPE_OCCUPIED)
                    {
                        m_prevNodes[node] = m_nodes[node];
                        m_nodes[node] = teamIndex + BG_SV_NODE_TYPE_CONTESTED;
                        // burn current contested banner
                        DelBanner(node, BG_SV_NODE_TYPE_CONTESTED, !teamIndex);
                        // create new contested banner
                        CreateBanner(node, BG_SV_NODE_TYPE_CONTESTED, teamIndex, true);
                        m_nodeTimers[node] = BG_SV_FLAG_CAPTURING_TIME;

                        UpdateNodeWorldState(node);

                        if (teamIndex == BG_TEAM_ALLIANCE)
                            SendMessage2ToAll(LANG_BG_SV_NODE_ASSAULTED, CHAT_MSG_BG_SYSTEM_ALLIANCE, source, GetTowerNameId(node));
                        else
                            SendMessage2ToAll(LANG_BG_SV_NODE_ASSAULTED, CHAT_MSG_BG_SYSTEM_HORDE, source, GetTowerNameId(node));
                    }
                    // If contested, change back to occupied
                    else
                    {
                        m_prevNodes[node] = m_nodes[node];
                        m_nodes[node] = teamIndex + BG_SV_NODE_TYPE_OCCUPIED;
                        // burn current contested banner
                        DelBanner(node, BG_SV_NODE_TYPE_CONTESTED, !teamIndex);
                        // create new occupied banner
                        CreateBanner(node, BG_SV_NODE_TYPE_OCCUPIED, teamIndex, true);
                        m_nodeTimers[node] = 0;
                        NodeOccupied(node, (teamIndex == BG_TEAM_ALLIANCE) ? ALLIANCE : HORDE);

                        UpdateNodeWorldState(node);

                        if (teamIndex == BG_TEAM_ALLIANCE)
                            SendMessage2ToAll(LANG_BG_SV_NODE_DEFENDED, CHAT_MSG_BG_SYSTEM_ALLIANCE, source, GetTowerNameId(node));
                        else
                            SendMessage2ToAll(LANG_BG_SV_NODE_DEFENDED, CHAT_MSG_BG_SYSTEM_HORDE, source, GetTowerNameId(node));
                    }
                    sound = (teamIndex == TEAM_ALLIANCE) ? BG_SV_SOUND_NODE_ASSAULTED_ALLIANCE : BG_SV_SOUND_NODE_ASSAULTED_HORDE;
                }
                // If node is occupied, change to enemy-contested
                else
                {
                    m_prevNodes[node] = m_nodes[node];
                    m_nodes[node] = teamIndex + BG_SV_NODE_TYPE_CONTESTED;
                    // burn current occupied banner
                    DelBanner(node, BG_SV_NODE_TYPE_OCCUPIED, !teamIndex);
                    // create new contested banner
                    CreateBanner(node, BG_SV_NODE_TYPE_CONTESTED, teamIndex, true);
                    m_nodeTimers[node] = BG_SV_FLAG_CAPTURING_TIME;
                    NodeDeOccupied(node);

                    UpdateNodeWorldState(node);

                    if (teamIndex == BG_TEAM_ALLIANCE)
                        SendMessage2ToAll(LANG_BG_AB_NODE_ASSAULTED, CHAT_MSG_BG_SYSTEM_ALLIANCE, source, GetTowerNameId(node));
                    else
                        SendMessage2ToAll(LANG_BG_AB_NODE_ASSAULTED, CHAT_MSG_BG_SYSTEM_HORDE, source, GetTowerNameId(node));

                    sound = (teamIndex == TEAM_ALLIANCE) ? BG_SV_SOUND_NODE_ASSAULTED_ALLIANCE : BG_SV_SOUND_NODE_ASSAULTED_HORDE;
                }

                // If node is occupied again, send "X has taken the Y" msg.
                if (m_nodes[node] >= BG_SV_NODE_TYPE_OCCUPIED)
                {
                    if (teamIndex == BG_TEAM_ALLIANCE)
                        SendMessage2ToAll(LANG_BG_AB_NODE_TAKEN, CHAT_MSG_BG_SYSTEM_ALLIANCE, nullptr, LANG_BG_ALLY, GetTowerNameId(node));
                    else
                        SendMessage2ToAll(LANG_BG_AB_NODE_TAKEN, CHAT_MSG_BG_SYSTEM_HORDE, nullptr, LANG_BG_HORDE, GetTowerNameId(node));
                }

                PlaySoundToAll(sound);
            }

            void AddTeamSparks(TeamId team, uint32 count)
            {
                m_resources[team] += count;
                UpdateTeamSparks(team);

                if (IsGeneralsActive())
                {
                    if (Creature* pHumanLeader = GetBgMap()->GetCreature(m_allianceGeneralGuid))
                        UpdateGeneralHealth(pHumanLeader, GetTeamSparks(TEAM_ALLIANCE), GetTeamSparks(TEAM_HORDE));
                    if (Creature* pOrcLeader = GetBgMap()->GetCreature(m_hordeGeneralGuid))
                        UpdateGeneralHealth(pOrcLeader, GetTeamSparks(TEAM_HORDE), GetTeamSparks(TEAM_ALLIANCE));
                }
                else
                {
                    uint32 totalSparks = GetTeamSparks(TEAM_ALLIANCE) + GetTeamSparks(TEAM_HORDE);

                    if (totalSparks >= g_maxSparks)
                        StartFinalEvent();
                }
            }

            WorldSafeLocsEntry const* GetClosestGraveYard(Player* player) override
            {
                uint32 baseEntry = player->GetTeam() == ALLIANCE ? SV_BASE_HUMAN : SV_BASE_ORC;
                uint32 graveEntry = player->GetTeam() == ALLIANCE ? SV_GRAVEYARD_HUMAN : SV_GRAVEYARD_ORC;

                if (GetStatus() == STATUS_IN_PROGRESS)
                    return McmWorldSafeLocOnMap(graveEntry, MAP_SUNNYGLADE);

                return McmWorldSafeLocOnMap(baseEntry, MAP_SUNNYGLADE);
            }

            void FillInitialWorldStates(std::vector<std::pair<uint32, int32>>& states) override
            {
                // all node default states
                for (uint8 node = 0; node < BG_SV_DYNAMIC_NODES_COUNT; ++node)
                    FillInitialWorldState(states, BG_SV_NodeWorldStates[node], m_nodes[node] == 0);

                // node occupied states
                for (uint8 node = 0; node < BG_SV_DYNAMIC_NODES_COUNT; ++node)
                    for (uint8 i = 1; i < 5; ++i)
                        FillInitialWorldState(states, BG_SV_NodeWorldStates[node] + i, m_nodes[node] == i);

                // resources state
                FillInitialWorldState(states, BG_SV_SPARKS_COUNT_ALLIANCE, GetTeamSparks(TEAM_ALLIANCE));
                FillInitialWorldState(states, BG_SV_SPARKS_COUNT_HORDE, GetTeamSparks(TEAM_HORDE));
            }

        protected:
            void RemovePlayer(Player* plr, ObjectGuid /*guid*/) override
            {
                if (plr)
                {
                    uint32 sparkCount = plr->GetItemCount(ITEM_FLICKERING_TIME_SPARK);
                    plr->DestroyItemCount(ITEM_FLICKERING_TIME_SPARK, sparkCount, true, false, true);

                    plr->SetRooted(false);
                }
            }

        private:
            void Init()
            {
                m_startMessageIds[BG_STARTING_EVENT_FIRST] = LANG_BG_SV_START_ONE_MINUTE;
                m_startMessageIds[BG_STARTING_EVENT_SECOND] = LANG_BG_SV_START_HALF_MINUTE;
                m_startMessageIds[BG_STARTING_EVENT_THIRD] = 0;
                m_startMessageIds[BG_STARTING_EVENT_FOURTH] = LANG_BG_SV_HAS_BEGUN;

                m_startDelayTimes[BG_STARTING_EVENT_FIRST] = BG_START_DELAY_1M;
                m_startDelayTimes[BG_STARTING_EVENT_SECOND] = BG_START_DELAY_30S;
                m_startDelayTimes[BG_STARTING_EVENT_THIRD] = BattleGroundStartTimeIntervals(15000);
                m_startDelayTimes[BG_STARTING_EVENT_FOURTH] = BG_START_DELAY_NONE;

                m_bgObjects.assign(BG_SV_OBJECT_MAX, ObjectGuid());
                m_bgCreatures.assign(BG_SV_CREATURE_MAX, ObjectGuid());

                for (uint8 i = 0; i < BG_SV_DYNAMIC_NODES_COUNT; ++i)
                {
                    m_nodes[i] = 0;
                    m_prevNodes[i] = 0;
                    m_nodeTimers[i] = 0;
                    m_bannerTimers[i] = BG_SV_BannerTimer();
                }
                for (uint8 i = 0; i < BG_TEAMS_COUNT; ++i)
                {
                    m_resources[i] = 0;
                    m_lastTick[i] = 0;
                }
                m_generalsActive = false;
                m_allianceGeneralGuid.Clear();
                m_hordeGeneralGuid.Clear();
            }

            // the creature spawns of a match: one slot per BG_SV_CreatureType
            Creature* AddCreature(uint32 entry, uint32 type, float x, float y, float z, float o, uint32 respawntime = 0)
            {
                Map* map = GetBgMap();
                if (!map)
                    return nullptr;

                CreatureInfo const* cinfo = sObjectMgr.GetCreatureTemplate(entry);
                if (!cinfo)
                {
                    sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "BattleGroundSV::AddCreature: creature template (entry: %u) does not exist for BG (map: %u, instance id: %u)!", entry, GetMapId(), GetInstanceID());
                    return nullptr;
                }

                Creature* creature = new Creature();
                CreatureCreatePos pos(map, x, y, z, o);

                if (!creature->Create(map->GenerateLocalLowGuid(HIGHGUID_UNIT), pos, cinfo, entry))
                {
                    sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "BattleGroundSV::AddCreature: cannot create creature (entry: %u) for BG (map: %u, instance id: %u)!", entry, GetMapId(), GetInstanceID());
                    delete creature;
                    return nullptr;
                }

                creature->SetHomePosition(x, y, z, o);

                map->Add(creature);
                m_bgCreatures[type] = creature->GetObjectGuid();

                // the delay is given in milliseconds and taken as seconds, as the original does
                if (respawntime)
                    creature->SetRespawnDelay(respawntime);

                return creature;
            }

            Creature* AddCreature(uint32 entry, uint32 type, SVPosition const& pos, uint32 respawntime = 0)
            {
                return AddCreature(entry, type, pos.x, pos.y, pos.z, pos.o, respawntime);
            }

            bool DelCreature(uint32 type)
            {
                if (!m_bgCreatures[type])
                    return true;

                if (Map* map = GetBgMap())
                {
                    if (Creature* creature = map->GetCreature(m_bgCreatures[type]))
                    {
                        creature->AddObjectToRemoveList();
                        m_bgCreatures[type].Clear();
                        return true;
                    }
                }

                sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "BattleGroundSV::DelCreature: creature (type: %u, %s) not found for BG (map: %u, instance id: %u)!", type, m_bgCreatures[type].GetString().c_str(), GetMapId(), GetInstanceID());
                m_bgCreatures[type].Clear();
                return false;
            }

            // SpawnBGObject plus the chests' own respawn delay
            void SpawnObject(uint32 type, uint32 respawnTime)
            {
                ObjectGuid guid = m_bgObjects[type];
                SpawnBGObject(guid, respawnTime);

                if (respawnTime != RESPAWN_NEVER && guid.GetEntry() == BG_SV_OBJECTID_CHEST)
                    if (GameObject* obj = GetBgMap()->GetGameObject(guid))
                        obj->SetRespawnDelay(CHEST_RESPAWN_DELAY);
            }

            bool SetupSkirmishes()
            {
                for (uint8 i = 0; i < 40; ++i)
                {
                    Creature* skHuman = AddCreature(NPC_HUMAN_FOOTMAN, BG_SV_CREATURE_HUMAN_ARMY + i, BG_SV_FightPos[0][i].x, BG_SV_FightPos[0][i].y, BG_SV_FightPos[0][i].z + 0.8f, BG_SV_FightPos[0][i].o, 5 * MINUTE * IN_MILLISECONDS);
                    if (!skHuman)
                    {
                        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "BatteGroundSV: Failed to spawn human fighters. Battleground not created!");
                        return false;
                    }

                    float randf[2] = { -5.0f, 5.0f };
                    Creature* skOrc = AddCreature(NPC_ORC_GRUNT, BG_SV_CREATURE_ORC_ARMY + i, BG_SV_FightPos[1][i].x + randf[urand(0, 1)], BG_SV_FightPos[1][i].y + randf[urand(0, 1)], BG_SV_FightPos[1][i].z + 0.8f, BG_SV_FightPos[1][i].o, 5 * MINUTE * IN_MILLISECONDS);
                    if (!skOrc)
                    {
                        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "BatteGroundSV: Failed to spawn orc fighters. Battleground not created!");
                        return false;
                    }

                    skHuman->SetFacingToObject(skOrc);

                    if (skHuman->Attack(skOrc, true))
                    {
                        skHuman->AddThreat(skOrc);
                        skHuman->SetInCombatWith(skOrc);
                        skOrc->SetInCombatWith(skHuman);

                        skHuman->GetMotionMaster()->Clear();
                        skHuman->GetMotionMaster()->MoveChase(skOrc, MELEE_RANGE);
                    }
                }

                return true;
            }

            static void UpdateGeneralHealth(Creature* pGeneral, uint32 ourSparks, uint32 enemySparks)
            {
                // the template health: the create health stays as the creature was made
                int32 const baseHealth = int32(pGeneral->GetCreateHealth());
                int32 health = baseHealth + (baseHealth / 3) * int32(ourSparks) - (baseHealth / 6) * int32(enemySparks);

                if (health <= baseHealth)
                    health = baseHealth;

                pGeneral->SetMaxHealth(health);
            }

            void StartFinalEvent()
            {
                m_generalsActive = true;
                SendYellToAll(LANG_BG_SV_SUMMON_DRAGON, LANG_UNIVERSAL, m_bgCreatures[BG_SV_CREATURE_HERALD]);

                /*human leader*/
                if (Creature* pHumanLeader = AddCreature(NPC_MARSHAL_GREYWALL, BG_SV_CREATURE_HUMAN_LEADER, BG_SV_LeaderPos[0], 10 * MINUTE * IN_MILLISECONDS))
                {
                    m_allianceGeneralGuid = pHumanLeader->GetObjectGuid();
                    UpdateGeneralHealth(pHumanLeader, GetTeamSparks(TEAM_ALLIANCE), GetTeamSparks(TEAM_HORDE));
                }

                /*human leader guards*/
                for (uint8 i = 0; i < 6; ++i)
                    AddCreature(BG_SV_LeaderGuardsPos[0][i].entry, BG_SV_CREATURE_LEADER_GUARDS_A + i, BG_SV_LeaderGuardsPos[0][i].x, BG_SV_LeaderGuardsPos[0][i].y, BG_SV_LeaderGuardsPos[0][i].z, BG_SV_LeaderGuardsPos[0][i].o, 10 * MINUTE * IN_MILLISECONDS);

                /*orc leader*/
                if (Creature* pOrcLeader = AddCreature(NPC_WARLORD_BLACKSKULL, BG_SV_CREATURE_ORC_LEADER, BG_SV_LeaderPos[1], 10 * MINUTE * IN_MILLISECONDS))
                {
                    m_hordeGeneralGuid = pOrcLeader->GetObjectGuid();
                    UpdateGeneralHealth(pOrcLeader, GetTeamSparks(TEAM_HORDE), GetTeamSparks(TEAM_ALLIANCE));
                }

                /*orc leader guards*/
                for (uint8 i = 0; i < 6; ++i)
                    AddCreature(BG_SV_LeaderGuardsPos[1][i].entry, BG_SV_CREATURE_LEADER_GUARDS_H + i, BG_SV_LeaderGuardsPos[1][i].x, BG_SV_LeaderGuardsPos[1][i].y, BG_SV_LeaderGuardsPos[1][i].z, BG_SV_LeaderGuardsPos[1][i].o, 10 * MINUTE * IN_MILLISECONDS);
            }

            void CreateBanner(uint8 node, uint8 type, uint8 teamIndex, bool delay)
            {
                // Just put it into the queue
                if (delay)
                {
                    m_bannerTimers[node].timer = 2000;
                    m_bannerTimers[node].type = type;
                    m_bannerTimers[node].teamIndex = teamIndex;
                    return;
                }

                uint8 obj = type + teamIndex + (node * 5);                         // will automaticly despawn other events
                SpawnObject(obj, RESPAWN_IMMEDIATELY);
            }

            void DelBanner(uint8 node, uint8 type, uint8 teamIndex)
            {
                uint8 obj = type + teamIndex + (node * 5);
                SpawnObject(obj, RESPAWN_NEVER);
            }

            void NodeOccupied(uint8 node, Team team)
            {
                // trigger only for towers
                if (node >= BG_SV_HERALD_POINT)
                    return;

                // handle team guards
                uint8 guardType = (node == 0) ? BG_SV_CREATURE_TOWER_GUARDS_A : BG_SV_CREATURE_TOWER_GUARDS_H;
                uint32 guardEntry = (team == ALLIANCE) ? NPC_HUMAN_ARCHER : NPC_ORC_SPEARMAN;

                for (uint8 i = 0; i < 5; ++i)
                {
                    DelCreature(guardType + i);
                    AddCreature(guardEntry, guardType + i, BG_SV_TowerGuardsPos[node][i], 5 * MINUTE * IN_MILLISECONDS);
                }
            }

            void NodeDeOccupied(uint8 node)
            {
                // trigger only for towers
                if (node >= BG_SV_HERALD_POINT)
                    return;

                // handle team guards
                uint8 guardType = (node == 0) ? BG_SV_CREATURE_TOWER_GUARDS_A : BG_SV_CREATURE_TOWER_GUARDS_H;
                for (uint8 i = 0; i < 5; ++i)
                    DelCreature(guardType + i);
            }

            void ApplyTowerBuffOnTeam(uint32 spellId, Team teamId)
            {
                for (auto const& itr : m_players)
                {
                    Player* pPlayer = sObjectMgr.GetPlayer(itr.first);

                    if (!pPlayer)
                    {
                        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "BattleGround:ApplyTowerBuffOnTeam: %s not found!", itr.first.GetString().c_str());
                        continue;
                    }

                    Team team = itr.second.playerTeam;
                    if (!team) team = pPlayer->GetTeam();

                    if (team == teamId)
                    {
                        if (pPlayer->IsAlive() && !pPlayer->HasAura(spellId))
                            pPlayer->CastSpell(pPlayer, spellId, true);
                    }
                    else
                        pPlayer->RemoveAurasDueToSpell(spellId);
                }
            }

            static uint32 GetAuraForTower(uint8 node)
            {
                switch (node)
                {
                    case BG_SV_HUMAN_TOWER:
                        return SV_SPELL_NORTH_TOWER;
                    case BG_SV_ORC_TOWER:
                        return SV_SPELL_SOUTH_TOWER;
                }
                return 0;
            }

            static int32 GetTowerNameId(uint8 node)
            {
                switch (node)
                {
                    case BG_SV_HUMAN_TOWER:
                        return LANG_BG_SV_HUMAN_TOWER;
                    case BG_SV_ORC_TOWER:
                        return LANG_BG_SV_ORC_TOWER;
                    case BG_SV_HERALD_POINT:
                        return LANG_BG_SV_HERALD_POINT;
                    default:
                        MANGOS_ASSERT(0);
                }
                return 0;
            }

            void UpdateTeamSparks(TeamId team)
            {
                if (team == TEAM_ALLIANCE)
                    UpdateWorldState(BG_SV_SPARKS_COUNT_ALLIANCE, GetTeamSparks(team));
                else
                    UpdateWorldState(BG_SV_SPARKS_COUNT_HORDE, GetTeamSparks(team));
            }

            void UpdateNodeWorldState(uint8 node)
            {
                if (m_prevNodes[node])
                    UpdateWorldState(BG_SV_NodeWorldStates[node] + m_prevNodes[node], 0);
                else
                    UpdateWorldState(BG_SV_NodeWorldStates[node], 0);

                UpdateWorldState(BG_SV_NodeWorldStates[node] + m_nodes[node], 1);
            }

            std::vector<ObjectGuid> m_bgCreatures;
            uint8 m_nodes[BG_SV_DYNAMIC_NODES_COUNT];
            uint8 m_prevNodes[BG_SV_DYNAMIC_NODES_COUNT];
            BG_SV_BannerTimer m_bannerTimers[BG_SV_DYNAMIC_NODES_COUNT];
            uint32 m_nodeTimers[BG_SV_DYNAMIC_NODES_COUNT];
            uint32 m_resources[BG_TEAMS_COUNT];
            uint32 m_lastTick[BG_TEAMS_COUNT];
            bool m_generalsActive;
            ObjectGuid m_allianceGeneralGuid;
            ObjectGuid m_hordeGeneralGuid;
    };

    // the Sunnyglade battleground of the creature's map, nullptr anywhere else
    BattleGroundSV* GetSunnyglade(WorldObject const* obj)
    {
        Map* map = obj->GetMap();
        if (!map || !map->IsBattleGround())
            return nullptr;

        BattleGround* bg = static_cast<BattleGroundMap*>(map)->GetBG();
        if (!bg || bg->GetTypeID() != BATTLEGROUND_SV)
            return nullptr;

        return static_cast<BattleGroundSV*>(bg);
    }

    // ---------------------------------------------------------------------------------------------
    // the creature scripts

    enum SV_Spells
    {
        /*human leader*/
        /*orc_leader*/
        SPELL_CLEAVE = 26350,
        SPELL_WARSTOMP = 24375,
        SPELL_REND = 18106,
        SPELL_SUNDER_ARMOR = 24317,
        SPELL_SLOW = 22356,
        SPELL_KNOCK = 20686,
        SPELL_DRAGON_BREATH = 47360,
        SPELL_BLAST_WAVE = 30092,
        /**/
        SPELL_TRANSFORM_VISUAL = 24085,
    };

    enum SV_Events
    {
        /*human leader*/
        /*orc_leader*/
        // id 0, as in the original: EventMap reads 0 as "no event", so the cleave event is dropped at 10 s and never cast
        EVENT_CLEAVE,
        EVENT_WARSTOMP,
        EVENT_REND,
        EVENT_SUNDER_ARMOR,
        EVENT_SLOW,
        EVENT_KNOCK,
        EVENT_TRANSFORM,
        EVENT_BLAST_WAVE,
        EVENT_SHADOW_FLAME,
    };

    struct SV_heraldAI : public ScriptedAI
    {
        SV_heraldAI(Creature* pCreature) : ScriptedAI(pCreature)
        {
            m_creature->SetVirtualItem(VIRTUAL_ITEM_SLOT_0, 13049);
            Reset();
        }

        EventMap m_events;

        void Reset() override
        {
            m_events.Reset();
        }

        void UpdateAI(uint32 const uiDiff) override
        {
            if (!m_creature->SelectHostileTarget() || !m_creature->GetVictim())
                return;

            m_events.Update(uiDiff);

            DoMeleeAttackIfReady();
        }
    };

    enum
    {
        ITEM_SPARK = 81390,
        GOSSIP_TEXT_HERALD_OURS = 13762,
        GOSSIP_TEXT_HERALD_THEIRS = 13760,
    };

    bool GossipHello_SV_herald(Player* pPlayer, Creature* pCreature)
    {
        uint32 gossipTextId = pPlayer->GetGossipTextId(pCreature);
        if (BattleGroundSV* bg = GetSunnyglade(pCreature))
        {
            if (bg->GetStatus() == STATUS_IN_PROGRESS)
            {
                if (bg->GetHeraldControlledTeam() == pPlayer->GetTeam())
                {
                    gossipTextId = GOSSIP_TEXT_HERALD_OURS;
                    uint32 sparkCount = pPlayer->GetItemCount(ITEM_SPARK);

                    if (sparkCount)
                    {
                        std::string text = "I found " + std::to_string(sparkCount) + " Time Sparks, does this help?";
                        pPlayer->ADD_GOSSIP_ITEM(GOSSIP_ICON_CHAT, text.c_str(), GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF);
                    }
                }
                else
                    gossipTextId = GOSSIP_TEXT_HERALD_THEIRS;
            }
        }

        pPlayer->SEND_GOSSIP_MENU(gossipTextId, pCreature->GetGUID());
        return true;
    }

    bool GossipSelect_SV_herald(Player* player, Creature* creature, uint32 /*sender*/, uint32 action)
    {
        if (action == GOSSIP_ACTION_INFO_DEF)
        {
            if (BattleGroundSV* bg = GetSunnyglade(creature))
            {
                if (bg->GetStatus() == STATUS_IN_PROGRESS)
                {
                    uint32 sparkCount = player->GetItemCount(ITEM_SPARK);
                    player->DestroyItemCount(ITEM_SPARK, sparkCount, true);

                    std::string message = std::string(player->GetName()) + " has turned in " + std::to_string(sparkCount) + " sparks.";
                    ChatMsg msgType = player->GetTeam() == ALLIANCE ? CHAT_MSG_BG_SYSTEM_ALLIANCE : CHAT_MSG_BG_SYSTEM_HORDE;
                    WorldPacket data(SMSG_MESSAGECHAT);
                    ChatHandler::BuildChatPacket(data, msgType, message.c_str());
                    bg->SendPacketToAll(&data);

                    if (FactionEntry const* factionEntry = sObjectMgr.GetFactionEntry(FACTION_TIMEWARDENS))
                        player->GetReputationMgr().ModifyReputation(factionEntry, sparkCount);

                    bg->AddTeamSparks(player->GetTeamId(), sparkCount);
                }
            }
        }

        player->CLOSE_GOSSIP_MENU();
        return true;
    }

    // Marshal Greywall and Warlord Blackskull: the same fight, each for its own team
    struct SV_leaderAI : public ScriptedAI
    {
        SV_leaderAI(Creature* pCreature, Team team, uint32 virtualItem, uint32 aggroSound) : ScriptedAI(pCreature),
            m_team(team), m_aggroSound(aggroSound)
        {
            m_creature->SetVirtualItem(VIRTUAL_ITEM_SLOT_0, virtualItem);
            Reset();
        }

        Team m_team;
        uint32 m_aggroSound;
        EventMap m_events;
        bool m_blackDragon;

        void Reset() override
        {
            m_events.Reset();
            m_blackDragon = false;
            m_creature->DeMorph();
        }

        void KilledUnit(Unit* pVictim) override
        {
            if (!pVictim->IsPlayer())
                return;

            if (BattleGroundSV* bg = GetSunnyglade(m_creature))
                bg->RewardReputationToTeam(FACTION_TIMEWARDENS, 1, m_team);
        }

        void DamageTaken(Unit* pAttacker, uint32& uiDamage) override
        {
            if (pAttacker && pAttacker->IsCreature())
                uiDamage = 0;
        }

        bool WeHaveMoreSparks() const
        {
            if (BattleGroundSV* bg = GetSunnyglade(m_creature))
            {
                TeamId ours = m_team == ALLIANCE ? TEAM_ALLIANCE : TEAM_HORDE;
                TeamId theirs = m_team == ALLIANCE ? TEAM_HORDE : TEAM_ALLIANCE;
                return bg->GetTeamSparks(ours) > bg->GetTeamSparks(theirs);
            }
            return false;
        }

        void EnterCombat(Unit* /*pWho*/) override
        {
            m_events.ScheduleEvent(EVENT_CLEAVE, Seconds(10));
            m_events.ScheduleEvent(EVENT_WARSTOMP, Seconds(15));
            m_events.ScheduleEvent(EVENT_REND, Seconds(12));
            m_events.ScheduleEvent(EVENT_SUNDER_ARMOR, Seconds(2));
            if (WeHaveMoreSparks())
            {
                m_events.ScheduleEvent(EVENT_SLOW, Seconds(urand(20, 35)));
                m_events.ScheduleEvent(EVENT_KNOCK, Seconds(18));
            }
            m_creature->GetMap()->PlayDirectSoundToMap(m_aggroSound);
        }

        // a timed cast of the human form: repeats after repeatTime when cast, else tries again in 100 ms
        void CastRepeat(Unit* target, uint32 spellId, uint32 repeatTime)
        {
            if (m_blackDragon)
                return;

            if (DoCastSpellIfCan(target, spellId) == CAST_OK)
                m_events.Repeat(Seconds(repeatTime));
            else
                m_events.Repeat(100);
        }

        void UpdateAI(uint32 const uiDiff) override
        {
            if (!m_creature->SelectHostileTarget() || !m_creature->GetVictim())
                return;

            if (!m_blackDragon && m_creature->GetHealthPercent() < 30.0f)
            {
                m_blackDragon = true;
                DoCast(m_creature, SPELL_TRANSFORM_VISUAL);
                m_events.ScheduleEvent(EVENT_TRANSFORM, 250);
                m_creature->MonsterYell("I will not allow you to sabotage our plans. Time for you to face my true form!");
            }

            m_events.Update(uiDiff);
            while (uint32 l_EventId = m_events.ExecuteEvent())
            {
                switch (l_EventId)
                {
                    case EVENT_CLEAVE:
                        CastRepeat(m_creature->GetVictim(), SPELL_CLEAVE, 10);
                        break;
                    case EVENT_WARSTOMP:
                        CastRepeat(m_creature, SPELL_WARSTOMP, 15);
                        break;
                    case EVENT_REND:
                        CastRepeat(m_creature->GetVictim(), SPELL_REND, 18);
                        break;
                    case EVENT_SUNDER_ARMOR:
                        CastRepeat(m_creature->GetVictim(), SPELL_SUNDER_ARMOR, 25);
                        break;
                    case EVENT_SLOW:
                        CastRepeat(m_creature, SPELL_SLOW, 20);
                        break;
                    case EVENT_KNOCK:
                        CastRepeat(m_creature, SPELL_KNOCK, 20);
                        break;
                    case EVENT_TRANSFORM:
                    {
                        m_creature->SetDisplayId(6374);
                        m_events.ScheduleEvent(EVENT_BLAST_WAVE, 500);
                        if (WeHaveMoreSparks())
                            m_events.ScheduleEvent(EVENT_SHADOW_FLAME, 10000);
                        break;
                    }
                    case EVENT_BLAST_WAVE:
                    {
                        DoCast(m_creature, SPELL_BLAST_WAVE);
                        break;
                    }
                    case EVENT_SHADOW_FLAME:
                    {
                        if (DoCastSpellIfCan(m_creature->GetVictim(), SPELL_DRAGON_BREATH) == CAST_OK)
                            m_events.Repeat(Seconds(20));
                        else
                            m_events.Repeat(100);

                        break;
                    }
                }
            }

            DoMeleeAttackIfReady();
        }
    };

    enum
    {
        DISPLAY_ID_BLACK_DRAKONOID = 14885
    };

    struct SV_trash_mobsAI : public ScriptedAI
    {
        SV_trash_mobsAI(Creature* pCreature) : ScriptedAI(pCreature)
        {
            Reset();
        }

        bool m_isBlackDrakonoid;
        bool m_isTransformed;

        void Reset() override
        {
            m_isTransformed = false;
            m_isBlackDrakonoid = urand(0, 1);
            m_creature->DeMorph();
            m_creature->LoadEquipment(m_creature->GetCreatureInfo()->equipment_id, true);
        }

        void DamageTaken(Unit* pAttacker, uint32& uiDamage) override
        {
            if (pAttacker)
            {
                if (pAttacker->IsCreature() && pAttacker->GetLevel() <= m_creature->GetLevel())
                    uiDamage = 0;

                if (pAttacker->IsPlayer() && m_isBlackDrakonoid && !m_isTransformed &&
                    m_creature->GetHealth() > uiDamage)
                {
                    m_creature->SetDisplayId(DISPLAY_ID_BLACK_DRAKONOID);
                    m_creature->SetVirtualItem(VIRTUAL_ITEM_SLOT_0, 3432);
                    m_CreatureSpells.clear();
                    m_creature->MonsterYell("How dare you interfere!");
                    m_creature->AddThreat(pAttacker, 10000);
                    m_isTransformed = true;
                }
            }
        }

        void JustDied(Unit* pKiller) override
        {
            if (Player* pPlayer = pKiller ? pKiller->ToPlayer() : nullptr)
            {
                if (m_isBlackDrakonoid && m_isTransformed)
                {
                    if (BattleGroundSV* bg = GetSunnyglade(m_creature))
                        bg->RewardReputationToTeam(FACTION_TIMEWARDENS, 10, pPlayer->GetTeam());
                }

                pPlayer->GetHonorMgr().Add(10, HONORABLE, m_creature);
            }
        }
    };

    CreatureAI* GetAI_SV_herald(Creature* pCreature)
    {
        return new SV_heraldAI(pCreature);
    }

    CreatureAI* GetAI_SV_human_leader(Creature* pCreature)
    {
        return new SV_leaderAI(pCreature, ALLIANCE, 13049, 8174);
    }

    CreatureAI* GetAI_SV_orc_leader(Creature* pCreature)
    {
        return new SV_leaderAI(pCreature, HORDE, 15260, 8212);
    }

    CreatureAI* GetAI_SV_trash_mobs(Creature* pCreature)
    {
        return new SV_trash_mobsAI(pCreature);
    }

    // ---------------------------------------------------------------------------------------------
    // the type registration and the premature finish winner

    class SunnygladeBattlegroundScript : public BattlegroundScript
    {
        public:
            SunnygladeBattlegroundScript() : BattlegroundScript("mod_sunnyglade_valley")
            {
                m_registered = BattleGroundMgr::RegisterBattleGroundType(BATTLEGROUND_SV, MAP_SUNNYGLADE, BATTLEGROUND_QUEUE_SV, HOLIDAY_CALL_TO_ARMS_SV);
                if (!m_registered)
                    sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "[mod-sunnyglade] battleground type %u (map %u) could not be registered", uint32(BATTLEGROUND_SV), MAP_SUNNYGLADE);
            }

            bool IsDatabaseBound() const override { return false; }

            // the template first, then copies of it for the matches
            BattleGround* CreateBattleground(uint32 typeId) override
            {
                if (!m_registered || typeId != uint32(BATTLEGROUND_SV))
                    return nullptr;

                if (BattleGround* bgTemplate = sBattleGroundMgr.GetBattleGroundTemplate(BATTLEGROUND_SV))
                    return new BattleGroundSV(*static_cast<BattleGroundSV*>(bgTemplate));

                return new BattleGroundSV;
            }

        private:
            bool m_registered;
    };

    // the team with more sparks wins when the premature finish timer runs out (a tie: no winner)
    class SunnygladePrematureWinner : public WorldScript
    {
        public:
            SunnygladePrematureWinner() : WorldScript("mod_sunnyglade_premature_winner", {}) {}

            bool OnMcmHook(uint32 id, McmHookArgs const* args) override
            {
                if (id != MCM_HOOK_BG_PREMATURE_WINNER || args->size < sizeof(McmHookBgPrematureWinner))
                    return false;

                auto* hook = const_cast<McmHookBgPrematureWinner*>(static_cast<McmHookBgPrematureWinner const*>(args));
                if (hook->bg_type_id != uint32(BATTLEGROUND_SV) || !hook->battleground)
                    return false;

                hook->winner = uint32(static_cast<BattleGroundSV*>(static_cast<BattleGround*>(hook->battleground))->GetWinningTeam());
                return true;
            }
    };
}

void Addmod_sunnygladeScripts()
{
    if (!sConfig.GetBoolDefault("mod-sunnyglade.Enable", true))
    {
        sLog.outString("[mod-sunnyglade] disabled by mod-sunnyglade.Enable -- no battleground registered");
        return;
    }

    mod_sunnyglade::g_maxSparks = sConfig.GetIntDefault("mod-sunnyglade.MaxSparks", 100);

    new mod_sunnyglade::SunnygladeBattlegroundScript();

    McmWantHook(MCM_HOOK_BG_PREMATURE_WINNER);
    new mod_sunnyglade::SunnygladePrematureWinner();

    Script* newscript = new Script;
    newscript->Name = "npc_sv_herald";
    newscript->GetAI = &mod_sunnyglade::GetAI_SV_herald;
    newscript->pGossipHello = &mod_sunnyglade::GossipHello_SV_herald;
    newscript->pGossipSelect = &mod_sunnyglade::GossipSelect_SV_herald;
    newscript->RegisterSelf();

    newscript = new Script;
    newscript->Name = "npc_sv_human_leader";
    newscript->GetAI = &mod_sunnyglade::GetAI_SV_human_leader;
    newscript->RegisterSelf();

    newscript = new Script;
    newscript->Name = "npc_sv_orc_leader";
    newscript->GetAI = &mod_sunnyglade::GetAI_SV_orc_leader;
    newscript->RegisterSelf();

    newscript = new Script;
    newscript->Name = "npc_sv_trash_mobs";
    newscript->GetAI = &mod_sunnyglade::GetAI_SV_trash_mobs;
    newscript->RegisterSelf();

    sLog.outString("[mod-sunnyglade] battleground type 5 (Sunnyglade Valley, map 27) and npc_sv_* registered");
}
