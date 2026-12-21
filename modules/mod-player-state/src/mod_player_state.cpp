// SPDX-License-Identifier: GPL-2.0-or-later
// Per-character variables and saved talent specs (character_variables, character_spell_dual_spec), and the free respec
// the variable FreeTalentResets grants. The API other modules use is mod_player_state_api.h.
#include "mod_player_state_api.h"
#include "Config/Config.h"
#include <set>

namespace mod_player_state
{
    static void CreateTables()
    {
        CharacterDatabase.DirectExecute("CREATE TABLE IF NOT EXISTS `character_variables` (`lowGuid` int(10) unsigned NOT NULL, `variableType` int(10) unsigned NOT NULL, `value` varchar(255) NOT NULL DEFAULT '', PRIMARY KEY (`lowGuid`, `variableType`)) ENGINE=InnoDB DEFAULT CHARSET=utf8");
        CharacterDatabase.DirectExecute("CREATE TABLE IF NOT EXISTS `character_spell_dual_spec` (`guid` int(10) unsigned NOT NULL, `spell` int(10) unsigned NOT NULL, `spec` tinyint(3) unsigned NOT NULL, PRIMARY KEY (`guid`, `spell`, `spec`)) ENGINE=InnoDB DEFAULT CHARSET=utf8");
        // the core no longer reads nor writes `characters`.`ignore_titles`: a character that hid its rank title keeps it hidden
        // (INSERT IGNORE: a value set since stays)
        CharacterDatabase.DirectPExecute("INSERT IGNORE INTO `character_variables` (`lowGuid`, `variableType`, `value`) SELECT `guid`, %u, '1' FROM `characters` WHERE `ignore_titles` = 1",
            uint32(PlayerVariables::IgnoreTitles));
    }

    class PlayerStatePlayer : public PlayerScript
    {
    public:
        PlayerStatePlayer() : PlayerScript("mod-player-state_player", { PLAYERHOOK_ON_LOGIN, PLAYERHOOK_ON_SAVE, PLAYERHOOK_ON_TALENTS_RESET }) {}

        void OnLogin(Player* player) override
        {
            State& state = GetState(player);
            LoadVariables(player, state);
            LoadSpecs(player, state);
        }

        // Only the variables set since the last save are written.
        void OnSave(Player* player) override
        {
            State& state = GetState(player);
            if (state.dirty.empty())
                return;
            std::set<uint32> dirty;
            dirty.swap(state.dirty);
            for (uint32 type : dirty)
            {
                auto itr = state.vars.find(type);
                if (itr == state.vars.end())
                    continue;
                std::string value = itr->second;
                CharacterDatabase.escape_string(value);
                CharacterDatabase.PExecute("REPLACE INTO `character_variables` (`lowGuid`, `variableType`, `value`) VALUES (%u, %u, '%s')", player->GetGUIDLow(), type, value.c_str());
            }
        }

        // A reset the core asked the money for ran free because of a free respec: use one up.
        void OnTalentsReset(Player* player, bool noCost) override
        {
            if (noCost)
                return;
            int32 const amount = GetPlayerVariableInt(player, PlayerVariables::FreeTalentResets);
            if (amount > 0)
                SetPlayerVariable(player, PlayerVariables::FreeTalentResets, std::to_string(amount - 1));
        }
    };

    // MCM_HOOK_PLAYER_RESPEC_COST: while the character has a free respec, the reset is free.
    class PlayerStateWorld : public WorldScript
    {
    public:
        PlayerStateWorld() : WorldScript("mod-player-state_world", { WORLDHOOK_ON_STARTUP }) {}

        bool OnMcmHook(uint32 id, McmHookArgs const* args) override
        {
            if (id != MCM_HOOK_PLAYER_RESPEC_COST || !args || args->size < sizeof(McmHookPlayerRespecCost))
                return false;
            auto const* hook = static_cast<McmHookPlayerRespecCost const*>(args);
            Player const* player = static_cast<Player const*>(hook->player);
            return player && GetPlayerVariableInt(player, PlayerVariables::FreeTalentResets) > 0;
        }
    };
}

void Addmod_player_stateScripts()
{
    if (!sConfig.GetBoolDefault("mod-player-state.Enable", true))
    {
        sLog.outString("[mod-player-state] disabled by mod-player-state.Enable -- variables and specs are not saved, no free respec");
        return;
    }
    mod_player_state::CreateTables();
    new mod_player_state::PlayerStatePlayer();
    new mod_player_state::PlayerStateWorld();
    sLog.outString("[mod-player-state] character variables, saved talent specs and the free respec registered");
}
