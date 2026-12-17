// MCM: the extension hook of the script classes. One virtual on ScriptObject, one id space, size-prefixed argument structs:
// a hook added in a later minor needs no new virtual and no new vtable slot, and a module built before it answers false.
//
//   virtual bool ScriptObject::OnMcmHook(uint32 id, McmHookArgs const* args)    default: false ("not mine")
//
// Contract (MCM-ADAPTER.md "Hooks"):
//  - every args struct starts with McmHookArgs; size is sizeof of the struct the CORE built. A module reads a field only
//    when size covers it (a newer core appends fields, never reorders), and ignores an id it does not know (returns false);
//  - the hook ids are append-only and listed here; adding one is a minor bump, changing the meaning of one is a major;
//  - the return value means "I handled it"; what the core does with it is part of the hook's description below;
//  - guarded hooks (MCM_HOOK_PLAYER_HONOR_RANK_DISPLAY and every later id): the core builds and sends the args only after a module
//    asked for the id with McmWantHook(id), at registration (before the world starts). Without one the call site costs one array
//    read, and the core does what it did before the hook existed. Every field a module does not set stays as the core filled it
//    (a "result" / "veto" / "keep" field starts at 0 = the core's own way).
#ifndef MANGOS_MCM_HOOKS_H
#define MANGOS_MCM_HOOKS_H

#include <cstdint>

struct McmHookArgs
{
    std::uint32_t size;
    std::uint32_t id;
};

#define MCM_HOOK_WANT_LIMIT 256

// A module asks the core to dispatch a guarded hook id (exported; call it while registering). Unknown ids are ignored.
void McmWantHook(std::uint32_t id);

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
    MCM_HOOK_CHAR_CREATE_EXTRA = 10, // to every WorldScript after a character was created and saved (McmHookCharCreateExtra); return value ignored
    MCM_HOOK_PLAYER_XP_RATE = 11,   // to every WorldScript before the XP of a creature kill is scaled for a Player (McmHookPlayerXpRate); a module may change the rates
    MCM_HOOK_PLAYER_PVP_STATE = 12, // to every WorldScript when Unit::SetPvP is called on a Player (McmHookPlayerPvpState); a module may change state
    MCM_HOOK_PLAYER_CAN_EQUIP = 13, // to every WorldScript when a Player equips an item and the core found no objection (McmHookPlayerCanEquip); a module may change result
    MCM_HOOK_PLAYER_HARDCORE_STATUS = 14, // to every WorldScript after Player::SetHardcoreStatus changed the status (McmHookPlayerHardcoreStatus); return value ignored
    MCM_HOOK_CHAR_DELETE = 15,      // to every WorldScript when Player::DeleteFromDB starts on a character, before anything is removed (McmHookCharDelete); return value ignored
    // guarded (McmWantHook) from here on
    MCM_HOOK_PLAYER_HONOR_RANK_DISPLAY = 16, // HonorMgr::Update before the rank byte (PLAYER_BYTES_3) and the honor bar are written (McmHookPlayerHonorRankDisplay); a module may change rank or keep both fields as they are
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

struct McmHookCharCreateExtra : McmHookArgs
{
    std::uint32_t account_id;
    std::uint32_t guid_low;         // the new character; there is no Player object yet
    std::uint32_t challenge_mask;   // the create-screen challenge bits the client sent, 0 when it sent none
};

struct McmHookPlayerXpRate : McmHookArgs
{
    void* player;                   // Player*
    std::uint32_t mode;             // 0 = XP of a kill by the player itself; 1 = base XP of a group kill (rates only; the share of each member is mode 2); 2 = one member's share of a group kill outside a dungeon (only multiplier is used)
    float kill_rate;                // in: Rate.XP.Kill; out: the rate to use
    float elite_rate;               // in: Rate.XP.Kill.Elite; out: the rate to use (applied to elites only)
    float multiplier;               // in: 1; out: a factor applied to the kill XP (after the creature modifiers, before the rate)
};

struct McmHookPlayerPvpState : McmHookArgs
{
    void* player;                   // Player*
    std::uint32_t state;            // in: the PvP state asked (0/1); out: the state to set
};

struct McmHookPlayerCanEquip : McmHookArgs
{
    void* player;                   // Player*
    void const* item;               // Item const* being equipped, may be nullptr (an item prototype is checked)
    void const* proto;              // ItemPrototype const*
    std::uint32_t result;           // in: 0 = the item may be equipped; out: an InventoryResult (EQUIP_ERR_*) to refuse it
};

struct McmHookPlayerHardcoreStatus : McmHookArgs
{
    void* player;                   // Player*
    std::uint32_t old_status;       // HARDCORE_MODE_STATUS_* before
    std::uint32_t new_status;       // HARDCORE_MODE_STATUS_* now (the status is already stored)
};

struct McmHookCharDelete : McmHookArgs
{
    std::uint32_t account_id;       // the owning account, 0 when unknown
    std::uint32_t guid_low;         // the character; it may be offline
    std::uint32_t hardcore_status;  // HARDCORE_MODE_STATUS_* from the player cache, 0 when the character is unknown
    std::uint32_t final_delete;     // 1 when the character's rows are removed for good (delete method 0), 0 when it is only hidden
};

struct McmHookPlayerHonorRankDisplay : McmHookArgs
{
    void* player;                   // Player*
    std::uint32_t rank;             // in: the rank the core shows (HonorRankInfo::rank); out: the rank to show
    std::uint32_t keep;             // in: 0; out: 1 = neither the rank byte nor the honor bar is written (the client keeps what it shows)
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
