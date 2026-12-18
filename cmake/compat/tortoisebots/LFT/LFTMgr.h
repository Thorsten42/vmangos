#ifndef MANGOSSERVER_LFTMGR_H
#define MANGOSSERVER_LFTMGR_H
// Group-finder interface of the other core, as an empty facade: nobody is ever queued or offered, and the queue
// calls change nothing. The module's group-finder fill and queue checks run against it and find nothing to do.
// To be forwarded later to this core's LFG (src/game/LFG).

#include "Common.h"
#include "ObjectGuid.h"
#include <string>
#include <vector>

class Player;

enum LFTRoles
{
    LFT_ROLE_TANK   = 0x01,
    LFT_ROLE_HEALER = 0x02,
    LFT_ROLE_DAMAGE = 0x04
};

class LFTManager
{
public:
    static LFTManager& Instance() { static LFTManager instance; return instance; }

    struct QueuedInfo
    {
        ObjectGuid guid;
        std::string name;
        std::string className;
        uint32 level = 0;
        uint32 team = 0;
        bool isHardcore = false;
        std::vector<std::string> instances;
        uint8 roleMask = 0;
        uint8 assignedRole = 0;
        time_t joinTime = 0;
    };

    bool QueuePlayer(Player*, std::vector<std::string> const&, uint8) { return false; }
    bool LeaveQueue(Player*) { return false; }
    bool LeaveQueue(ObjectGuid const&) { return false; }
    bool IsQueued(ObjectGuid const&) const { return false; }
    bool IsInOffer(ObjectGuid const&) const { return false; }
    bool AcceptOffer(Player*) { return false; }
    bool AcceptOffer(ObjectGuid const&) { return false; }
    std::vector<QueuedInfo> GetQueuedPlayers() const { return {}; }
    uint8 AllowedRoleMask(Player const*) const { return 0; }
};

#define sLFTMgr (LFTManager::Instance())

#endif
