// SPDX-License-Identifier: GPL-2.0-or-later
// The experience rules of TortoiseWoW where they differ from the core's: the XP of a creature kill and who gets it
// (MCM_HOOK_CREATURE_KILL_XP, MCM_HOOK_CREATURE_KILL_TAP), the quest XP table (MCM_HOOK_PLAYER_QUEST_XP), the exploration
// XP limits (MCM_HOOK_PLAYER_EXPLORE_XP), the rested XP pool (MCM_HOOK_PLAYER_REST), the players inside a reset raid
// (MCM_HOOK_INSTANCE_RESET_PLAYERS), the revive of a ghost when the homebind countdown ends (MCM_HOOK_PLAYER_HOMEBIND_EXPIRE), the 20 seconds a
// disconnected character stays in the world (MCM_HOOK_PLAYER_DISCONNECT_TIMER), the cap of one XP gain and the .xp on/off switch of a character (OnGiveXP, imported
// once from characters.xp_gain when that column exists). The challenge factors stay with mod-challenge-modes: the kill formula here asks
// them through MCM_HOOK_PLAYER_XP_RATE (McmPlayerXpRates), the same way the core does.
#include "scriptPCH.h"
#include "ScriptObjects.h"
#include "Formulas.h"
#include "Chat.h"
#include "Mcm/McmHooks.h"
#include "Config/Config.h"
#include "../../mod-player-state/src/mod_player_state_api.h"
#include "../../mod-hardcore/src/mod_hardcore_api.h"
#include <cmath>
#include <unordered_map>
#include <algorithm>
#include <memory>

namespace mod_xp_rules
{
    // creature_template.health_min of the original rows (tw_x_creature_template), by entry
    std::unordered_map<uint32, uint32> g_healthMin;

    void LoadHealthMin()
    {
        g_healthMin.clear();
        // The table exists only in a world converted from the Tortoise source; a query on a missing table is a MySQL error
        // and the core asserts on it, so look for the table first (as mod-generic-spell-ai does).
        std::unique_ptr<QueryResult> table(WorldDatabase.PQuery("SHOW TABLES LIKE 'tw_x_creature_template'"));
        std::unique_ptr<QueryResult> column;
        if (table)
            column = WorldDatabase.PQuery("SHOW COLUMNS FROM `tw_x_creature_template` LIKE 'health_min'");
        if (!column)
        {
            sLog.outString("[mod-xp-rules] no tw_x_creature_template.health_min: summoned creatures use the core's health rule");
            return;
        }
        // The row of the content patch, the way ObjectMgr picks the creature_template row.
        std::unique_ptr<QueryResult> result(WorldDatabase.PQuery(
            "SELECT `entry`, `health_min` FROM `tw_x_creature_template` t1 "
            "WHERE `patch`=(SELECT max(`patch`) FROM `tw_x_creature_template` t2 WHERE t1.`entry`=t2.`entry` && `patch` <= %u) "
            "&& `health_min` IS NOT NULL", uint32(sWorld.GetContentPatch())));
        if (result)
        {
            do
            {
                Field* f = result->Fetch();
                g_healthMin[f[0].GetUInt32()] = f[1].GetUInt32();
            } while (result->NextRow());
        }
        sLog.outString("[mod-xp-rules] loaded health_min of %u creatures from tw_x_creature_template", uint32(g_healthMin.size()));
    }

