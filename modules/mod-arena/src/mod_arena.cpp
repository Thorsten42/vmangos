// SPDX-License-Identifier: GPL-2.0-or-later
// The Blood Ring arena (battleground type 4, map 26): three against three, joined at an arena
// master (gossip script arena_master) and through the Blood Ring battlemasters. The core gives the
// type registry and the arena rules (BattleGround::IsArena, Player::InArena); this module is the
// battleground itself, the queue join and the gossip.
#include "scriptPCH.h"
#include "Config/Config.h"
#include "BattleGround.h"
#include "BattleGroundMgr.h"
#include "GameEventMgr.h"
#include "Group.h"
#include "ObjectAccessor.h"
#include "ScriptObjects.h"
#include "Pet.h"
#include "World.h"
#include "../../mod-hardcore/src/mod_hardcore_api.h"
#include <atomic>
#include <mutex>
#include <set>
#include <algorithm>
#include <memory>

namespace mod_arena
{
    BattleGroundTypeId const BATTLEGROUND_BR = BattleGroundTypeId(4);
    BattleGroundQueueTypeId const BATTLEGROUND_QUEUE_BR = BattleGroundQueueTypeId(4);
    uint32 const MAP_BLOOD_RING = 26;
    HolidayIds const HOLIDAY_CALL_TO_ARMS_BR = HolidayIds(286);

    enum
    {
        // mangos_string rows of the start warnings
        TEXT_ARENA_THIRTY_SECONDS   = 702,
        TEXT_ARENA_FIFTEEN_SECONDS  = 703,
        TEXT_ARENA_BEGUN            = 704,

        START_DELAY_15S             = 15000,
        END_DELAY                   = 15000,

        FACTION_ARENA               = 1008,

        ARENA_TEAM_SIZE             = 3,

        GOSSIP_TEXT_JOIN_SOLO       = 66862,
        GOSSIP_TEXT_JOIN_GROUP      = 66863,
        GOSSIP_MENU_ARENA_MASTER    = 195007,
    };

    // ---------------------------------------------------------------------------------------------
    // player helpers

    // On join the positive auras go, on leave the negative ones (passive and area auras stay).
    void RemoveArenaAuras(Unit* unit, bool onLeave)
    {
        Unit::SpellAuraHolderMap& holders = unit->GetSpellAuraHolderMap();
        for (Unit::SpellAuraHolderMap::iterator iter = holders.begin(); iter != holders.end();)
        {
            SpellAuraHolder* holder = iter->second;
            SpellEntry const* proto = holder->GetSpellProto();
            if (!holder->IsPassive() &&
                (!proto->HasAttribute(SPELL_ATTR_NO_IMMUNITIES) || !proto->HasAttribute(SPELL_ATTR_DO_NOT_LOG)) &&
                !proto->HasAreaAuraEffect() &&
                holder->IsPositive() != onLeave)
            {
                unit->RemoveSpellAuraHolder(holder, AURA_REMOVE_BY_DEFAULT);
                iter = holders.begin();
            }
            else
                ++iter;
        }
    }

    // Cooldowns of up to ten minutes are reset when the player enters; the listed spells keep theirs.
    void RemoveAllArenaSpellCooldown(Player* player)
    {
        static uint32 const excludedSpellIds[] = { 12312, 12803, 20230, 1719, 633, 2800, 10310, 20608 };

        std::vector<SpellEntry const*> toClear;
        for (auto const& cooldown : player->GetCooldownMap())
        {
            SpellEntry const* spellEntry = sSpellMgr.GetSpellEntry(cooldown.first);
            if (!spellEntry)
                continue;

            if (std::find(std::begin(excludedSpellIds), std::end(excludedSpellIds), cooldown.first) != std::end(excludedSpellIds))
                continue;

            if (spellEntry->RecoveryTime <= 10 * MINUTE * IN_MILLISECONDS && spellEntry->CategoryRecoveryTime <= 10 * MINUTE * IN_MILLISECONDS)
                toClear.push_back(spellEntry);
        }
        for (SpellEntry const* spellEntry : toClear)
            player->RemoveSpellCooldown(spellEntry, true);
    }

