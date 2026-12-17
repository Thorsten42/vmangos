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
    MCM_HOOK_OBJECT_SCALE = 4,      // to every WorldScript before a Creature / GameObject takes its scale (McmHookObjectScale); a module may change scale
    MCM_HOOK_WAYPOINT_MOVE_OPTIONS = 5, // to every WorldScript before a waypoint move is launched (McmHookWaypointMoveOptions); a module may change move_options
    MCM_HOOK_PLAYER_GOSSIP_HELLO = 6, // to every WorldScript when a Player opens a creature's gossip (McmHookPlayerGossipHello); return value ignored
    MCM_HOOK_PLAYER_EQUIP_ITEM = 7, // to every WorldScript when a Player equips an item (McmHookPlayerEquipItem); return value ignored
    MCM_HOOK_PLAYER_RESPEC_COST = 8, // to every WorldScript when the talent reset cost of a Player is asked (McmHookPlayerRespecCost); a module may change cost, return true = the reset is free
    MCM_HOOK_PLAYER_REMOVE_TRANSMOGS_TO_ITEM = 9, // to every WorldScript when Player::RemoveTransmogsToItem is called (McmHookPlayerRemoveTransmogs); return value ignored
    MCM_HOOK_COUNT
};

struct McmHookPlayerExploreArea : McmHookArgs
{
    void* player;                   // Player*
    std::uint32_t area_id;          // AreaEntry::Id
    std::uint32_t explore_flag;     // AreaEntry::ExploreFlag (bit in PLAYER_EXPLORED_ZONES_1..)
};

struct McmHookObjectScale : McmHookArgs
{
    void* object;                   // WorldObject* (Creature or GameObject), not yet in the world
    float scale;                    // in: the template scale; out: the scale to use
};

struct McmHookWaypointMoveOptions : McmHookArgs
{
    void* creature;                 // Creature*
    std::uint32_t path_origin;      // WaypointPathOrigin
    std::uint32_t point_id;         // key of the node moved to (creature_movement.point - 1)
    std::uint32_t move_options;     // in: the options of the move (MOVE_* bits); out: the options to use
};

struct McmHookPlayerGossipHello : McmHookArgs
{
    void* player;                   // Player*
    void* creature;                 // Creature* the player talks to
};

struct McmHookPlayerEquipItem : McmHookArgs
{
    void* player;                   // Player*
    void* item;                     // Item* being equipped
};

struct McmHookPlayerRespecCost : McmHookArgs
{
    void* player;                   // Player*
    std::uint32_t cost;             // in: the cost in copper; out: the cost to use
};

struct McmHookPlayerRemoveTransmogs : McmHookArgs
{
    void* player;                   // Player*
    std::uint32_t item_id;          // the item entry whose appearance is removed from the collection and from the items that show it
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
