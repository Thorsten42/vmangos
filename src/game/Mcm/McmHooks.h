// MCM: the extension hook of the script classes. One virtual on ScriptObject, one id space, size-prefixed argument structs:
// a hook added in a later minor needs no new virtual and no new vtable slot, and a module built before it answers false.
//
//   virtual bool ScriptObject::OnMcmHook(uint32 id, McmHookArgs const* args)    default: false ("not mine")
//
// Contract (MCM-ADAPTER.md "Hooks"):
//  - every args struct starts with McmHookArgs; size is sizeof of the struct the CORE built. A module reads a field only
//    when size covers it (a newer core appends fields, never reorders), and ignores an id it does not know (returns false);
//  - the hook ids are append-only and listed here; adding one is a minor bump, changing the meaning of one is a major;
//  - the return value means "I handled it"; what the core does with it is part of the hook's description below.
#ifndef MANGOS_MCM_HOOKS_H
#define MANGOS_MCM_HOOKS_H

#include <cstdint>

struct McmHookArgs
{
    std::uint32_t size;
    std::uint32_t id;
};

enum McmHookId : std::uint32_t
{
    MCM_HOOK_NONE = 0,
    MCM_HOOK_WORLD_STARTED = 1,     // to every WorldScript after OnStartup; return value only counted (logged)
    MCM_HOOK_SPELL_HIT_UNIT = 2,    // to every WorldScript when a spell cast by a Player hits another Player (no miss); return value ignored
    MCM_HOOK_PLAYER_EXPLORE_AREA = 3, // to every WorldScript when a Player uncovers a new area (McmHookPlayerExploreArea); return value ignored
    MCM_HOOK_COUNT
};

struct McmHookPlayerExploreArea : McmHookArgs
{
    void* player;                   // Player*
    std::uint32_t area_id;          // AreaEntry::Id
    std::uint32_t explore_flag;     // AreaEntry::ExploreFlag (bit in PLAYER_EXPLORED_ZONES_1..)
};

struct McmHookWorldStarted : McmHookArgs
{
    std::uint32_t world_scripts;    // WorldScript objects registered at this point
};

struct McmHookSpellHitUnit : McmHookArgs
{
    void* caster;                   // Unit* (the casting Player)
    void* target;                   // Unit* (the Player hit)
    void const* spell_info;         // SpellEntry const*
};

#endif