    // Mean item level of the equipped items (shirt and tabard not counted).
    float GetAverageItemLevel(Player const* player)
    {
        float itemCount = 0;
        float itemLevel = 0;
        for (int i = EQUIPMENT_SLOT_START; i < EQUIPMENT_SLOT_END; ++i)
        {
            if (i == EQUIPMENT_SLOT_BODY || i == EQUIPMENT_SLOT_TABARD)
                continue;

            Item* item = player->GetItemByPos(INVENTORY_SLOT_BAG_0, i);
            if (!item)
                continue;

            itemCount++;
            itemLevel += item->GetProto()->ItemLevel;
        }

        if (!itemCount)
            return 0;

        return itemLevel / itemCount;
    }

    void ResetUnitHealthAndPower(Unit* unit)
    {
        if (!unit->IsAlive())
            return;

        unit->SetHealth(unit->GetMaxHealth());

        if (unit->GetMaxPower(POWER_MANA))
            unit->SetPower(POWER_MANA, unit->GetMaxPower(POWER_MANA));

        switch (unit->GetPowerType())
        {
            case POWER_FOCUS:
            case POWER_ENERGY:
                unit->SetPower(unit->GetPowerType(), unit->GetMaxPower(unit->GetPowerType()));
                break;
            default:
                break;
        }
    }

    // ---------------------------------------------------------------------------------------------
    // the battleground

    class BattleGroundBRScore : public BattleGroundScore
    {
    };

    class BattleGroundBR : public BattleGround
    {
        public:
            BattleGroundBR()
            {
                Init();
            }

            BattleGroundBR(BattleGroundBR const& other) : BattleGround(other)
            {
                Init();
            }

            static uint32 GetNextArenaId()
            {
                static std::atomic<uint32> arenaId(0);
                static std::once_flag init;

                std::call_once(init, []()
                {
                    if (std::unique_ptr<QueryResult> result = CharacterDatabase.Query("SELECT MAX(`arena_id`) FROM `arena_stats_single`"))
                        arenaId = (*result)[0].GetUInt32();
                });

                return ++arenaId;
            }

            bool IsArena() const override { return true; }

            uint32 GetEndDelay() const override { return END_DELAY; }

            void SendStartMessage(int32 textId) override
            {
                if (textId)
                    PSendMessageToAll(textId, CHAT_MSG_BG_SYSTEM_NEUTRAL, nullptr);
            }

            // If the arena would begin without all players, it ends with no winner (except in test mode).
            bool CanBeginBattle() override
            {
                if (GetPlayersSize() < GetMaxPlayers() && !sBattleGroundMgr.isTesting())
                {
                    Map::PlayerList const& players = GetBgMap()->GetPlayers();
                    for (Map::PlayerList::const_iterator itr = players.begin(); itr != players.end(); ++itr)
                        if (Player* player = itr->getSource())
                            ChatHandler(player).SendSysMessage("Not all players accepted queue. Match ended.");

                    EndNow();
                    return false;
                }
                return true;
            }

            // Not hardcore: the invitation is accepted for the player after a second.
            void OnPlayerInvited(Player* player) override
            {
                if (mod_hardcore::IsHardcore(player))
                    return;

                BattleGroundTypeId bgTypeId = GetTypeID();
                player->m_Events.AddLambdaEventAtOffset([player, bgTypeId]()
                {
                    if (player->IsInWorld() && !player->InBattleGround() &&
                        player->GetSession()->IsConnected() &&
                        !player->GetSession()->IsLogingOut())
                        BattleGroundMgr::QueueBattleFieldPort(player, bgTypeId, true);
                }, 1000);
            }

            void Update(uint32 diff) override
            {
                // nobody falls under the floor
                for (auto const& itr : m_players)
                {
                    Player* player = sObjectMgr.GetPlayer(itr.first);
                    if (!player)
                        continue;

                    if (player->GetPositionZ() < -1.0f)
                        player->NearLandTo(player->GetPositionX(), player->GetPositionY(), 3.0f, player->GetOrientation());
                }

                if (GetStatus() == STATUS_IN_PROGRESS)
                    m_totalTime += diff;

                // last: it can delete the battleground
                BattleGround::Update(diff);
            }

