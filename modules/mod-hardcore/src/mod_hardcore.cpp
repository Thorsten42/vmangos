// TortoiseWoW's hardcore mode entry: the Mysterious Stranger (creature 81030,
// script_name npc_mysterious_stranger) gives quest 80388 "Stay Awhile and
// Listen..."; its reward turns the character hardcore (Player::SetupHardcoreMode
// in the core: money, items, bank, buyback, received mail and group are dropped).
// The core keeps the status, the death rules and the guards; this module is only
// the way in.
#include "scriptPCH.h"
#include "Config/Config.h"

namespace mod_hardcore
{
    enum
    {
        QUEST_STAY_AWHILE_AND_LISTEN = 80388,
    };

    bool QuestAccept_npc_mysterious_stranger(Player* pPlayer, Creature* pQuestGiver, Quest const* pQuest)
    {
        if (pQuest->GetQuestId() == QUEST_STAY_AWHILE_AND_LISTEN)
        {
            pQuestGiver->HandleEmote(EMOTE_ONESHOT_LAUGH);
            pQuestGiver->MonsterSay("What would misery, frustration, and pain bring you? Fame? Glory?", LANG_UNIVERSAL, pPlayer);
            ChatHandler(pPlayer).SendSysMessage("If you complete this quest you will become mortal. In this mode you only have one life and can only trade and group up with other mortal players. Your bag, bank and mail items will be destroyed.");
        }
        return false;
    }

    bool QuestRewarded_npc_mysterious_stranger(Player* pPlayer, Creature* pQuestGiver, Quest const* pQuest)
    {
        if (pQuest->GetQuestId() == QUEST_STAY_AWHILE_AND_LISTEN)
        {
            pQuestGiver->HandleEmote(EMOTE_ONESHOT_TALK);
            pQuestGiver->MonsterSay("You are aware this won't be easy, now go and stay safe on your journey.", LANG_UNIVERSAL, pPlayer);
            return pPlayer->SetupHardcoreMode();
        }
        return false;
    }
}

void Addmod_hardcoreScripts()
{
    // conf/mod-hardcore.conf: off, nothing is registered; creature 81030 then
    // gives and rewards quest 80388 without turning anyone hardcore.
    if (!sConfig.GetBoolDefault("mod-hardcore.Enable", true))
    {
        sLog.outString("[mod-hardcore] disabled by mod-hardcore.Enable -- no script registered");
        return;
    }

    Script* newscript = new Script;
    newscript->Name = "npc_mysterious_stranger";
    newscript->pQuestAcceptNPC = &mod_hardcore::QuestAccept_npc_mysterious_stranger;
    newscript->pQuestRewardedNPC = &mod_hardcore::QuestRewarded_npc_mysterious_stranger;
    newscript->RegisterSelf();

    sLog.outString("[mod-hardcore] npc_mysterious_stranger registered");
}
