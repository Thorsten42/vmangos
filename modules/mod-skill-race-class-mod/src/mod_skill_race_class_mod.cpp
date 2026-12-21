// SPDX-License-Identifier: GPL-2.0-or-later
// SkillRaceClassInfo overrides: the DBC rows (by id) merged with `skill_race_class_info_mod` (-1 keeps the DBC field, >= 0 replaces it;
// an id the DBC does not have adds a row), answered first to the core's GetSkillRaceClassInfo (McmRegisterSkillRaceClassLookup).
#include "scriptPCH.h"
#include "ScriptObjects.h"
#include "Mcm/McmExtensions.h"
#include "Database/DBCStores.h"
#include "Database/DBCStructure.h"
#include <memory>

#include <map>

namespace
{
    std::map<uint32, SkillRaceClassInfoEntry> g_rows;                       // by row id
    std::multimap<uint32, SkillRaceClassInfoEntry const*> g_bySkill;       // node addresses of g_rows stay valid

    SkillRaceClassInfoEntry const* Lookup(uint32 skill, uint8 race, uint8 classId)
    {
        if (race == 0 || race > 32 || classId == 0 || classId > 32)
            return nullptr;
        auto bounds = g_bySkill.equal_range(skill);
        for (auto itr = bounds.first; itr != bounds.second; ++itr)
        {
            if (itr->second->raceMask && !(itr->second->raceMask & (1u << (race - 1))))
                continue;
            if (itr->second->classMask && !(itr->second->classMask & (1u << (classId - 1))))
                continue;
            return itr->second;
        }
        return nullptr;
    }

    void Load()
    {
        g_rows.clear();
        g_bySkill.clear();
        std::unique_ptr<QueryResult> result(WorldDatabase.Query("SELECT `Id`, `SkillLineDbcRecord`, `RaceMask`, `ClassMask`, `Flags`, `MinLevel`, `SkillTierId` FROM `skill_race_class_info_mod` ORDER BY `Id`"));
        if (!result)
            return;
        for (uint32 i = 0; i < sSkillRaceClassInfoStore.GetNumRows(); ++i)
            if (SkillRaceClassInfoEntry const* entry = sSkillRaceClassInfoStore.LookupEntry(i))
                g_rows[i] = *entry;

        uint32 count = 0;
        do
        {
            Field* fields = result->Fetch();
            SkillRaceClassInfoEntry& row = g_rows[fields[0].GetUInt32()];   // zero-initialised when new
            if (fields[1].GetInt32() >= 0) row.skillId = fields[1].GetUInt32();
            if (fields[2].GetInt32() >= 0) row.raceMask = fields[2].GetUInt32();
            if (fields[3].GetInt32() >= 0) row.classMask = fields[3].GetUInt32();
            if (fields[4].GetInt32() >= 0) row.flags = fields[4].GetUInt32();
            if (fields[5].GetInt32() >= 0) row.reqLevel = fields[5].GetUInt32();
            if (fields[6].GetInt32() >= 0) row.skillTierId = fields[6].GetUInt32();
            ++count;
        } while (result->NextRow());

        for (auto const& itr : g_rows)
            g_bySkill.insert({ itr.second.skillId, &itr.second });
        McmRegisterSkillRaceClassLookup(&Lookup);
        sLog.outString("Loaded %u skill race class overrides.", count);
    }

    class ModSkillRaceClassWorld : public WorldScript
    {
    public:
        ModSkillRaceClassWorld() : WorldScript("mod-skill-race-class-mod_world", { WORLDHOOK_ON_LOAD_CUSTOM_DATABASE_TABLE }) {}
        void OnLoadCustomDatabaseTable() override { Load(); }
    };
}

void Addmod_skill_race_class_modScripts()
{
    new ModSkillRaceClassWorld();
}
