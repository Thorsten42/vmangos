// SPDX-License-Identifier: GPL-2.0-or-later
// Per-guid scale overrides from `object_scaling` (fullGuid = ObjectGuid raw value): a Creature / GameObject takes the stored scale
// instead of the template's, before its model and bounding radius are built (MCM_HOOK_OBJECT_SCALE).
#include "scriptPCH.h"
#include "ScriptObjects.h"
#include "Mcm/McmHooks.h"
#include <memory>

#include <unordered_map>

namespace
{
    std::unordered_map<uint64, float> g_scales;

    void Load()
    {
        g_scales.clear();
        std::unique_ptr<QueryResult> result(WorldDatabase.Query("SELECT `fullGuid`, `scale` FROM `object_scaling`"));
        if (!result)
            return;
        do
        {
            Field* fields = result->Fetch();
            float scale = fields[1].GetFloat();
            if (scale > 0.0f)
                g_scales[fields[0].GetUInt64()] = scale;
        } while (result->NextRow());
        sLog.outString("Loaded %u object scales.", uint32(g_scales.size()));
    }

    class ModObjectScalingWorld : public WorldScript
    {
    public:
        ModObjectScalingWorld() : WorldScript("mod-object-scaling_world", { WORLDHOOK_ON_LOAD_CUSTOM_DATABASE_TABLE }) {}

        void OnLoadCustomDatabaseTable() override { Load(); }

        bool OnMcmHook(uint32 id, McmHookArgs const* args) override
        {
            if (id != MCM_HOOK_OBJECT_SCALE || !args || args->size < sizeof(McmHookObjectScale) || g_scales.empty())
                return false;
            auto* hook = const_cast<McmHookObjectScale*>(static_cast<McmHookObjectScale const*>(args));
            WorldObject* object = static_cast<WorldObject*>(hook->object);
            if (!object)
                return false;
            auto itr = g_scales.find(object->GetObjectGuid().GetRawValue());
            if (itr == g_scales.end())
                return false;
            hook->scale = itr->second;
            return true;
        }
    };
}

void Addmod_object_scalingScripts()
{
    new ModObjectScalingWorld();
}