    // A character imported with its own XP switch (`characters`.`xp_gain`, 0 = off, 1 by default) keeps it as variable 1001
    // ('1' = off, as `.xp off`). INSERT IGNORE: a value set since stays. Nothing is said when the column does not exist.
    void ImportXpGain()
    {
        std::unique_ptr<QueryResult> column(CharacterDatabase.Query("SELECT 1 FROM information_schema.COLUMNS WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'characters' AND COLUMN_NAME = 'xp_gain'"));
        if (!column)
            return;
        std::unique_ptr<QueryResult> table(CharacterDatabase.Query("SELECT 1 FROM information_schema.TABLES WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'character_variables'"));
        if (!table)
        {
            sLog.outString("[mod-xp-rules] characters.xp_gain exists but character_variables does not (mod-player-state off): XP switches not imported");
            return;
        }
        uint32 const type = uint32(PlayerVariables::XpGainOff);
        uint32 off = 0;
        uint32 added = 0;
        if (std::unique_ptr<QueryResult> count{CharacterDatabase.PQuery(
            "SELECT COUNT(*), SUM(NOT EXISTS (SELECT 1 FROM `character_variables` v WHERE v.`lowGuid` = c.`guid` AND v.`variableType` = %u)) "
            "FROM `characters` c WHERE c.`xp_gain` = 0", type)})
        {
            Field* f = count->Fetch();
            off = f[0].GetUInt32();
            added = f[1].IsNULL() ? 0 : f[1].GetUInt32();
        }
        if (added)
            CharacterDatabase.DirectPExecute("INSERT IGNORE INTO `character_variables` (`lowGuid`, `variableType`, `value`) SELECT `guid`, %u, '1' FROM `characters` WHERE `xp_gain` = 0", type);
        sLog.outString("[mod-xp-rules] characters.xp_gain: %u characters with XP off, %u imported as variable %u", off, added, type);
    }

    // A summoned creature with little health gives no XP: health_min <= 50 of the original row; the core's
    // health_multiplier rule for a creature that has none.
    bool IsLowHealthTemplate(Creature const* creature)
    {
        CreatureInfo const* info = creature->GetCreatureInfo();
        auto const itr = g_healthMin.find(info->entry);
        if (itr != g_healthMin.end())
            return itr->second <= 50;
        return info->health_multiplier <= 0.1f;
    }

    // The base XP is a whole number: the factor is applied and the result cut to an integer.
    uint32 BaseGain(uint32 ownerLevel, uint32 unitLevel, uint32 mobLevel)
    {
        uint32 const nBaseExp = 45;
        return (ownerLevel * 5 + nBaseExp) * MaNGOS::XP::BaseGainLevelFactor(unitLevel, mobLevel);
    }

    // The share of the damage done by players, without exceptions for any creature flag.
    float DamageOriginFactor(Creature const* creature)
    {
        uint32 const players = creature->GetPlayerDamageTaken();
        uint32 const others = creature->GetNonPlayerDamageTaken();
        if (!(65 * players > 35 * others))
            return 0.0f;
        // 65 * players > 0 here, so the sum is not 0
        return float(players) / (players + others);
    }

    uint32 KillXp(Unit const* unit, Creature const* creature, bool withChallenges)
    {
        CreatureInfo const* info = creature->GetCreatureInfo();
        if (creature->GetUInt32Value(UNIT_CREATED_BY_SPELL) &&
            (info->type == CREATURE_TYPE_CRITTER || info->type == CREATURE_TYPE_NOT_SPECIFIED ||
             info->type == CREATURE_TYPE_TOTEM || IsLowHealthTemplate(creature)))
            return 0;

        if (creature->HasUnitState(UNIT_STATE_NO_KILL_REWARD))
            return 0;

        // no XP after leaving the group inside a dungeon (until the player leaves it or is invited back)
        Player const* player = unit->GetTypeId() == TYPEID_PLAYER ? static_cast<Player const*>(unit) : nullptr;
        if (player && !player->m_instanceValid)
            return 0;

        // a hardcore character in a battleground: no XP for its own kill (its pet gets none either)
        if (player && withChallenges && mod_hardcore::IsHardcore(player) && player->InBattleGround())
            return 0;

        uint32 ownerLevel = unit->GetLevel();
        uint32 const unitLevel = unit->GetLevel();
        if (unit->IsPet())
            if (Unit* owner = unit->GetOwner())
                ownerLevel = owner->GetLevel();

        float xpGain = BaseGain(ownerLevel, unitLevel, creature->GetLevel());
        if (!xpGain)
            return 0;

        float killRate = sWorld.getConfig(CONFIG_FLOAT_RATE_XP_KILL);
        float eliteRate = sWorld.getConfig(CONFIG_FLOAT_RATE_XP_KILL_ELITE);
        float multiplier = 1.0f;
        if (player)
            McmPlayerXpRates(player, withChallenges ? 0 : 1, killRate, eliteRate, multiplier);

        if (creature->IsElite())
        {
            if (creature->GetMap()->IsNonRaidDungeon())
                xpGain *= 2.5f;
            else
                xpGain *= 2.0f;
            xpGain *= eliteRate;
        }

        if (creature->IsPet())
            xpGain *= 0.75f;

        xpGain *= info->xp_multiplier;
        if (!creature->GetMap()->IsDungeon())
            xpGain *= DamageOriginFactor(creature);

        xpGain *= multiplier;
        xpGain *= killRate;

        return std::nearbyint(xpGain);
    }

