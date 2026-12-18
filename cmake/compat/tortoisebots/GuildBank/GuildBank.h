#pragma once
// Guild bank of the other core, as an empty facade: its addon-message path does nothing. The module's guild-order
// deliveries through the bank find no bank to use. To be forwarded later to a guild bank of this core's modules.

#include "Common.h"
#include <string>

class Player;

class GuildBank
{
public:
    void HandleAddonMessages(std::string /*msg*/, Player* /*player*/) {}
};
