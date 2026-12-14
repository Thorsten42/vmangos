#include "McmStore.h"
#include "McmReserved.h"
#include "Object.h"
#include "Map.h"

#include <cstring>
#include <string>
#include <vector>

namespace
{
    struct Entry
    {
        std::string key;
        void* data;
        McmDestroyFn destroy;
    };

    // Private to the core: what m_mcmExt points to.
    struct Store
    {
        std::vector<Entry> entries;

        ~Store()
        {
            // reverse order of creation: later data may refer to earlier data
            for (std::size_t i = entries.size(); i-- > 0;)
                if (entries[i].destroy)
                    entries[i].destroy(entries[i].data);
        }
    };

    Store* Find(void* ext) { return static_cast<Store*>(ext); }

    void* FindIn(void* ext, char const* key)
    {
        if (Store* s = Find(ext))
            for (Entry const& e : s->entries)
                if (e.key == key)
                    return e.data;
        return nullptr;
    }

    void PutIn(void*& ext, char const* key, void* data, McmDestroyFn destroy)
    {
        Store* s = Find(ext);
        if (!s)
        {
            s = new Store();
            ext = s;
        }
        for (Entry& e : s->entries)
            if (e.key == key)
            {
                if (e.data != data && e.destroy)
                    e.destroy(e.data);
                e.data = data;
                e.destroy = destroy;
                return;
            }
        s->entries.push_back({key, data, destroy});
    }

    void EraseIn(void* ext, char const* key)
    {
        if (Store* s = Find(ext))
            for (std::size_t i = 0; i < s->entries.size(); ++i)
                if (s->entries[i].key == key)
                {
                    if (s->entries[i].destroy)
                        s->entries[i].destroy(s->entries[i].data);
                    s->entries.erase(s->entries.begin() + i);
                    return;
                }
    }
}

void McmStoreRelease(void*& ext)
{
    delete Find(ext);
    ext = nullptr;
}

void* McmObjectDataFind(WorldObject const* object, char const* key)
{
    return FindIn(McmReservedAccess::Ext(const_cast<WorldObject&>(*object)), key);
}

void McmObjectDataPut(WorldObject* object, char const* key, void* data, McmDestroyFn destroy)
{
    PutIn(McmReservedAccess::Ext(*object), key, data, destroy);
}

void McmObjectDataErase(WorldObject* object, char const* key)
{
    EraseIn(McmReservedAccess::Ext(*object), key);
}

void* McmMapDataFind(Map const* map, char const* key)
{
    return FindIn(McmReservedAccess::Ext(const_cast<Map&>(*map)), key);
}

void McmMapDataPut(Map* map, char const* key, void* data, McmDestroyFn destroy)
{
    PutIn(McmReservedAccess::Ext(*map), key, data, destroy);
}

void McmMapDataErase(Map* map, char const* key)
{
    EraseIn(McmReservedAccess::Ext(*map), key);
}
