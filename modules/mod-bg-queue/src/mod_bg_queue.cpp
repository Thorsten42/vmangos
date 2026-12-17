// Battleground queue without a battlemaster: the client's minimap addon sends "TW_BGQueue <name>" as an addon message on guild
// chat and gets the battleground list window, the same one a battlemaster opens. The join from that window carries the
// player's own guid, so the core takes it as a portal join and checks the entry point set here (same map, 50 yd).
// Names: Warsong, Arathi, Alterac, Sunnyglade, Arena. A name whose battleground type has no template on this server (a module
// battleground that is not registered) opens nothing.
#include "scriptPCH.h"
#include "Config/Config.h"
#include "BattleGroundMgr.h"
#include "Chat.h"
#include "ScriptObjects.h"
#include "WorldSession.h"

#include <cstring>
#include <string>

namespace
{
    struct QueueName
    {
        char const* name;
        BattleGroundTypeId type;
    };

    // Types 4 and 5 are module battlegrounds (the arena, Sunnyglade); they open only when a module registered them.
    QueueName const QUEUE_NAMES[] =
    {
        { "Warsong",    BATTLEGROUND_WS },
        { "Arathi",     BATTLEGROUND_AB },
        { "Alterac",    BATTLEGROUND_AV },
        { "Sunnyglade", BattleGroundTypeId(5) },
        { "Arena",      BattleGroundTypeId(4) },
    };

    bool IsOpenType(BattleGroundTypeId type)
    {
        if (type >= MAX_BUILTIN_BATTLEGROUND_TYPE_ID && !BattleGroundMgr::IsRegisteredBattleGroundType(type))
            return false;
        return sBattleGroundMgr.GetBattleGroundTemplate(type) != nullptr;
    }

    class ModBgQueuePlayer : public PlayerScript
    {
    public:
        ModBgQueuePlayer() : PlayerScript("mod-bg-queue_player", { PLAYERHOOK_ON_ADDON_MESSAGE }) {}

        bool OnAddonMessage(Player* player, std::string const& msg) override
        {
            if (!player || !player->GetSession() || !strstr(msg.c_str(), "TW_BGQueue"))
                return false;

            WorldSession* session = player->GetSession();
            if (player->IsInCombat())
            {
                session->SendNotification("You cannot to queue for battlegrounds while in combat.");
                return true;
            }
            if (player->InBattleGround())
            {
                session->SendNotification("You cannot to queue for battlegrounds while in a battleground.");
                return true;
            }
            if (player->GetDeathState() == CORPSE || player->GetDeathState() == DEAD)
            {
                session->SendNotification("You cannot queue for battlegrounds while dead.");
                return true;
            }
            if (player->IsBeingTeleported())
            {
                ChatHandler(player).PSendSysMessage("You do not meet the conditions to queue for battlegrounds.");
                return true;
            }

            bool named = false;
            for (QueueName const& entry : QUEUE_NAMES)
                if (strstr(msg.c_str(), entry.name))
                    named = true;
            if (!named)
                return true;

            player->SetBattleGroundEntryPoint();

            // Every name in the message opens its list, in this order (the last one sent is the window the client shows).
            for (QueueName const& entry : QUEUE_NAMES)
            {
                if (!strstr(msg.c_str(), entry.name))
                    continue;
                if (!IsOpenType(entry.type))
                {
                    sLog.Out(LOG_BASIC, LOG_LVL_DETAIL, "[mod-bg-queue] %s asked for %s: battleground type %u is not registered",
                        player->GetName(), entry.name, uint32(entry.type));
                    continue;
                }
                session->SendBattleGroundList(player->GetObjectGuid(), entry.type);
            }
            return true;
        }
    };
}

void Addmod_bg_queueScripts()
{
    if (!sConfig.GetBoolDefault("mod-bg-queue.Enable", true))
    {
        sLog.outString("[mod-bg-queue] disabled by mod-bg-queue.Enable");
        return;
    }
    new ModBgQueuePlayer();
}