    // XP gain switched off by the character (.xp off)
    bool XpGainOff(Player const* player)
    {
        return GetPlayerVariableInt(player, PlayerVariables::XpGainOff) == 1;
    }

    // The quest XP by the level difference: full up to 25 levels above the quest, then less.
    uint32 QuestXpValue(Player const* player, Quest const* quest)
    {
        if (quest->GetRewXP() == 0)
            return 0;
        uint32 const pLevel = player->GetLevel();
        uint32 const qLevel = quest->GetQuestLevel();
        float const fullxp = float(quest->GetRewXP());
        if (pLevel <= qLevel + 25)
            return uint32(ceilf(fullxp));
        else if (pLevel == qLevel + 26)
            return uint32(ceilf(fullxp * 0.8f));
        else if (pLevel == qLevel + 27)
            return uint32(ceilf(fullxp * 0.8f));
        else if (pLevel == qLevel + 28)
            return uint32(ceilf(fullxp * 0.6f));
        else if (pLevel == qLevel + 29)
            return uint32(ceilf(fullxp * 0.4f));
        else if (pLevel == qLevel + 30)
            return uint32(ceilf(fullxp * 0.2f));
        return uint32(ceilf(fullxp * 0.1f));
    }

    // The rested XP pool. The pool is kept in XP; the client shows it doubled.
    constexpr float REST_SECONDS_PER_LEVEL = 1152000.0f;   // a level of rest (shown) in 40 days: 5% of a level per 8 hours
    constexpr float REST_POOL_CAP = 0.75f;                 // of the level's XP (1.5 levels shown)
    constexpr float REST_TAVERN_RATE = 0.000575f;          // in an inn, online: of GetXPForLevel per second
    constexpr float REST_TAVERN_CAP = 0.5f;                // in an inn, online: up to this part of the level's XP (1 level shown)
    constexpr uint32 REST_KILL_BONUS_PCT = 50;             // the rested bonus of a kill

    void OnRest(McmHookPlayerRest* hook)
    {
        Player* player = static_cast<Player*>(hook->player);
        float const next = float(player->GetUInt32Value(PLAYER_NEXT_LEVEL_XP));
        switch (hook->stage)
        {
            case 0:
            {
                if (!hook->offline && hook->in_rest_place == REST_TYPE_IN_TAVERN)
                {
                    float const bonus = sObjectMgr.GetXPForLevel(player->GetLevel()) * REST_TAVERN_RATE * hook->seconds;
                    float const cap = next * REST_TAVERN_CAP;
                    float const rest = player->GetRestBonus();
                    hook->value = (bonus <= 0.0f || rest >= cap) ? 0.0f : std::min(rest + bonus, cap) - rest;
                    return;
                }
                float bonus = hook->seconds * (next / REST_SECONDS_PER_LEVEL);
                if (!hook->offline)
                    bonus *= sWorld.getConfig(CONFIG_FLOAT_RATE_REST_INGAME);
                else if (hook->in_rest_place)
                    bonus *= sWorld.getConfig(CONFIG_FLOAT_RATE_REST_OFFLINE_IN_TAVERN_OR_CITY);
                else
                    bonus *= sWorld.getConfig(CONFIG_FLOAT_RATE_REST_OFFLINE_IN_WILDERNESS) / 4.0f;
                hook->value = bonus;
                return;
            }
            case 1:
                if (player->GetLevel() >= sWorld.getConfig(CONFIG_UINT32_MAX_PLAYER_LEVEL))
                    hook->value = 0.0f;
                hook->cap = next * REST_POOL_CAP;
                return;
            case 2:
            {
                uint32 bonus = uint32(player->GetRestBonus());
                uint32 const maxBonus = hook->xp * REST_KILL_BONUS_PCT / 100;
                if (bonus > maxBonus)
                    bonus = maxBonus;
                hook->value = float(bonus);
                return;
            }
        }
    }

