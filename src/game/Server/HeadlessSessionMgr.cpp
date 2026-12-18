#include "HeadlessSessionMgr.h"

#include "AccountMgr.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "World.h"
#include "WorldSession.h"

HeadlessSessionStartResult HeadlessSessionMgr::Start(uint32 accountId, ObjectGuid characterGuid, LocaleConstant locale, std::string const& tag)
{
    if (!characterGuid.IsPlayer())
        return HeadlessSessionStartResult::InvalidCharacter;

    std::string accountName;
    if (!accountId || !sAccountMgr.GetName(accountId, accountName))
        return HeadlessSessionStartResult::InvalidAccount;

    if (sAccountMgr.IsAccountBanned(accountId))
        return HeadlessSessionStartResult::AccountBanned;

    PlayerCacheData const* character = sObjectMgr.GetPlayerDataByGUID(characterGuid.GetCounter());
    if (!character)
        return HeadlessSessionStartResult::InvalidCharacter;

    if (character->uiAccount != accountId)
        return HeadlessSessionStartResult::CharacterNotOwned;

    if (m_entries.find(characterGuid) != m_entries.end())
        return HeadlessSessionStartResult::Duplicate;

    for (auto const& entry : m_entries)
        if (entry.second.accountId == accountId)
            return HeadlessSessionStartResult::Duplicate;

    if (sWorld.FindSession(accountId) || sObjectAccessor.FindPlayer(characterGuid) || sObjectAccessor.FindPlayerNotInWorld(characterGuid))
        return HeadlessSessionStartResult::ConflictingPlayer;

    WorldSession* session = new WorldSession(accountId, nullptr, sAccountMgr.GetSecurity(accountId), 0, locale);
    session->MarkHeadless();
    session->SetUsername(tag.empty() ? "Headless" : tag);

    Entry entry;
    entry.session = session;
    entry.accountId = accountId;
    m_entries.emplace(characterGuid, entry);
    sWorld.AddSession(session);
    return HeadlessSessionStartResult::Started;
}

bool HeadlessSessionMgr::Stop(ObjectGuid characterGuid, bool save)
{
    auto itr = m_entries.find(characterGuid);
    if (itr == m_entries.end())
        return false;

    Entry entry = itr->second;
    m_entries.erase(itr);

    // The session is deleted by the world's session update once it asks to be removed.
    if (sWorld.FindSession(entry.accountId) == entry.session)
    {
        if (entry.session->GetPlayer() || entry.session->PlayerLoading())
            entry.session->LogoutPlayer(save);
        entry.session->MarkHeadlessStopped();
    }
    return true;
}

HeadlessSessionState HeadlessSessionMgr::GetState(ObjectGuid characterGuid) const
{
    auto itr = m_entries.find(characterGuid);
    if (itr == m_entries.end())
        return HeadlessSessionState::NotFound;

    Entry const& entry = itr->second;
    if (!entry.loginSent)
        return HeadlessSessionState::Pending;

    if (entry.session->GetPlayer() && !entry.session->PlayerLoading())
        return HeadlessSessionState::Active;
    return HeadlessSessionState::Loading;
}

void HeadlessSessionMgr::Update()
{
    for (auto itr = m_entries.begin(); itr != m_entries.end(); )
    {
        Entry& entry = itr->second;
        WorldSession* inWorld = sWorld.FindSession(entry.accountId);

        if (!entry.loginSent)
        {
            // Still queued for the world's session map.
            if (inWorld != entry.session)
            {
                ++itr;
                continue;
            }

            entry.loginSent = true;
            entry.session->LoginPlayer(itr->first);
            if (!entry.session->PlayerLoading())
            {
                // the character query could not be dispatched
                entry.session->MarkHeadlessStopped();
                itr = m_entries.erase(itr);
                continue;
            }
        }
        else if (inWorld != entry.session)
        {
            // the world dropped the session (account kicked or replaced)
            itr = m_entries.erase(itr);
            continue;
        }
        ++itr;
    }
}
