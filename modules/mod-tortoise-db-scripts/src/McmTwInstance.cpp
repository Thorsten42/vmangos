// SPDX-License-Identifier: GPL-2.0-or-later
// rows layer: the instance of the private script tables and the instance data slot loader (ported from ObjectMgr of the TW core).
#include "McmTwDefine.h"
#include "McmScriptCommon.h"
#include "McmProfile.h"
#include "McmTwGenericInstance.h"
#include "Database/DatabaseEnv.h"
#include "ObjectMgr.h"
#include "SharedDefines.h"
#include "Log.h"
#include <memory>

McmTwScripts* McmTwScriptsInstance()
{
    static McmTwScripts instance;
    return &instance;
}

void McmTwScripts::LoadInstanceDataSlots()
{
    m_instanceDataSlots.clear();

    {
        std::unique_ptr<QueryResult> table(WorldDatabase.Query("SHOW TABLES LIKE 'instance_data_slot'"));
        if (!table)
        {
            sLog.Out(LOG_BASIC, LOG_LVL_MINIMAL, ">> Loaded 0 instance data slots (no `instance_data_slot` table)");
            return;
        }
    }

    std::unique_ptr<QueryResult> result = WorldDatabase.Query("SELECT `map`, `slot`, `flags`, `name` FROM `instance_data_slot`");
    if (!result)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_MINIMAL, ">> Loaded 0 instance data slots");
        return;
    }

    uint32 count = 0;
    do
    {
        Field* fields = result->Fetch();
        uint32 mapId = fields[0].GetUInt32();
        uint32 slot = fields[1].GetUInt32();
        InstanceDataSlot row;
        row.flags = fields[2].GetUInt32();
        row.name = fields[3].GetCppString();

        MapEntry const* map = sMapStorage.LookupEntry<MapEntry>(mapId);
        if (!map || !map->IsDungeon())
        {
            sLog.Out(LOG_DBERROR, LOG_LVL_ERROR, "Table `instance_data_slot` has map %u, which is no dungeon or raid, skipped.", mapId);
            continue;
        }
        if (slot >= McmGenericInstanceData::MAX_SLOTS)
        {
            sLog.Out(LOG_DBERROR, LOG_LVL_ERROR, "Table `instance_data_slot` has slot %u for map %u, past the %u there are, skipped.", slot, mapId, McmGenericInstanceData::MAX_SLOTS);
            continue;
        }
        if (row.flags & ~uint32(INSTANCE_SLOT_FLAGS_ALL))
            sLog.Out(LOG_DBERROR, LOG_LVL_ERROR, "Table `instance_data_slot` has unknown flags %u for map %u slot %u.", row.flags, mapId, slot);
        m_instanceDataSlots[mapId][slot] = row;
        ++count;
    }
    while (result->NextRow());

    sLog.Out(LOG_BASIC, LOG_LVL_MINIMAL, ">> Loaded %u instance data slots", count);
}