    bool HandleXpCommand(ChatHandler* handler, char* args)
    {
        Player* player = handler->GetSession() ? handler->GetSession()->GetPlayer() : nullptr;
        if (!player || !player->IsInWorld())
            return false;
        std::string arg = args ? args : "";
        while (!arg.empty() && arg.back() == ' ')
            arg.pop_back();
        while (!arg.empty() && arg.front() == ' ')
            arg.erase(0, 1);
        for (char& c : arg)
            c = char(tolower(c));
        if (arg != "on" && arg != "off")
        {
            handler->PSendSysMessage("XP gain is %s", XpGainOff(player) ? "OFF" : "ON");
            return true;
        }
        bool const on = arg == "on";
        SetPlayerVariable(player, PlayerVariables::XpGainOff, on ? "0" : "1");
        handler->PSendSysMessage("XP gain is now %s", on ? "ON" : "OFF");
        return true;
    }

    // The test commands of the homebind revive (.xprules ghost / .xprules homebind, administrators only). They put a player
    // into the state the revive needs and leave the rest to the core: the countdown runs out in Player::UpdateHomebindTime,
    // which fires MCM_HOOK_PLAYER_HOMEBIND_EXPIRE and teleports the player home.
    struct XpRulesTestArgs
    {
        Player* target = nullptr;
        uint32 seconds = 0;
        bool hasSeconds = false;
        bool ok = false;
    };

    // [seconds] [name] in any order; the target is the named player, else the selected player, else the caller.
    XpRulesTestArgs ParseTestArgs(ChatHandler* handler, char* args)
    {
        XpRulesTestArgs out;
        Player* me = handler->GetSession() ? handler->GetSession()->GetPlayer() : nullptr;
        std::string name;
        std::string const all = args ? args : "";
        size_t pos = 0;
        while (pos < all.size())
        {
            size_t const start = all.find_first_not_of(' ', pos);
            if (start == std::string::npos)
                break;
            size_t const end = all.find(' ', start);
            std::string const tok = all.substr(start, end == std::string::npos ? std::string::npos : end - start);
            pos = end == std::string::npos ? all.size() : end;
            if (tok.size() <= 4 && tok.find_first_not_of("0123456789") == std::string::npos)
            {
                out.seconds = uint32(std::stoul(tok));
                out.hasSeconds = true;
            }
            else
                name = tok;
        }
        if (!name.empty())
        {
            out.target = ObjectAccessor::FindPlayerByName(name.c_str());
            if (!out.target)
            {
                handler->PSendSysMessage("[mod-xp-rules] no player named %s is online", name.c_str());
                return out;
            }
        }
        else if (me)
        {
            out.target = me->GetSelectionGuid().IsPlayer() ? ObjectAccessor::FindPlayer(me->GetSelectionGuid()) : nullptr;
            if (!out.target)
                out.target = me;
        }
        if (!out.target || !out.target->IsInWorld())
        {
            handler->SendSysMessage("[mod-xp-rules] no target: select a player or give a name");
            out.target = nullptr;
            return out;
        }
        // a game master never gets the homebind countdown (Player::UpdateHomebindTime resets it)
        if (out.target->IsGameMaster())
        {
            handler->PSendSysMessage("[mod-xp-rules] %s is in GM mode: .gm off first (a game master gets no homebind countdown)", out.target->GetName());
            return out;
        }
        out.ok = true;
        return out;
    }

