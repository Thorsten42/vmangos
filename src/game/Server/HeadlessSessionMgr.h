#ifndef MANGOS_HEADLESS_SESSION_MGR_H
#define MANGOS_HEADLESS_SESSION_MGR_H

#include "Common.h"
#include "ObjectGuid.h"

#include <map>
#include <string>

class WorldSession;

// How a session reaches its player: a network socket, or a module driving it.
enum class SessionTransport : uint8
{
    Network,
    Headless,
};

enum class HeadlessSessionState : uint8
{
    NotFound,
    Pending,
    Loading,
    Active,
};

enum class HeadlessSessionStartResult : uint8
{
    Started,
    InvalidAccount,
    InvalidCharacter,
    CharacterLocked,
    CharacterNotOwned,
    Duplicate,
    ConflictingPlayer,
    QueryDispatchFailed,
    AccountBanned,
};

// Owns the sessions that a module drives without a network socket. A headless session is an ordinary
// session of the world (one per account) that is never dropped for lacking a socket; it ends only when
// the module stops it.
class HeadlessSessionMgr
{
    public:
        HeadlessSessionStartResult Start(uint32 accountId, ObjectGuid characterGuid, LocaleConstant locale, std::string const& tag);
        bool Stop(ObjectGuid characterGuid, bool save = true);
        HeadlessSessionState GetState(ObjectGuid characterGuid) const;

        // World thread, once per world update.
        void Update();

    private:
        struct Entry
        {
            WorldSession* session = nullptr;
            uint32 accountId = 0;
            bool loginSent = false;
        };

        std::map<ObjectGuid, Entry> m_entries;
};

#endif
