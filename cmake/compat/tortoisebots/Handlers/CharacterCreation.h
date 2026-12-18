#pragma once
// Synchronous character creation of the other core. This core creates characters only from the client's packet,
// so here a call reports a failed creation and creates nothing: the module's hire, seller-account and random-bot
// creation find no character to add. To be forwarded later to a synchronous creation path of this core.

#include "Common.h"
#include "ObjectGuid.h"
#include "SharedDefines.h"
#include <string>

struct CharacterCreateInfo
{
    std::string name;
    uint8 race = 0;
    uint8 class_ = 0;
    uint8 gender = 0;
    uint8 skin = 0;
    uint8 face = 0;
    uint8 hairStyle = 0;
    uint8 hairColor = 0;
    uint8 facialHair = 0;
    uint8 outfitId = 0;
    uint32 challengeMask = 0;
    std::string remoteAddress = "127.0.0.1";
    uint32 currentRealmCharacterCount = 0;
    bool currentRealmCharacterCountProvided = false;
};

enum class CharacterCreateFailureReason : uint8
{
    None,
    InvalidClassOrRace,
    NonPlayableRace,
    InvalidName,
};

struct CharacterCreateOutcome
{
    uint8 result = 0;
    ObjectGuid guid;
    uint32 newCharactersCount = 0;
    CharacterCreateFailureReason failureReason = CharacterCreateFailureReason::None;
};

namespace CharacterCreation
{
    inline CharacterCreateOutcome CreateCharacter(uint32 /*accountId*/, CharacterCreateInfo const& /*info*/)
    {
        CharacterCreateOutcome outcome;
        outcome.result = uint8(CHAR_CREATE_ERROR);
        return outcome;
    }
}