    // .xprules ghost [name]: the target dies (if alive) and releases its spirit where it stands, the way the core's release
    // does (KillPlayer for a fresh death, BuildPlayerRepop) but without the teleport to the graveyard: the ghost stays inside.
    bool HandleGhostCommand(ChatHandler* handler, char* args)
    {
        XpRulesTestArgs const a = ParseTestArgs(handler, args);
        if (!a.ok)
            return true;
        Player* target = a.target;
        if (target->HasFlag(PLAYER_FLAGS, PLAYER_FLAGS_GHOST) || target->GetDeathState() == DEAD)
        {
            handler->PSendSysMessage("[mod-xp-rules] %s is already a ghost (death_state=%u)", target->GetName(), uint32(target->GetDeathState()));
            return true;
        }
        if (target->IsAlive())
            target->DealDamage(target, target->GetHealth(), nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
        if (target->IsAlive())
        {
            handler->PSendSysMessage("[mod-xp-rules] %s did not die (god mode or an absorb): nothing done", target->GetName());
            return true;
        }
        if (target->GetDeathState() == JUST_DIED)
            target->KillPlayer();
        target->BuildPlayerRepop();
        handler->PSendSysMessage("[mod-xp-rules] %s is a ghost in place: map %u, death_state=%u", target->GetName(), target->GetMapId(), uint32(target->GetDeathState()));
        sLog.outString("[mod-xp-rules] test ghost: %s released in place on map %u (death_state=%u)", target->GetName(), target->GetMapId(), uint32(target->GetDeathState()));
        return true;
    }

    // .xprules homebind [seconds] [name]: the target's instance becomes invalid and the core's homebind countdown starts,
    // cut to <seconds> (10 by default, 1..60). Player::UpdateHomebindTime is the core's own function: the first call starts
    // the 60 s countdown (and its client message), the second one counts it down to <seconds>; from then on the world update
    // runs it out.
    bool HandleHomebindCommand(ChatHandler* handler, char* args)
    {
        XpRulesTestArgs const a = ParseTestArgs(handler, args);
        if (!a.ok)
            return true;
        Player* target = a.target;
        uint32 const seconds = a.hasSeconds ? a.seconds : 10;
        if (seconds < 1 || seconds > 60)
        {
            handler->SendSysMessage("[mod-xp-rules] seconds must be 1..60");
            return true;
        }
        Map* map = target->GetMap();
        if (!map || !map->IsDungeon())
        {
            handler->PSendSysMessage("[mod-xp-rules] %s is not inside a dungeon or raid (map %u): no homebind countdown there", target->GetName(), target->GetMapId());
            return true;
        }
        if (!target->m_instanceValid)
        {
            handler->PSendSysMessage("[mod-xp-rules] %s's instance is already invalid: the countdown is running (at most 60 s)", target->GetName());
            return true;
        }
        target->m_instanceValid = false;
        target->UpdateHomebindTime(0);                       // starts the 60 s countdown
        if (seconds < 60)
        {
            target->UpdateHomebindTime((60 - seconds) * IN_MILLISECONDS);
            target->SendRaidGroupOnlyError(seconds * IN_MILLISECONDS, ERR_RAID_GROUP_REQUIRED);
        }
        handler->PSendSysMessage("[mod-xp-rules] homebind countdown of %s: %u s (death_state=%u, map %u)", target->GetName(), seconds, uint32(target->GetDeathState()), target->GetMapId());
        sLog.outString("[mod-xp-rules] test homebind: %s countdown %u s on map %u (death_state=%u)", target->GetName(), seconds, target->GetMapId(), uint32(target->GetDeathState()));
        return true;
    }

    ChatCommand Row(char const* name, uint8 sec, bool console, bool (*fn)(ChatHandler*, char*), char const* help)
    {
        ChatCommand c(name, sec, console, nullptr, help, nullptr);
        c.ModuleHandler = fn;
        return c;
    }
    ChatCommand End() { return ChatCommand(nullptr, 0, false, nullptr, "", nullptr); }

    class XpRulesCommands : public CommandScript
    {
    public:
        XpRulesCommands() : CommandScript("mod-xp-rules_commands") {}
        std::vector<ChatCommand> GetCommands() const override
        {
            static ChatCommand table[] = { Row("xp", SEC_PLAYER, false, &HandleXpCommand, "Syntax: .xp [on|off]\nShows or switches the experience gain of your character."), End() };
            return { table[0], TestCommands() };
        }

        static ChatCommand TestCommands()
        {
            static ChatCommand sub[] = {
                Row("ghost", SEC_ADMINISTRATOR, false, &HandleGhostCommand, "Syntax: .xprules ghost [name]\nKills the player (named, else selected, else you) if alive and releases its spirit in place, without the graveyard teleport."),
                Row("homebind", SEC_ADMINISTRATOR, false, &HandleHomebindCommand, "Syntax: .xprules homebind [seconds] [name]\nMakes the instance of the player (named, else selected, else you) invalid and starts the core's homebind countdown, cut to seconds (default 10, 1..60)."),
                End() };
            return ChatCommand("xprules", SEC_ADMINISTRATOR, false, nullptr, "", sub);
        }
    };

    // Only the test commands, when the module is off (the countdown then ends with the core's plain teleport home).
    class XpRulesTestCommands : public CommandScript
    {
    public:
        XpRulesTestCommands() : CommandScript("mod-xp-rules_test_commands") {}
        std::vector<ChatCommand> GetCommands() const override { return { XpRulesCommands::TestCommands() }; }
    };

    class XpRulesPlayer : public PlayerScript
    {
    public:
        XpRulesPlayer() : PlayerScript("mod-xp-rules_player", { PLAYERHOOK_ON_GIVE_EXP }) {}

        void OnGiveXP(Player* player, uint32& amount, Unit* /*victim*/) override
        {
            if (!amount)
                return;
            if (amount > 100000)
            {
                sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "[mod-xp-rules] Character %s has attempted to get %u amount of experience.", player->GetName(), amount);
                amount = 0;
                return;
            }
            if (XpGainOff(player))
                amount = 0;
        }
    };