            void StartingEventOpenDoors() override
            {
                OpenDoorEvent(BG_EVENT_DOOR);

                // the teams as they begin (who left during the preparation is not counted)
                m_teamMembers[0].clear();
                m_teamMembers[1].clear();
                for (auto const& itr : GetPlayers())
                {
                    Player* player = sObjectMgr.GetPlayer(itr.first);
                    Team team = player ? player->GetTeam() : itr.second.playerTeam;
                    m_teamMembers[team == ALLIANCE ? 0 : 1].insert(itr.first);
                }

                // health and power once more: vanilla has no Preparation spell (cooldowns stay, see AddPlayer)
                for (auto const& itr : GetPlayers())
                {
                    if (Player* player = sObjectMgr.GetPlayer(itr.first))
                    {
                        ResetUnitHealthAndPower(player);

                        if (Pet* pet = player->GetPet())
                            ResetUnitHealthAndPower(pet);
                    }
                }
            }

            void AddPlayer(Player* player) override
            {
                BattleGround::AddPlayer(player);
                RemoveArenaAuras(player, false);

                m_playerScores[player->GetObjectGuid()] = new BattleGroundBRScore;
                m_teamMembers[player->GetTeam() == ALLIANCE ? 0 : 1].insert(player->GetObjectGuid());

                RemoveAllArenaSpellCooldown(player);
            }

            void Reset() override
            {
                BattleGround::Reset();

                for (uint32 i = 0; i < BG_TEAMS_COUNT; ++i)
                    m_teamScores[i] = 0;

                // the start points of the arena (WorldSafeLocs 154/157 of the template differ by up to 0.03 yd)
                SetTeamStartLoc(ALLIANCE, 15682.37f, 16796.68f, 3.317f, 6.23f);
                SetTeamStartLoc(HORDE, 15792.27f, 16747.01f, 3.284f, 3.17f);
            }

            void EndBattleGround(Team winner) override
            {
                if (winner == TEAM_NONE)
                    return;

                Team loser = (winner == ALLIANCE) ? HORDE : ALLIANCE;

                bool isBGWeekend = BattleGroundMgr::IsBgWeekend(GetTypeID());

                uint32 repGain = isBGWeekend ? 90 : 60;
                RewardReputationToTeam(FACTION_ARENA, repGain, winner);
                RewardReputationToTeam(FACTION_ARENA, repGain / 4, loser);
                RewardHonorToTeam(isBGWeekend ? 40 : 20, winner);
                RewardHonorToTeam(isBGWeekend ? 10 : 5, loser);

                for (auto const& itr : m_players)
                {
                    if (Player* player = ObjectAccessor::FindPlayer(itr.first))
                    {
                        CharacterDatabase.PExecute("INSERT INTO `arena_stats_single` (`arena_id`, `team_id`, `level`, `item_level`, `class`, `race`, `won`, `duration`) VALUES (%u, %u, %u, %u, %u, %u, %u, %u)",
                            m_arenaId, player->GetTeam() == ALLIANCE ? 0 : 1,
                            uint32(player->GetLevel()), uint32(GetAverageItemLevel(player)),
                            uint32(player->GetClass()), uint32(player->GetRace()), player->GetTeam() == winner ? 1 : 0, m_totalTime / IN_MILLISECONDS);
                    }
                }

                BattleGround::EndBattleGround(winner);
            }

            void HandleKillPlayer(Player* victim, Player* killer) override
            {
                if (GetStatus() != STATUS_IN_PROGRESS)
                    return;

                BattleGround::HandleKillPlayer(victim, killer);

                // the base flags the corpse skinnable; not in the arena
                victim->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_SKINNABLE);
            }

            void UpdatePlayerScore(Player* source, uint32 type, uint32 value) override
            {
                if (m_playerScores.find(source->GetObjectGuid()) == m_playerScores.end())
                    return;

                BattleGround::UpdatePlayerScore(source, type, value);

                if (type == SCORE_DEATHS)
                {
                    switch (source->GetTeam())
                    {
                        case ALLIANCE:
                            m_allianceDeaths++;
                            break;
                        case HORDE:
                            m_hordeDeaths++;
                            break;
                        default:
                            break;
                    }

                    // a whole team dead ends the match
                    if (m_allianceDeaths >= GetTeamDeathLimit(0))
                        EndBattleGround(HORDE);
                    else if (m_hordeDeaths >= GetTeamDeathLimit(1))
                        EndBattleGround(ALLIANCE);
                }
            }

