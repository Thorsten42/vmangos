// SPDX-License-Identifier: GPL-2.0-or-later
// The title masker (gossip script title_masker, random_scripts_1.cpp) hides the honor rank title of a character: the variable
// IgnoreTitles of mod-player-state is "1". The core asks every rank update (MCM_HOOK_PLAYER_HONOR_RANK_DISPLAY) and
// this module keeps the rank byte and the honor bar as they are for such a character.
#include "scriptPCH.h"
#include "ScriptObjects.h"
#include "Mcm/McmHooks.h"
#include "../../mod-player-state/src/mod_player_state_api.h"

namespace mod_miscellaneous
{
    class HonorRankDisplayWorld : public WorldScript
    {
    public:
        HonorRankDisplayWorld() : WorldScript("mod-miscellaneous_honor_rank_display", {}) {}

        bool OnMcmHook(uint32 id, McmHookArgs const* args) override
        {
            if (id != MCM_HOOK_PLAYER_HONOR_RANK_DISPLAY || args->size < sizeof(McmHookPlayerHonorRankDisplay))
                return false;
            auto* hook = const_cast<McmHookPlayerHonorRankDisplay*>(static_cast<McmHookPlayerHonorRankDisplay const*>(args));
            Player* player = static_cast<Player*>(hook->player);
            if (!player || GetPlayerVariableInt(player, PlayerVariables::IgnoreTitles) != 1)
                return false;
            hook->keep = 1;
            return true;
        }
    };

    void AddSC_honor_rank_display()
    {
        McmWantHook(MCM_HOOK_PLAYER_HONOR_RANK_DISPLAY);
        new HonorRankDisplayWorld();
    }
}
