// SPDX-License-Identifier: GPL-2.0-or-later
// The skin a skin token item gives, for a module that needs to know whether a character wears it (the shop refund NPC).
// Header only; the table is small and read when asked.
#pragma once

#include "scriptPCH.h"
#include <optional>
#include <memory>

// Tortoise CustomCharacterSkinEntry (ObjectMgr.h:455): the PLAYER_BYTES skin byte per gender, 0 = not for that gender.
struct CustomCharacterSkinEntry
{
    uint8 male_id = 0;
    uint8 female_id = 0;
};

inline std::optional<CustomCharacterSkinEntry> GetCustomCharacterSkin(uint32 tokenId)
{
    std::unique_ptr<QueryResult> result(WorldDatabase.PQuery("SELECT `skin_male`, `skin_female` FROM `custom_character_skins` WHERE `token_id` = %u", tokenId));
    if (!result)
        return std::nullopt;
    Field* fields = result->Fetch();
    CustomCharacterSkinEntry entry;
    entry.male_id = uint8(fields[0].GetUInt32());
    entry.female_id = uint8(fields[1].GetUInt32());
    return entry;
}
