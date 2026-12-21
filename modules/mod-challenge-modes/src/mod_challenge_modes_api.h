// SPDX-License-Identifier: GPL-2.0-or-later
// The challenge modes of TortoiseWoW (Slow & Steady, Exhaustion, War, Hardcore, Vagrant's Endeavor, Boaring, Craftmaster, Lunatic,
// Brewmaster, Heroic): the ids, the spell of each and HasChallenge. The core has no member for them; a module that needs to know
// whether a player takes part in a challenge includes this file and calls HasChallenge(player, CHALLENGE_X).
// A challenge is on while the character knows its spell. Hardcore is the exception: it is mod-hardcore's status, so
// HasChallenge(player, CHALLENGE_HARDCORE) is mod_hardcore::IsHardcore() and can never disagree with it.
#pragma once

#include "scriptPCH.h"
#include "../../mod-hardcore/src/mod_hardcore_api.h"

enum Challenges
{
    CHALLENGE_SLOW_AND_STEADY = 0,
    CHALLENGE_EXHAUSTION_MODE = 1,
    CHALLENGE_WAR_MODE = 2,
    CHALLENGE_HARDCORE = 3,
    CHALLENGE_VAGRANT_MODE = 4,
    CHALLENGE_BOARING_MODE = 5,
    CHALLENGE_CRAFTMASTER = 6,
    CHALLENGE_LUNATIC = 7,
    CHALLENGE_BREWMASTER = 8,
    CHALLENGE_HEROIC = 9,
};

enum ChallengeSpells
{
    SPELL_SLOW_AND_STEADY = 50000,
    SPELL_EXHAUSTION_MODE = 50004,
    SPELL_WAR_MODE = 50008,
    SPELL_HARDCORE = 50001,                     // the spellbook entry only; the state is mod_hardcore::IsHardcore()
    SPELL_VARGANT_MODE = 50014,
    SPELL_BOARING_MODE = 50071,
    SPELL_CRAFTMASTER = 57738,
    SPELL_LUNATIC = 57736,
    SPELL_BREWMASTER = 57746,
    SPELL_HEROIC = 57846,
};

inline uint32 ChallengeSpell(Challenges challenge)
{
    switch (challenge)
    {
        case CHALLENGE_SLOW_AND_STEADY: return SPELL_SLOW_AND_STEADY;
        case CHALLENGE_EXHAUSTION_MODE: return SPELL_EXHAUSTION_MODE;
        case CHALLENGE_WAR_MODE:        return SPELL_WAR_MODE;
        case CHALLENGE_HARDCORE:        return SPELL_HARDCORE;
        case CHALLENGE_VAGRANT_MODE:    return SPELL_VARGANT_MODE;
        case CHALLENGE_BOARING_MODE:    return SPELL_BOARING_MODE;
        case CHALLENGE_CRAFTMASTER:     return SPELL_CRAFTMASTER;
        case CHALLENGE_LUNATIC:         return SPELL_LUNATIC;
        case CHALLENGE_BREWMASTER:      return SPELL_BREWMASTER;
        case CHALLENGE_HEROIC:          return SPELL_HEROIC;
    }
    return 0;
}

// Tortoise's Player::HasChallenge.
inline bool HasChallenge(Player const* player, Challenges challenge)
{
    if (!player)
        return false;
    if (challenge == CHALLENGE_HARDCORE)
        return mod_hardcore::IsHardcore(player);
    uint32 const spell = ChallengeSpell(challenge);
    return spell && player->HasSpell(spell);
}
