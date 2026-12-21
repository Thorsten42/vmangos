// SPDX-License-Identifier: GPL-2.0-or-later
// instance_data_slot: describes the slots of the generic instance store (flags 0x1 back to 0 on load, 0x2 an encounter, 0x4 transient,
// 0x8 with 0x2: state 4 is an encounter too, 0x10 saved as a shadow copy when a 3 is written). This core has no generic instance store; the module loads and validates the rows and
// keeps them for the raid modules, which own their instance scripts (a lookup is left to the module that needs it).
#include "scriptPCH.h"
#include "ScriptObjects.h"
#include <memory>

namespace
{
    class SlotWorld : public WorldScript
    {
    public:
        SlotWorld() : WorldScript("mod-instance-data-slot_world", { WORLDHOOK_ON_LOAD_CUSTOM_DATABASE_TABLE }) {}
        void OnLoadCustomDatabaseTable() override
        {
            std::unique_ptr<QueryResult> r(WorldDatabase.Query("SELECT `map`, `slot`, `flags` FROM `instance_data_slot`"));
            if (!r)
                return;
            uint32 count = 0;
            do
            {
                Field* f = r->Fetch();
                MapEntry const* map = sMapStorage.LookupEntry<MapEntry>(f[0].GetUInt32());
                if (!map || !map->IsDungeon() || f[1].GetUInt32() >= 64 || (f[2].GetUInt32() & ~0x1Fu))
                {
                    sLog.outErrorDb("instance_data_slot: row (map %u, slot %u, flags %u) is no dungeon or raid, past slot 63 or has unknown flags (known: 0x1F).", f[0].GetUInt32(), f[1].GetUInt32(), f[2].GetUInt32());
                    continue;
                }
                ++count;
            } while (r->NextRow());
            sLog.outString("Loaded %u instance data slots.", count);
        }
    };
}

void Addmod_instance_data_slotScripts()
{
    new SlotWorld();
}