            WorldSafeLocsEntry const* GetClosestGraveYard(Player* /*player*/) override
            {
                return nullptr;
            }

        private:
            void Init()
            {
                m_startMessageIds[BG_STARTING_EVENT_FIRST]  = 0;
                m_startMessageIds[BG_STARTING_EVENT_SECOND] = TEXT_ARENA_THIRTY_SECONDS;
                m_startMessageIds[BG_STARTING_EVENT_THIRD]  = TEXT_ARENA_FIFTEEN_SECONDS;
                m_startMessageIds[BG_STARTING_EVENT_FOURTH] = TEXT_ARENA_BEGUN;

                m_startDelayTimes[BG_STARTING_EVENT_FIRST]  = BG_START_DELAY_1M;
                m_startDelayTimes[BG_STARTING_EVENT_SECOND] = BG_START_DELAY_30S;
                m_startDelayTimes[BG_STARTING_EVENT_THIRD]  = BattleGroundStartTimeIntervals(START_DELAY_15S);
                m_startDelayTimes[BG_STARTING_EVENT_FOURTH] = BG_START_DELAY_NONE;

                m_allianceDeaths = 0;
                m_hordeDeaths = 0;
                m_teamMembers[0].clear();
                m_teamMembers[1].clear();
                m_totalTime = 0;
                m_arenaId = GetNextArenaId();
            }

            // deaths that end the match for a team: its size, or the players it really had when a match runs short
            // (test mode begins with fewer players than the maximum)
            uint32 GetTeamDeathLimit(uint32 teamIndex) const
            {
                uint32 members = uint32(m_teamMembers[teamIndex].size());
                return (members && members < GetMaxPlayersPerTeam()) ? members : GetMaxPlayersPerTeam();
            }

