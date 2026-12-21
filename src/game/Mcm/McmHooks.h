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
    MCM_HOOK_PLAYER_HARDCORE_STATUS = 14, // no longer fired by the core (the status is a module's); the id and McmHookPlayerHardcoreStatus stay reserved
    MCM_HOOK_CHAR_DELETE = 15,      // to every WorldScript when Player::DeleteFromDB starts on a character, before anything is removed (McmHookCharDelete); return value ignored
    // guarded (McmWantHook) from here on
    MCM_HOOK_PLAYER_HONOR_RANK_DISPLAY = 16, // HonorMgr::Update before the rank byte (PLAYER_BYTES_3) and the honor bar are written (McmHookPlayerHonorRankDisplay); a module may change rank or keep both fields as they are
    // the veto hooks below: result / veto != 0 stops what the core was about to do; the module has told the client (the core sends nothing more)
    MCM_HOOK_PLAYER_CAN_GROUP_INVITE = 17,  // GroupHandler: invite (stage 0), invite into the inviter's existing group (1), accept (2) (McmHookPlayerCanGroupInvite)
    MCM_HOOK_PLAYER_CAN_TRADE = 18,         // TradeHandler: before a trade opens between two players (McmHookPlayerCanTrade)
    MCM_HOOK_PLAYER_CAN_SEND_MAIL = 19,     // MailHandler: a mail with money, COD or an item, before the receiver is looked up (McmHookPlayerCanSendMail)
    MCM_HOOK_PLAYER_CAN_USE_AUCTION = 20,   // AuctionHouseHandler: the auctioneer is clicked (McmHookPlayerCanUseAuction)
    MCM_HOOK_AUCTION_MAIL_SEND = 21,        // AuctionHouse: before an auction mail to a character (McmHookAuctionMailSend); skip != 0 = no mail
    MCM_HOOK_LFG_MATCH_KEY = 22,            // LFGMgr: a player or a group leader joins the queue (McmHookLfgMatchKey); only equal keys are matched
    MCM_HOOK_UNIT_CAN_TARGET = 23,          // spell targeting and attack validity between players (McmHookUnitCanTarget)
    MCM_HOOK_CREATURE_CAN_AGGRO = 24,       // creature AI, guards and creature casts on a unit (McmHookCreatureCanAggro)
    MCM_HOOK_PLAYER_ENV_DAMAGE = 25,        // environmental damage, mirror timers, falls (McmHookPlayerEnvDamage)
    MCM_HOOK_PLAYER_GRACE_EVENT = 26,    // notification: a moment after which the core may give a character a short grace (falls, aggro): a transport teleport, a move on a transport, a lost socket (McmHookPlayerGraceEvent)
    MCM_HOOK_PLAYER_DISCONNECT_TIMER = 27,  // WorldSession: a lost socket keeps the character in the world this long (McmHookPlayerDisconnectTimer)
    MCM_HOOK_GM_COMMAND_TARGET = 28,        // GM commands that hurt or remove a player (.damage, .die, .fear, .kick) (McmHookGmCommandTarget)
    MCM_HOOK_PINFO_EXTRA_LINE = 29,         // .pinfo: after the guild line; a module prints lines of its own (McmHookPinfoExtraLine)
    MCM_HOOK_PLAYER_CHAT_UNKNOWN_TYPE = 30, // ChatHandler: a chat type the core does not handle (McmHookPlayerChatUnknownType); handled != 0 = no error log
    MCM_HOOK_PLAYER_BUILD_REPOP = 31,       // Player::BuildPlayerRepop after the ghost form (McmHookPlayerBuildRepop); no_corpse != 0 = the core stops there, dead without a corpse
    MCM_HOOK_PLAYER_CAN_RESURRECT = 32,     // Player::ResurrectPlayer start (McmHookPlayerCanResurrect)
    MCM_HOOK_PLAYER_RELEASE_WINDOW = 33,    // Player::KillPlayer (McmHookPlayerReleaseWindow); no_release != 0 = the client shows no release button
    MCM_HOOK_PLAYER_CAN_TAKE_QUEST = 34,    // quests: may take (stage 0), PvP flag on accept (1), details shown (2) (McmHookPlayerCanTakeQuest)
    MCM_HOOK_PLAYER_CAN_DUEL = 35,          // DuelHandler: the duel is accepted, before it starts (McmHookPlayerCanDuel)
    MCM_HOOK_UNIT_DEAL_DAMAGE = 36,         // Unit::DealDamage before the health check (McmHookUnitDealDamage)
    MCM_HOOK_UNIT_KILLED = 37,              // notification: Unit::Kill killed a player, after the kill rewards (McmHookUnitKilled)
    MCM_HOOK_CREATURE_KILL_XP = 38,         // MaNGOS::XP::Gain: the XP of a creature kill for a player or a pet, after the core computed it (McmHookCreatureKillXp)
    MCM_HOOK_PLAYER_QUEST_XP = 39,          // Player::RewardQuest: the XP of a quest reward, before it is given (McmHookPlayerQuestXp)
    MCM_HOOK_PLAYER_EXPLORE_XP = 40,        // Player::CheckAreaExploreAndOutdoor: the XP of a newly explored area, before it is given and sent (McmHookPlayerExploreXp)
    MCM_HOOK_PLAYER_REST = 41,              // the rested XP pool: its growth, its new value and the bonus of a kill (McmHookPlayerRest)
    MCM_HOOK_CREATURE_KILL_TAP = 42,        // Unit::Kill of a creature: whether its tapper gets the kill rewards although others did most of the damage (McmHookCreatureKillTap)
    MCM_HOOK_INSTANCE_RESET_PLAYERS = 43,   // DungeonMap::Reset with players inside: whether they lose instance validity (0 kill XP, homebind countdown) (McmHookInstanceResetPlayers)
    MCM_HOOK_PLAYER_HOMEBIND_EXPIRE = 44,   // notification: Player::UpdateHomebindTime, the homebind countdown of an invalid instance ended, before the teleport home (McmHookPlayerHomebindExpire)
    MCM_HOOK_HONOR_ADD = 45,                // HonorMgr::Add: honor a player gets, before it is recorded (McmHookHonorAdd)
    MCM_HOOK_HONOR_RANK = 46,               // HonorMgr::CalculateRank / CalculateRankInfo: the rank of a number of rank points, the bounds of a rank (McmHookHonorRank)
    MCM_HOOK_HONOR_MAINTENANCE = 47,        // HonorMaintenancer::DoMaintenance: the weekly pool and every character's new rank points (McmHookHonorMaintenance)
    MCM_HOOK_GM_MODIFY_HONOR = 48,          // .modify honor <field> <amount> with a field the core does not know, or a rank above the core's range (McmHookGmModifyHonor)
    MCM_HOOK_HONOR_KILL_GAIN = 49,          // HonorMgr::HonorableKillPoints / BattleGround::GetBonusHonorFromKill: the honor of one kill by the level/rank formula (McmHookHonorKillGain)
    MCM_HOOK_HONOR_KILL_REWARD = 50,        // Player::RewardHonorOnDeath: whether a dead player gives honor, and each rewarded player's share (McmHookHonorKillReward)
    MCM_HOOK_BG_BONUS_HONOR = 51,           // BattleGround::RewardBonusHonorToTeam: the bonus honor of a battleground objective or result (McmHookBgBonusHonor)
    MCM_HOOK_HONOR_PERIOD_END = 52,         // HonorMaintenancer::DoMaintenance: before the city titles of a weekly period are assigned, and after its rank points are written (McmHookHonorPeriodEnd)
    MCM_HOOK_HONOR_UPDATE = 53,             // HonorMgr::Update: before the rank is computed from the rank points (McmHookHonorUpdate)
    MCM_HOOK_BG_REPUTATION = 54,            // BattleGround::RewardReputationToTeam: the reputation every player of a team gets (McmHookBgReputation)
    MCM_HOOK_PVP_KILL_REWARD = 55,          // notification: Player::RewardSinglePlayerAtKill of a player or of a unit a player charms or owns (McmHookPvpKillReward)
    MCM_HOOK_PLAYER_KILLED = 56,            // notification: the end of Player::KillPlayer, the corpse state is set (McmHookPlayerKilled)
    MCM_HOOK_PLAYER_SAVE = 57,              // notification: Player::SaveToDB inside its transaction, after the characters row was written (McmHookPlayerSave)
    MCM_HOOK_CHAR_ENUM_FLAGS = 58,          // the character list: the character flags of one entry before they are sent (McmHookCharEnumFlags)
    MCM_HOOK_UNIT_ATTACK_OUTCOME = 59,      // notification: Unit::ProcSkillsAndReactives, a melee or ranged attack was a crit, parry, dodge or block, after the core's reactive states (McmHookUnitAttackOutcome)
    MCM_HOOK_BG_PREMATURE_WINNER = 60,      // BattleGround::Update: the winner when the premature finish timer of a battleground runs out (McmHookBgPrematureWinner)
    MCM_HOOK_LAB_ENCOUNTER = 61,            // module to module: the lab module's .lab instance done asks every WorldScript whether a map's instance data offers an encounter (phase 0) and tells it the encounter is done (phase 1) (McmHookLabEncounter); the core never fires it
    MCM_HOOK_BOT_REPOP_ENTRANCE = 62,       // Player::RepopAtGraveyard: a module-managed bot released inside a dungeon says it is a bot and may name the door it revives at (McmHookBotRepopEntrance)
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
    std::uint32_t share;            // mode 2 only (since minor 48): in: the member's share; out: the share to use, before multiplier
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
    std::uint32_t old_status;
    std::uint32_t new_status;
};

