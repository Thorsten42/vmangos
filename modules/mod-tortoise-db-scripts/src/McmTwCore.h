// module-private per-object state of the rows layer. The Tortoise core keeps these as members of WorldObject/Creature/Player; the
// rows layer keeps them in the module store (McmStore.h) so no class changes: the store frees them with the object.
#pragma once
#include <array>
#include <functional>
#include <map>
#include "Common.h"
#include "ObjectGuid.h"
#include "Mcm/McmStore.h"
#include "ObjectGuid.h"

class WorldObject; class Creature; class Player;

namespace McmTw
{
    static constexpr uint32 SCRIPT_DATA_SLOTS = 4;
    static constexpr uint32 MAX_SCRIPT_UNIT_LISTS = 8;

    struct ObjectState
    {
        std::array<int32, SCRIPT_DATA_SLOTS> scriptData{};
        uint32 hold = 0;                // creature hold state (rows-layer copy; the core does not read it)
        std::array<ObjectGuid, 2> remembered;   // SCRIPT_COMMAND_REMEMBER_UNIT slots, read by target type 31
        uint32 rememberedKeep = 0;              // bit n: slot n survives a reset
        uint32 healthMark = 0;
        bool healthMarkPercent = false;
        std::array<ObjectGuidSet, MAX_SCRIPT_UNIT_LISTS> unitLists;
        std::map<uint16, std::function<void()>> pendingSkillRestores;
    };

    template<class T> ObjectState& State(T* o) { return McmObjectData<ObjectState>(static_cast<WorldObject*>(o), "tw.state"); }
    template<class T> ObjectState const* StateIfAny(T const* o) { return static_cast<ObjectState const*>(McmObjectDataFind(static_cast<WorldObject const*>(o), "tw.state")); }

    template<class T> int32 GetScriptData(T const* o, uint32 index)
    {
        ObjectState const* s = StateIfAny(o);
        return (s && index < SCRIPT_DATA_SLOTS) ? s->scriptData[index] : 0;
    }
    template<class T> void SetScriptData(T* o, uint32 index, int32 value) { if (index < SCRIPT_DATA_SLOTS) State(o).scriptData[index] = value; }
    template<class T> uint32 GetHealthMark(T const* c) { ObjectState const* s = StateIfAny(c); return s ? s->healthMark : 0; }
    template<class T> bool IsHealthMarkPercent(T const* c) { ObjectState const* s = StateIfAny(c); return s && s->healthMarkPercent; }
    template<class T> void SetHealthMark(T* c, uint32 mark, bool percent = false) { ObjectState& s = State(c); s.healthMark = mark; s.healthMarkPercent = percent; }
    template<class T> void SetRememberedUnit(T* o, ObjectGuid const& g, uint32 slot, bool keep = false)
    {
        if (slot > 1) return;
        ObjectState& s = State(o);
        s.remembered[slot] = g;
        if (keep) s.rememberedKeep |= (1u << slot); else s.rememberedKeep &= ~(1u << slot);
    }
    template<class T> ObjectGuid GetRememberedUnit(T const* o, uint32 slot)
    {
        ObjectState const* s = StateIfAny(o);
        return (s && slot < 2) ? s->remembered[slot] : ObjectGuid();
    }
    template<class T> void ScriptUnitListAdd(T* c, uint32 i, ObjectGuid const& g) { if (i < MAX_SCRIPT_UNIT_LISTS) State(c).unitLists[i].insert(g); }
    template<class T> void ScriptUnitListRemove(T* c, uint32 i, ObjectGuid const& g) { if (i < MAX_SCRIPT_UNIT_LISTS) State(c).unitLists[i].erase(g); }
    template<class T> void ScriptUnitListClear(T* c, uint32 i) { if (i < MAX_SCRIPT_UNIT_LISTS) State(c).unitLists[i].clear(); }
    template<class T> ObjectGuidSet GetScriptUnitList(T const* c, uint32 i)
    {
        ObjectState const* s = StateIfAny(c);
        return s ? s->unitLists[i < MAX_SCRIPT_UNIT_LISTS ? i : 0] : ObjectGuidSet();
    }
    template<class T> void SetPendingSkillRestore(T* p, uint16 id, std::function<void()> fn) { State(p).pendingSkillRestores[id] = std::move(fn); }
    template<class T> void RunPendingSkillRestore(T* p, uint16 id)
    {
        ObjectState* s = const_cast<ObjectState*>(StateIfAny(p));
        if (!s) return;
        auto it = s->pendingSkillRestores.find(id);
        if (it == s->pendingSkillRestores.end()) return;
        std::function<void()> fn = std::move(it->second);
        s->pendingSkillRestores.erase(it);
        fn();
    }
}