            uint32 m_allianceDeaths = 0;
            uint32 m_hordeDeaths = 0;
            std::set<ObjectGuid> m_teamMembers[BG_TEAMS_COUNT];
            uint32 m_totalTime = 0;
            uint32 m_arenaId = 0;
    };

    // ---------------------------------------------------------------------------------------------
    // the queue join (world thread)

    std::mutex s_pendingJoinsMutex;
    std::set<ObjectGuid> s_pendingJoins;

    uint32 CanJoinArenaQueue(Group* group, BattleGroundQueueTypeId bgQueueTypeId, uint32 minPlayerCount, uint32 maxPlayerCount, Player* leader)
    {
        uint32 membersCount = group->GetMembersCount();
        if (membersCount < minPlayerCount)
            return BG_JOIN_ERR_GROUP_NOT_ENOUGH;
        if (membersCount > maxPlayerCount)
            return BG_JOIN_ERR_GROUP_TOO_MANY;

        if (!leader)
            return BG_JOIN_ERR_OFFLINE_MEMBER;

        Team team = leader->GetTeam();

        for (GroupReference* itr = group->GetFirstMember(); itr != nullptr; itr = itr->next())
        {
            Player* member = itr->getSource();
            if (!member || !member->IsInWorld())
                return BG_JOIN_ERR_OFFLINE_MEMBER;
            if (member->GetTeam() != team)
                return BG_JOIN_ERR_MIXED_FACTION;
            if (member->InBattleGroundQueueForBattleGroundQueueType(bgQueueTypeId))
                return BG_JOIN_ERR_GROUP_MEMBER_ALREADY_IN_QUEUE;
            if (!member->CanJoinToBattleground())
                return BG_JOIN_ERR_GROUP_DESERTER;
            if (!member->HasFreeBattleGroundQueueId())
                return BG_JOIN_ERR_ALL_QUEUES_USED;
            if (!sWorld.getConfig(CONFIG_BOOL_TAG_IN_BATTLEGROUNDS) && member->InBattleGround())
                return BG_JOIN_ERR_OFFLINE_MEMBER;
        }
        return BG_JOIN_ERR_OK;
    }

    void ProcessArenaJoin(ObjectGuid playerGuid, bool queuedAsGroup)
    {
        Player* player = ObjectAccessor::FindPlayerNotInWorld(playerGuid);
        if (!player || !player->IsInWorld() || !player->IsAlive())
            return;

        // only max level
        if (player->GetLevel() < sWorld.getConfig(CONFIG_UINT32_MAX_PLAYER_LEVEL))
            return;

        if (!player->CanJoinToBattleground())
        {
            player->GetSession()->SendNotification("Unable to queue while you are marked as Deserter");
            return;
        }

        BattleGround* bg = sBattleGroundMgr.GetBattleGroundTemplate(BATTLEGROUND_BR);
        if (!bg)
        {
            sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "[mod-arena] battleground template %u (arena) not found", uint32(BATTLEGROUND_BR));
            return;
        }

        BattleGroundQueueTypeId bgQueueTypeId = BattleGroundMgr::BgQueueTypeId(BATTLEGROUND_BR);
        BattleGroundBracketId bgBracketId = player->GetBattleGroundBracketIdFromLevel(BATTLEGROUND_BR);

        if (player->InBattleGround())
            return;

        if (player->GetBattleGroundQueueIndex(bgQueueTypeId) < PLAYER_MAX_BATTLEGROUND_QUEUES)
            return;

        if (!player->HasFreeBattleGroundQueueId())
        {
            player->GetSession()->SendBattleGroundJoinError(BG_JOIN_ERR_ALL_QUEUES_USED);
            return;
        }

        Group* group = queuedAsGroup ? player->GetGroup() : nullptr;
        if (group)
        {
            uint32 err = CanJoinArenaQueue(group, bgQueueTypeId, ARENA_TEAM_SIZE, ARENA_TEAM_SIZE, sObjectMgr.GetPlayer(group->GetLeaderGuid()));
            if (err == BG_JOIN_ERR_GROUP_DESERTER)
            {
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_4_2
                player->GetSession()->SendPacket(sBattleGroundMgr.BuildGroupJoinedBattlegroundPacket(BG_GROUPJOIN_DESERTERS));
#endif
                player->GetSession()->SendBattleGroundJoinError(err);
                return;
            }
            else if (err != BG_JOIN_ERR_OK)
            {
                player->GetSession()->SendBattleGroundJoinError(err);
                return;
            }
        }

        BattleGroundQueue& bgQueue = sBattleGroundMgr.m_battleGroundQueues[bgQueueTypeId];
        GroupQueueInfo* ginfo = bgQueue.AddGroup(player, group, BATTLEGROUND_BR, bgBracketId, false, 0, nullptr);
        uint32 avgTime = bgQueue.GetAverageQueueWaitTime(ginfo, bgBracketId);

        if (group)
        {
            for (GroupReference* itr = group->GetFirstMember(); itr != nullptr; itr = itr->next())
            {
                Player* member = itr->getSource();
                if (!member)
                    continue;

                uint32 queueSlot = member->AddBattleGroundQueueId(bgQueueTypeId);
                member->SetBattleGroundEntryPoint(player, false);

                member->GetSession()->SendPacket(sBattleGroundMgr.BuildBattleGroundStatusPacket(bg, queueSlot, STATUS_WAIT_QUEUE, avgTime, 0));
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_4_2
                if (group->GetMembersCount() > 1)
                    member->GetSession()->SendPacket(sBattleGroundMgr.BuildGroupJoinedBattlegroundPacket(bg->GetMapId()));
#endif
            }
        }
        else
        {
            uint32 queueSlot = player->AddBattleGroundQueueId(bgQueueTypeId);
            player->SetBattleGroundEntryPoint(player, false);
            player->GetSession()->SendPacket(sBattleGroundMgr.BuildBattleGroundStatusPacket(bg, queueSlot, STATUS_WAIT_QUEUE, avgTime, 0));
        }

        sBattleGroundMgr.ScheduleQueueUpdate(bgQueueTypeId, BATTLEGROUND_BR, bgBracketId);
    }

    // Gossip runs on a map thread; the queues belong to the world thread. One pending join per player.
    void AddToArenaQueue(Player* player, bool queuedAsGroup)
    {
        ObjectGuid guid = player->GetObjectGuid();
        {
            std::lock_guard<std::mutex> guard(s_pendingJoinsMutex);
            if (!s_pendingJoins.insert(guid).second)
                return;
        }

        sWorld.GetMessager().AddMessage([guid, queuedAsGroup](World* /*world*/)
        {
            {
                std::lock_guard<std::mutex> guard(s_pendingJoinsMutex);
                s_pendingJoins.erase(guid);
            }
            ProcessArenaJoin(guid, queuedAsGroup);
        });
    }

    // ---------------------------------------------------------------------------------------------
    // the arena master (creatures 81026, 50099)

    bool GossipHello_arena_master(Player* player, Creature* creature)
    {
        player->ADD_GOSSIP_ITEM(GOSSIP_ICON_BATTLE, GOSSIP_TEXT_JOIN_SOLO, GOSSIP_SENDER_MAIN, 1);
        if (player->GetGroup())
            player->ADD_GOSSIP_ITEM(GOSSIP_ICON_BATTLE, GOSSIP_TEXT_JOIN_GROUP, GOSSIP_SENDER_MAIN, 2);
        player->PlayerTalkClass->SendGossipMenu(GOSSIP_MENU_ARENA_MASTER, creature->GetGUID());
        return true;
    }

    bool GossipSelect_arena_master(Player* player, Creature* /*creature*/, uint32 /*sender*/, uint32 action)
    {
        switch (action)
        {
            case 1:
            case 2:
                AddToArenaQueue(player, action == 2);
                break;
        }

        player->CLOSE_GOSSIP_MENU();
        return true;
    }

    // ---------------------------------------------------------------------------------------------
    // the type registration

    class ArenaBattlegroundScript : public BattlegroundScript
    {
        public:
            ArenaBattlegroundScript() : BattlegroundScript("mod_arena_blood_ring")
            {
                m_registered = BattleGroundMgr::RegisterBattleGroundType(BATTLEGROUND_BR, MAP_BLOOD_RING, BATTLEGROUND_QUEUE_BR, HOLIDAY_CALL_TO_ARMS_BR);
                if (!m_registered)
                    sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "[mod-arena] battleground type %u (map %u) could not be registered", uint32(BATTLEGROUND_BR), MAP_BLOOD_RING);
            }

            bool IsDatabaseBound() const override { return false; }

            // the template first, then copies of it for the matches
            BattleGround* CreateBattleground(uint32 typeId) override
            {
                if (!m_registered || typeId != uint32(BATTLEGROUND_BR))
                    return nullptr;

                if (BattleGround* bgTemplate = sBattleGroundMgr.GetBattleGroundTemplate(BATTLEGROUND_BR))
                    return new BattleGroundBR(*static_cast<BattleGroundBR*>(bgTemplate));

                return new BattleGroundBR;
            }

        private:
            bool m_registered;
    };
}