struct McmHookCharDelete : McmHookArgs
{
    std::uint32_t account_id;       // the owning account, 0 when unknown
    std::uint32_t guid_low;         // the character; it may be offline
    std::uint32_t hardcore_status;  // reserved: always 0 (a module that keeps a status looks it up by guid_low)
    std::uint32_t final_delete;     // 1 when the character's rows are removed for good (delete method 0), 0 when it is only hidden
    std::uint32_t force_final;      // in: 0; out: 1 = remove the rows for good even where the core would only hide the character
};

struct McmHookPlayerHonorRankDisplay : McmHookArgs
{
    void* player;                   // Player*
    std::uint32_t rank;             // in: the rank the core shows (HonorRankInfo::rank); out: the rank to show
    std::uint32_t keep;             // in: 0; out: 1 = neither the rank byte nor the honor bar is written (the client keeps what it shows)
    std::uint32_t bar;              // since minor 51: in: the honor bar byte the core computed; out: the byte written (with keep = 0)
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


struct McmHookPlayerCanGroupInvite : McmHookArgs
{
    void* player;                   // Player*: the inviter (stage 0, 1) or the one who accepts (stage 2)
    void* target;                   // Player*: the invited (stage 0, 1); stage 2: the same as player
    void* group;                    // Group*: the group joined (stage 1, 2), nullptr at stage 0
    std::uint32_t stage;            // 0 invite, 1 invite into an existing group, 2 accept
    std::uint32_t result;           // out: 1 = refused
};

struct McmHookPlayerCanTrade : McmHookArgs
{
    void* player;                   // Player*: the one who opens the trade
    void* other;                    // Player*
    std::uint32_t result;           // out: 1 = refused
};

struct McmHookPlayerCanSendMail : McmHookArgs
{
    void* player;                   // Player*: the sender
    std::uint64_t receiver_guid;    // ObjectGuid raw value of the receiver; it may be offline
    std::uint32_t money;
    std::uint32_t cod;
    std::uint32_t has_item;         // 1 = an item is attached
    std::uint32_t result;           // out: 1 = refused
};

struct McmHookPlayerCanUseAuction : McmHookArgs
{
    void* player;                   // Player*
    std::uint64_t auctioneer_guid;  // ObjectGuid raw value
    std::uint32_t result;           // out: 1 = refused
};

enum McmAuctionMailKind : std::uint32_t
{
    MCM_AUCTION_MAIL_OUTBID = 0,            // the old bidder's money back
    MCM_AUCTION_MAIL_CANCELLED_BIDDER = 1,  // the bidder's money back when the owner cancels
    MCM_AUCTION_MAIL_WON = 2,               // the item to the buyer
    MCM_AUCTION_MAIL_SUCCESSFUL = 3,        // the money to the owner
    MCM_AUCTION_MAIL_EXPIRED = 4,           // the item back to the owner
};

struct McmHookAuctionMailSend : McmHookArgs
{
    std::uint64_t character_guid;   // ObjectGuid raw value of the receiver; it may be offline
    std::uint32_t kind;             // McmAuctionMailKind
    std::uint32_t skip;             // out: 1 = no mail (what it carried is lost)
};

struct McmHookLfgMatchKey : McmHookArgs
{
    void* player;                   // Player*: the queued player or the group leader
    std::uint32_t key;              // in: 0; out: players and groups are matched only with an equal key
};

struct McmHookUnitCanTarget : McmHookArgs
{
    void const* caster;             // WorldObject const*: the caster (stage 0, 1) or the attacker (stage 2)
    void const* caster_player;      // Player const*: the player behind the caster (owner of a game object), may be nullptr at stage 1
    void const* target;             // Unit const*
    void const* spell_info;         // SpellEntry const*, nullptr at stage 2
    std::uint32_t stage;            // 0 explicitly selected spell target, 1 friendly area target, 2 attack on a PvP-flagged player
    std::uint32_t result;           // out: 1 = not a valid target (0: SPELL_FAILED_BAD_TARGETS, 1: left out, 2: not attackable)
};

struct McmHookCreatureCanAggro : McmHookArgs
{
    void const* creature;           // Creature const*
    void const* target;             // Unit const*
    void const* spell_info;         // SpellEntry const*, stage 4 only
    std::uint32_t stage;            // 0 proximity aggro (BasicAI), 1 pet may attack (PetAI), 2 line of sight (PetEventAI), 3 civilian calls guards, 4 charm spell cast with CF_IGNORE_HARDCORE_TARGETS
    std::uint32_t result;           // out: 1 = refused (stage 4: SPELL_FAILED_BAD_TARGETS)
};

struct McmHookPlayerEnvDamage : McmHookArgs
{
    void* player;                   // Player*
    std::uint32_t stage;            // 0 Player::EnvironmentalDamage start, 1 mirror timer activation, 2 fall under the map, 3 fall damage computed
    std::uint32_t type;             // stage 0: EnvironmentalDamageType, 1: MirrorTimer::Type, 2, 3: DAMAGE_FALL_TO_VOID / DAMAGE_FALL
    std::uint32_t damage;           // stage 0, 3: in/out the damage; 1, 2: 0
    std::uint32_t veto;             // out: 1 = no damage (0, 3), timer not active (1), only the graveyard teleport (2)
};

struct McmHookPlayerGraceEvent : McmHookArgs
{
    void* player;                   // Player*
    std::uint32_t stage;            // 0 a transport teleported the player, 1 movement on a transport, 2 the socket was lost (Player::OnDisconnected; the character stays in the world)
};

struct McmHookPlayerDisconnectTimer : McmHookArgs
{
    void* player;                   // Player*
    std::uint32_t timer_ms;         // in: the core's delay (120000); out: the delay to use
};

struct McmHookGmCommandTarget : McmHookArgs
{
    void* handler;                  // ChatHandler*
    void* target;                   // Unit*: the command's target
    char const* command;            // "damage", "die", "fear", "kick"
    char const* args;               // the command's arguments, may be nullptr
    std::uint32_t result;           // out: 1 = refused; the module printed why (the core marks the error as sent)
};

struct McmHookPinfoExtraLine : McmHookArgs
{
    void* handler;                  // ChatHandler*
    std::uint64_t target_guid;      // ObjectGuid raw value
    std::uint32_t account_id;
    std::uint32_t online;           // 1 = the character is online
};

struct McmHookPlayerChatUnknownType : McmHookArgs
{
    void* player;                   // Player*
    std::uint32_t type;             // ChatMsg
    std::uint32_t lang;             // Language
    char const* message;
    std::uint32_t handled;          // out: 1 = the module handled it
};

struct McmHookPlayerBuildRepop : McmHookArgs
{
    void* player;                   // Player*: a ghost now
    std::uint32_t no_corpse;        // out: 1 = no corpse; the core clears the death timer, sets DEAD and stops
};

struct McmHookPlayerCanResurrect : McmHookArgs
{
    void* player;                   // Player*
    std::uint32_t force;            // the core's force argument of ResurrectPlayer
    std::uint32_t result;           // out: 1 = stays dead
};

struct McmHookPlayerReleaseWindow : McmHookArgs
{
    void* player;                   // Player*
    std::uint32_t no_release;       // out: 1 = PLAYER_FIELD_BYTE_NO_RELEASE_WINDOW instead of the release timer
};

struct McmHookPlayerCanTakeQuest : McmHookArgs
{
    void* player;                   // Player*
    void const* quest;              // Quest const*
    std::uint32_t stage;            // 0 Player::CanTakeQuest, 1 a PvP quest is accepted (PvP flag), 2 quest details were sent
    std::uint32_t msg;              // stage 0: 1 = the core would tell the player why not
    std::uint32_t result;           // out: stage 0: 1 = cannot take; 1: 1 = no PvP flag; 2: ignored
};

struct McmHookPlayerCanDuel : McmHookArgs
{
    void* player;                   // Player*: the one who accepts
    void* target;                   // Player*: the opponent
    std::uint32_t result;           // out: 1 = refused
};

struct McmHookUnitDealDamage : McmHookArgs
{
    void* attacker;                 // Unit*
    void* victim;                   // Unit*
    void const* spell_info;         // SpellEntry const*, may be nullptr
    std::uint32_t stage;            // 0 before the health check (damage in/out), 1 the damage would kill (veto)
    std::uint32_t damage;           // in/out at stage 0
    std::uint32_t veto;             // out at stage 1: 1 = no damage is dealt (DealDamage returns 0)
};

struct McmHookCreatureKillXp : McmHookArgs
{
    void const* unit;               // Unit const*: the player or the pet the XP is computed for
    void const* creature;           // Creature const*: the killed creature
    std::uint32_t mode;             // 0 = a kill of the unit itself (its own rates), 1 = the base XP of a group kill (shared afterwards)
    std::uint32_t xp;               // in: the XP the core computed (0 included); out: the XP to use
};

struct McmHookPlayerQuestXp : McmHookArgs
{
    void* player;                   // Player*
    void const* quest;              // Quest const*
    std::uint32_t rewarded_before;  // 1 when the quest was rewarded to this character before (a repeatable quest done again)
    std::uint32_t base_xp;          // in: Quest::XPValue for the player's level; out: the XP before the rate
    float rate;                     // in: Rate.XP.Quest; out: the rate. The XP shown in the reward window is uint32(base_xp * rate)
    float give_multiplier;          // in: 1; out: a factor of the XP given (not of the XP shown), cut to a whole number
};

struct McmHookPlayerExploreXp : McmHookArgs
{
    void* player;                   // Player*
    std::uint32_t area_id;          // the explored area (AreaTable id)
    std::uint32_t area_level;       // its exploration level
    std::uint32_t xp;               // in: the core's XP; out: the XP given and sent in the exploration packet
};

struct McmHookPlayerRest : McmHookArgs
{
    void* player;                   // Player*
    std::uint32_t stage;            // 0 = the growth of the pool over seconds (value: the growth); 1 = a new value of the pool (value, cap);
                                    // 2 = the rested bonus of a kill worth xp (value: the bonus, taken from the pool when positive)
    std::uint32_t seconds;          // stage 0: the time the pool grows for
    std::uint32_t offline;          // stage 0: 1 for the time logged out
    std::uint32_t in_rest_place;    // stage 0: 1 logged out in a rest place; online the player's rest type (RestType)
    std::uint32_t xp;               // stage 2: the XP of the kill
    float value;                    // in: the core's value; out: the value to use
    float cap;                      // stage 1: in: the core's maximum of the pool; out: the maximum to use
};

struct McmHookCreatureKillTap : McmHookArgs
{
    void const* creature;           // Creature const*: the killed creature
    std::uint32_t allowed;          // in: Creature::IsLootAllowedDueToDamageOrigin; out: 1 = the tapper (player or group) gets loot, XP and reputation
};

struct McmHookInstanceResetPlayers : McmHookArgs
{
    void* map;                      // DungeonMap*: the instance being reset, with players inside
    std::uint32_t map_id;
    std::uint32_t instance_id;
    std::uint32_t method;           // InstanceResetMethod: 1 global, 2 group disband, 3 group join, 4 respawn delay (never 0: "reset all" only warns)
    std::uint32_t is_raid;          // 1 for a raid map
    std::uint32_t invalidate;       // in: 1 when the core marks the players inside invalid (global reset); out: 1 = every player inside
                                    // loses instance validity (no kill XP, the homebind countdown starts), 0 = none does
};

struct McmHookUnitKilled : McmHookArgs
{
    void* killer;                   // Unit*
    void* victim;                   // Player*
    void const* spell_info;         // SpellEntry const*, may be nullptr
};

struct McmHookPlayerHomebindExpire : McmHookArgs
{
    void* player;                   // Player*: still in the instance; the core teleports it to its homebind right after the hook
    std::uint32_t death_state;      // DeathState of the player when the countdown ended (3 = DEAD, a released ghost)
};

struct McmHookHonorAdd : McmHookArgs
{
    void* player;                   // Player*: who gets the honor
    void const* source;             // Unit const*: the victim or the giver, nullptr = none (a bonus, a command)
    std::uint32_t type;             // HonorType: 1 honorable kill, 2 dishonorable kill, 3 bonus, 4 quest, 5 other
    std::uint32_t week_begin_day;   // the game day the current honor week began
    float cp;                       // the honor the core was given (never 0)
    float old_rank_points;          // the player's rank points before this honor
    float rank_points;              // in: the core's new rank points (a dishonorable kill lowers them by cp, not below 0; else unchanged);
                                    // out: the rank points to keep
    float record_cp;                // in: cp; out: what the honor record of the day keeps (the weekly pool, "Yesterday" and "This week")
    float credit;                   // in: the honor shown in the PvP credit (cp; -cp for a dishonorable kill); out: the honor shown, 0 = no credit packet
    std::uint32_t creature_credit_rank; // in: 0; out: the rank shown in the credit for a creature that is not a racial leader
    std::uint32_t skip;             // out: 1 = nothing is recorded or shown (HonorMgr::Add returns false)
};

struct McmHookHonorRank : McmHookArgs
{
    std::uint32_t stage;            // 0 = the rank of rank_points (CalculateRank), 1 = the bounds of rank (CalculateRankInfo)
    float rank_points;              // stage 0: the rank points asked about (negative = dishonorable ranks)
    std::uint32_t total_hk;         // stage 0: the lifetime honorable kills the caller passed (0 when it passed none)
    std::uint32_t rank;             // internal rank 0..18 (0 none, 1-4 negative, 5-18 visual 1-14); stage 0: in the core's, out the rank; stage 1: the rank asked about
    std::int32_t visual_rank;       // in: the core's; out: the visual rank (-4..14)
    float min_rp;                   // in: the core's; out: the rank points where the rank begins
    float max_rp;                   // in: the core's; out: the rank points where the next rank begins
    std::uint32_t positive;         // in: the core's (stage 1: the caller's); out: 1 = an honorable rank, 0 = a dishonorable one
};

struct McmHookHonorMaintenance : McmHookArgs
{
    std::uint32_t stage;            // 0 = a weekly period begins, before the standing lists; 1 = one character, after the core computed its new rank points
    std::uint32_t no_standing;      // stage 0: in: 0; out: 1 = no weekly pool: nobody gets a standing and every character only decays (core's RpDecay)
    std::uint32_t guid;             // stage 1: the character (low guid)
    std::uint32_t level;            // stage 1
    std::uint32_t hk;               // stage 1: honorable kills of the week
    std::uint32_t dk;               // stage 1: dishonorable kills of the week
    float cp;                       // stage 1: the honor recorded in the week
    float old_rp;                   // stage 1: the rank points before the maintenance
    std::uint32_t highest_rank;     // stage 1: the highest internal rank reached before the maintenance
    float earning;                  // stage 1: the rank points the pool gave (0 without a standing); in/out (only reported)
    float new_rp;                   // stage 1: in: the core's new rank points; out: the rank points to keep
    std::uint32_t standing;         // stage 1: in: the core's standing (0 = none); out: the standing to keep
};

struct McmHookGmModifyHonor : McmHookArgs
{
    void* handler;                  // ChatHandler*
    void* target;                   // Player*: the selected player
    char const* field;              // the field the GM typed; also "rank" (abbreviated as typed) with a rank of HONOR_RANK_COUNT or more, which the core refuses
    std::int32_t amount;
    std::uint32_t handled;          // out: 1 = the module did it and printed the answer (the core prints nothing more)
};

struct McmHookHonorKillGain : McmHookArgs
{
    std::uint32_t kind;             // 0 = an honorable kill of a player (HonorMgr::HonorableKillPoints); 1 = one bonus honor unit of a
                                    // battleground (BattleGround::GetBonusHonorFromKill: a kill of a rank 1 victim at the bracket's maximum level)
    void* killer;                   // Player* (kind 0), else nullptr
    void* victim;                   // Player* (kind 0), else nullptr
    void* battleground;             // BattleGround* (kind 1), else nullptr
    std::uint32_t killer_level;
    std::uint32_t victim_level;
    std::uint32_t victim_rank;      // the victim's visual rank (kind 1: 1)
    std::uint32_t total_kills;      // earlier kills of this victim by the killer today (kind 1: 0)
    std::uint32_t group_size;       // the divisor the caller passed (1 for both kinds today)
    float gain;                     // in: the core's honor; out: the honor (kind 1: the core keeps the whole part and multiplies it by the kills)
};

struct McmHookHonorKillReward : McmHookArgs
{
    std::uint32_t stage;            // 0 = a player died and the core is about to share its honor; 1 = one rewarded player's points
    void* victim;                   // Player*: the dead player
    void* rewarded;                 // stage 1: Player* who gets the points
    float share;                    // stage 1: the damage share with the group rate (what the formula's honor was multiplied by)
    std::int32_t points;            // stage 1: in: the core's points (formula x share, then x the honor gain aura, each truncated);
                                    // out: the points given (0 or less = none)
    std::uint32_t skip;             // stage 0: out: 1 = nobody gets honor for this death
};

// what a battleground's bonus honor is for (McmHookBgBonusHonor::reason)
enum McmBgHonorReason : std::uint32_t
{
    MCM_BG_HONOR_OTHER = 0,
    MCM_BG_HONOR_WS_FLAG_CAPTURED = 1,      // the capturing team
    MCM_BG_HONOR_WS_WIN = 2,                // the winner
    MCM_BG_HONOR_WS_WIN_WEEKEND = 3,        // the winner, in addition, on the battleground's weekend
    MCM_BG_HONOR_WS_WEEKEND_COMPLETE = 4,   // both teams at the end, on the weekend
    MCM_BG_HONOR_AB_TICK = 5,               // a team's resource tick
    MCM_BG_HONOR_AB_WIN = 6,                // the winner (twice on the weekend, one hook each)
    MCM_BG_HONOR_AV_BOSS = 7,               // the general killed (with the short-game modifier)
    MCM_BG_HONOR_AV_CAPTAIN = 8,
    MCM_BG_HONOR_AV_COMMANDER = 9,
    MCM_BG_HONOR_AV_TOWER = 10,             // a tower destroyed
    MCM_BG_HONOR_AV_SURVIVING_TOWERS = 11,  // at the end, by count (with the modifier)
    MCM_BG_HONOR_AV_GRAVES = 12,            // at the end, by count (with the modifier)
    MCM_BG_HONOR_AV_MINES = 13,             // at the end, by count (with the modifier)
    MCM_BG_HONOR_AV_SURVIVING_CAPTAIN = 14,
    MCM_BG_HONOR_AV_WEEKEND_COMPLETE = 15,  // both teams at the end, on the weekend
    MCM_BG_HONOR_AV_WEEKEND_WIN = 16,       // the winner, in addition, on the weekend
};

struct McmHookBgBonusHonor : McmHookArgs
{
    void* battleground;             // BattleGround*
    std::uint32_t bg_type_id;       // BattleGroundTypeId
    std::uint32_t bracket;          // BattleGround::GetLevelRangeIndex (0 = level 1, 1 = 2-9, 2 = 10-19 ... 7 = 60)
    std::uint32_t reason;           // McmBgHonorReason
    std::uint32_t weekend;          // 1 = the battleground's weekend holiday is active
    std::uint32_t team;             // Team that gets it
    std::uint32_t honor;            // in: the core's honor; out: the honor every player of the team gets (0 = none)
};

struct McmHookHonorPeriodEnd : McmHookArgs
{
    std::uint32_t stage;            // 0 = before the core assigns the city titles (only when PvP.CityProtector is on); 1 = after the rank points,
                                    // highest ranks and last-week kills of the period are written to the characters table
    std::uint32_t city_protector;   // PvP.CityProtector (1 = on)
    std::uint32_t skip;             // stage 0: in: 0; out: 1 = the core does not assign the city titles of this period
};

struct McmHookHonorUpdate : McmHookArgs
{
    void* player;                   // Player*
    float rank_points;              // in: the player's rank points; out: the rank points to keep (the rank and the honor fields are computed from them)
};

struct McmHookBgReputation : McmHookArgs
{
    void* battleground;             // BattleGround*
    std::uint32_t bg_type_id;       // BattleGroundTypeId
    std::uint32_t weekend;          // 1 = the battleground's weekend holiday is active
    std::uint32_t faction_id;       // the faction the reputation is for
    std::uint32_t team;             // Team that gets it
    std::uint32_t reputation;       // in: the core's reputation; out: the reputation every player of the team gets, before the player's own gain rate (0 = none)
};

struct McmHookPvpKillReward : McmHookArgs
{
    void* killer;                   // Player*: the player who gets the kill reward alone (not in a group)
    void* victim;                   // Unit*: a player, or a creature a player charms or owns (pet, guardian, charmed unit)
    std::uint32_t victim_is_player; // 1 = the victim is a player
};

struct McmHookPlayerKilled : McmHookArgs
{
    void* player;                   // Player*: in the corpse state, the release window or timer already set
    std::uint32_t just_died;        // 1 when the player came from JUST_DIED (a new death), 0 for a corpse state set again (a relog)
};

struct McmHookPlayerSave : McmHookArgs
{
    void* player;                   // Player*: CharacterDatabase has the save's transaction open; a statement sent now joins it
                                    // (the characters row is a REPLACE: a column the core does not write is back at its default)
};

struct McmHookCharEnumFlags : McmHookArgs
{
    std::uint32_t guid_low;         // the listed character; it is offline
    std::uint32_t flags;            // in: the core's CHARACTER_FLAG_* bits; out: the bits to send
};

struct McmHookUnitAttackOutcome : McmHookArgs
{
    void* unit;                     // Unit*: the side whose reactions are updated (the attacker, or the victim when is_victim is 1)
    void* target;                   // Unit*: the other side of the attack
    std::uint32_t proc_extra;       // PROC_EX_* of the attack (at least one of crit, parry, dodge, block)
    std::uint32_t is_victim;        // 1 = unit was attacked, 0 = unit attacked
    std::uint32_t att_type;         // WeaponAttackType
    std::uint32_t spell_id;         // the attack's spell, 0 for a white swing
};

struct McmHookLabEncounter : McmHookArgs
{
    void* map;                      // Map*: the map the game master stands on
    void* gm;                       // Player*: the game master who typed the command
    std::uint32_t type;             // the instance data slot
    std::uint32_t phase;            // 0 = is the encounter offered, 1 = the slot was set DONE, run what the real fight leaves behind
    std::uint32_t offered;          // phase 0, out: 1 = this instance data lets the lab mark the slot DONE
};

struct McmHookBgPrematureWinner : McmHookArgs
{
    void* battleground;             // BattleGround*
    std::uint32_t bg_type_id;       // BattleGroundTypeId
    std::uint32_t winner;           // in: the core's winner (the team that still has the minimum players, else TEAM_NONE 0); out: the Team that wins (0 = none)
};

struct McmHookBotRepopEntrance : McmHookArgs
{
    void* player;                   // Player* released inside a dungeon (dead, in a map that IsDungeon)
    std::uint32_t map_id;           // the dungeon
    float x, y, z;                  // where the player died: the corpse if it is in this map, else the player
    std::uint32_t managed;          // in: 0; out: 1 = the player is a module-managed bot: the core revives it just inside the entrance instead of at the outdoor graveyard
    std::uint32_t trigger_id;       // in: 0; out: the area trigger id of the door to revive at (0 = the dungeon's default entrance). Taken only when it is a registered entrance into map_id with valid coordinates
};

#endif