    class XpRulesWorld : public WorldScript
    {
    public:
        XpRulesWorld() : WorldScript("mod-xp-rules_world", { WORLDHOOK_ON_STARTUP, WORLDHOOK_ON_LOAD_CUSTOM_DATABASE_TABLE }) {}

        // Runs at boot and again on a runtime module load, so the health_min rules survive a module swap.
        void OnLoadCustomDatabaseTable() override { LoadHealthMin(); }

        void OnStartup() override
        {
            ImportXpGain();
        }

        bool OnMcmHook(uint32 id, McmHookArgs const* args) override
        {
            if (!args)
                return false;
            switch (id)
            {
                case MCM_HOOK_CREATURE_KILL_XP:
                {
                    if (args->size < sizeof(McmHookCreatureKillXp))
                        return false;
                    auto* hook = const_cast<McmHookCreatureKillXp*>(static_cast<McmHookCreatureKillXp const*>(args));
                    hook->xp = KillXp(static_cast<Unit const*>(hook->unit), static_cast<Creature const*>(hook->creature), hook->mode == 0);
                    return true;
                }
                case MCM_HOOK_CREATURE_KILL_TAP:
                {
                    if (args->size < sizeof(McmHookCreatureKillTap))
                        return false;
                    auto* hook = const_cast<McmHookCreatureKillTap*>(static_cast<McmHookCreatureKillTap const*>(args));
                    // in a dungeon the tapper gets the kill whoever did the damage; elsewhere players must have done more than
                    // 35% of it, without exceptions for any creature flag
                    Creature const* creature = static_cast<Creature const*>(hook->creature);
                    hook->allowed = (creature->GetMap()->IsDungeon() || DamageOriginFactor(creature) > 0.0f) ? 1 : 0;
                    return true;
                }
                case MCM_HOOK_PLAYER_QUEST_XP:
                {
                    if (args->size < sizeof(McmHookPlayerQuestXp))
                        return false;
                    auto* hook = const_cast<McmHookPlayerQuestXp*>(static_cast<McmHookPlayerQuestXp const*>(args));
                    // a repeatable quest gives its XP once
                    hook->base_xp = hook->rewarded_before ? 0 : QuestXpValue(static_cast<Player const*>(hook->player), static_cast<Quest const*>(hook->quest));
                    return true;
                }
                case MCM_HOOK_PLAYER_EXPLORE_XP:
                {
                    if (args->size < sizeof(McmHookPlayerExploreXp))
                        return false;
                    auto* hook = const_cast<McmHookPlayerExploreXp*>(static_cast<McmHookPlayerExploreXp const*>(args));
                    Player* player = static_cast<Player*>(hook->player);
                    if (XpGainOff(player))
                    {
                        hook->xp = 0;
                        return true;
                    }
                    // no exploration XP below level 16 in areas above level 20 (teleport leveling)
                    if (player->GetLevel() < 16 && hook->area_level > 20)
                    {
                        hook->xp = 0;
                        player->GetSession()->SendNotification("Your level is too low to earn exploration experience in this area.");
                        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "PLAYER: Player %u discovered a high-level zone: %u.", player->GetGUIDLow(), hook->area_id);
                    }
                    if (mod_hardcore::IsHardcore(player) && player->InBattleGround())
                        hook->xp = 0;
                    return true;
                }
                case MCM_HOOK_INSTANCE_RESET_PLAYERS:
                {
                    if (args->size < sizeof(McmHookInstanceResetPlayers))
                        return false;
                    auto* hook = const_cast<McmHookInstanceResetPlayers*>(static_cast<McmHookInstanceResetPlayers const*>(args));
                    // a raid reset (group disband or join included, not only the global one) leaves the players inside
                    // invalid: no kill XP and the homebind countdown
                    if (hook->is_raid)
                        hook->invalidate = 1;
                    return true;
                }
                case MCM_HOOK_PLAYER_HOMEBIND_EXPIRE:
                {
                    if (args->size < sizeof(McmHookPlayerHomebindExpire))
                        return false;
                    auto const* hook = static_cast<McmHookPlayerHomebindExpire const*>(args);
                    Player* player = static_cast<Player*>(hook->player);
                    // a released ghost comes back to life with half its health and mana before the teleport home;
                    // its corpse turns to bones (a hardcore character is not revived, as with every other resurrection)
                    bool revived = false;
                    if (hook->death_state == DEAD)
                    {
                        player->ResurrectPlayer(0.5f);
                        revived = player->IsAlive();
                        if (revived)
                            player->SpawnCorpseBones();
                    }
                    sLog.outString("[mod-xp-rules] homebind expire: %s death_state=%u revived=%u", player->GetName(), hook->death_state, revived ? 1u : 0u);
                    return true;
                }
                case MCM_HOOK_PLAYER_DISCONNECT_TIMER:
                {
                    if (args->size < sizeof(McmHookPlayerDisconnectTimer))
                        return false;
                    auto* hook = const_cast<McmHookPlayerDisconnectTimer*>(static_cast<McmHookPlayerDisconnectTimer const*>(args));
                    // a character whose client lost the connection stays 20 seconds, not the core's two minutes; only
                    // ever shortens, so mod-hardcore's 10 seconds hold whichever module is asked first
                    if (hook->timer_ms > 20000)
                        hook->timer_ms = 20000;
                    return true;
                }
                case MCM_HOOK_PLAYER_REST:
                {
                    if (args->size < sizeof(McmHookPlayerRest))
                        return false;
                    OnRest(const_cast<McmHookPlayerRest*>(static_cast<McmHookPlayerRest const*>(args)));
                    return true;
                }
            }
            return false;
        }
    };
}

