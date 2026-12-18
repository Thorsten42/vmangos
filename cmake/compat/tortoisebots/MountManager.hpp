#pragma once
// Mount collection of the other core, as an empty facade: no item teaches a collection mount spell.
// To be forwarded later to mod-collection-mount.

#include "Common.h"
#include <optional>

class MountManager
{
public:
    static MountManager& Instance() { static MountManager instance; return instance; }
    std::optional<uint32> GetMountSpellId(uint32 /*itemId*/) const { return std::nullopt; }
};

#define sMountMgr (MountManager::Instance())