void Addmod_arenaScripts()
{
    if (!sConfig.GetBoolDefault("mod-arena.Enable", true))
    {
        sLog.outString("[mod-arena] disabled by mod-arena.Enable -- no arena registered");
        return;
    }

    // the match log; the arena ids continue from its highest one
    CharacterDatabase.DirectExecute("CREATE TABLE IF NOT EXISTS `arena_stats_single` (`id` int(10) unsigned NOT NULL AUTO_INCREMENT, `arena_id` int(10) unsigned NOT NULL DEFAULT 0, `team_id` int(10) unsigned NOT NULL DEFAULT 0, `level` int(10) unsigned NOT NULL DEFAULT 0, `item_level` int(10) unsigned NOT NULL DEFAULT 0, `class` int(10) unsigned NOT NULL DEFAULT 0, `race` int(10) unsigned NOT NULL DEFAULT 0, `won` tinyint(3) unsigned NOT NULL DEFAULT 0, `duration` int(10) unsigned NOT NULL DEFAULT 0, `date` datetime NOT NULL DEFAULT current_timestamp(), PRIMARY KEY (`id`)) ENGINE=InnoDB DEFAULT CHARSET=utf8");

    new mod_arena::ArenaBattlegroundScript();

    Script* newscript = new Script;
    newscript->Name = "arena_master";
    newscript->pGossipHello = &mod_arena::GossipHello_arena_master;
    newscript->pGossipSelect = &mod_arena::GossipSelect_arena_master;
    newscript->RegisterSelf();

    sLog.outString("[mod-arena] battleground type 4 (Blood Ring, map 26) and arena_master registered");
}