void Addmod_xp_rulesScripts()
{
    if (!sConfig.GetBoolDefault("mod-xp-rules.Enable", true))
    {
        new mod_xp_rules::XpRulesTestCommands();
        sLog.outString("[mod-xp-rules] disabled by mod-xp-rules.Enable -- only the .xprules test commands registered");
        return;
    }
    McmWantHook(MCM_HOOK_CREATURE_KILL_XP);
    McmWantHook(MCM_HOOK_CREATURE_KILL_TAP);
    McmWantHook(MCM_HOOK_PLAYER_QUEST_XP);
    McmWantHook(MCM_HOOK_PLAYER_EXPLORE_XP);
    McmWantHook(MCM_HOOK_PLAYER_REST);
    McmWantHook(MCM_HOOK_INSTANCE_RESET_PLAYERS);
    McmWantHook(MCM_HOOK_PLAYER_HOMEBIND_EXPIRE);
    McmWantHook(MCM_HOOK_PLAYER_DISCONNECT_TIMER);
    new mod_xp_rules::XpRulesWorld();
    new mod_xp_rules::XpRulesPlayer();
    new mod_xp_rules::XpRulesCommands();
    sLog.outString("[mod-xp-rules] kill, quest, exploration and rest XP rules, the homebind revive, the .xp and .xprules commands registered");
}
