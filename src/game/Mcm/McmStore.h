// MCM: keyed module data on a WorldObject (and on a Map). A module that needs state per creature, player, gameobject or map
// asks the core for it by a key of its own instead of keeping a global map from guid to state:
//
//   struct MyState { uint32 hits = 0; };
//   McmObjectData<MyState>(creature, "mod-x.state").hits++;      // created on first use, destroyed with the object
//
// Rules (the contract, MCM-ADAPTER.md "Reserved block and store"):
//  - the key is a string unique to the module ("<module>.<what>"); the same key on the same object is the same data;
//  - the data is created by the module and destroyed by the core when the object is destroyed, through the destroy callback
//    the module passed (the template does this for you with delete). Modules are never unloaded, so the callback stays valid;
//  - access only from the thread that owns the object's map (a map group runs on one thread, objects belong to their map);
//    the store is not locked;
//  - the key and the data pointer are the module's; the core never looks inside.
#ifndef MANGOS_MCM_STORE_H
#define MANGOS_MCM_STORE_H

class WorldObject;
class Map;

typedef void (*McmDestroyFn)(void*);

// Core functions (exported). Find returns nullptr when there is none. Put stores `data` under `key` and destroys what was there.
void* McmObjectDataFind(WorldObject const* object, char const* key);
void McmObjectDataPut(WorldObject* object, char const* key, void* data, McmDestroyFn destroy);
void McmObjectDataErase(WorldObject* object, char const* key);
void* McmMapDataFind(Map const* map, char const* key);
void McmMapDataPut(Map* map, char const* key, void* data, McmDestroyFn destroy);
void McmMapDataErase(Map* map, char const* key);

template<class T>
T& McmObjectData(WorldObject* object, char const* key)
{
    T* data = static_cast<T*>(McmObjectDataFind(object, key));
    if (!data)
    {
        data = new T();
        McmObjectDataPut(object, key, data, [](void* d) { delete static_cast<T*>(d); });
    }
    return *data;
}

template<class T>
T& McmMapData(Map* map, char const* key)
{
    T* data = static_cast<T*>(McmMapDataFind(map, key));
    if (!data)
    {
        data = new T();
        McmMapDataPut(map, key, data, [](void* d) { delete static_cast<T*>(d); });
    }
    return *data;
}

#endif
