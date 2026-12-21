// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (C) 2026 the MCM contributors
// mod-lab: the lab's chat commands for a test world. A release world does not load this module.
// The core carries only the seams (game/Mcm/McmLab.h: timer scale, decision clock offset, roll hooks); the commands and the
// force tables live here.

#include "Common.h"
#include "Unit.h"
#include "Player.h"
#include "Log.h"
#include "WorldSession.h"
#include "ScriptObjects.h"
#include "Chat.h"
#include "Mcm/McmLab.h"
#include "lab_roll.h"
#include "World.h"
#include "Config/Config.h"
#include "Log.h"
#include "lab_trace.h"
#include "LabSelectorHook.h"
#include "Map.h"
#include "InstanceData.h"
#include "AI/ScriptedInstance.h"
#include "Mcm/McmHooks.h"
#include "LFG/LFGMgr.h"
#include "Item.h"
#include "ObjectMgr.h"
#include "ObjectAccessor.h"
#include "../../mod-custom-merchant/src/mod_custom_merchant_currency.h"
#include "Creature.h"
#include "CreatureAI.h"
#include "MoveSplineInit.h"
#include "MoveSpline.h"
#include "MotionMaster.h"
#include <cmath>

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <map>

namespace
{
    std::string DecisionClockLine()
    {
        std::tm const tmv = McmLabLocalTime();
        char buf[32];
        std::strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", &tmv);
        char line[96];
        snprintf(line, sizeof(line), "Decision clock: %s (offset %d s)", buf, McmLabClockOffset());
        return line;
    }

    // the event decisions re-run on the next world tick
    void WakeEventDecisions()
    {
        sWorld.SetWorldUpdateTimer(WUPDATE_EVENTS, uint32(sWorld.GetWorldUpdateTimerInterval(WUPDATE_EVENTS)) + 1);
    }
}

// .lab bot: players the lab declares module-managed bots, to prove the core's bot seams without the TortoiseBots module
// (MCM_HOOK_BOT_REPOP_ENTRANCE, PlayerScript::IsManagedBot / GetBotRoles). Nothing is declared until a command does it.
namespace
{
    struct LabBotProbe { uint32 roles; uint32 door; };
    std::map<ObjectGuid, LabBotProbe> g_labBots;
}

// a friend of ChatHandler (Chat.h): the handlers use its protected members
struct LabCommandAccess
{
    static bool DebugClockShow(ChatHandler* ch, char*)
    {
        time_t const real = time(nullptr);
        std::tm realTm = {};
#ifdef _WIN32
        localtime_s(&realTm, &real);
#else
        localtime_r(&real, &realTm);
#endif
        char buf[32];
        std::strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", &realTm);
        ch->PSendSysMessage("Real clock: %s", buf);
        ch->PSendSysMessage("%s", DecisionClockLine().c_str());
        return true;
    }

    static bool DebugClockOffset(ChatHandler* ch, char* args)
    {
        int32 seconds = 0;
        if (!ch->ExtractInt32(&args, seconds))
        {
            ch->SendSysMessage("Usage: .debug clock offset <seconds> (whole minutes, -34560000..34560000)");
            ch->SetSentErrorMessage(true);
            return false;
        }
        if (!McmLabSetClockOffset(seconds))
        {
            ch->SendSysMessage("Decision clock offset must be whole minutes within -34560000..34560000 s (400 days).");
            ch->SetSentErrorMessage(true);
            return false;
        }
        WakeEventDecisions();
        sLog.Out(LOG_BASIC, LOG_LVL_BASIC, "Decision clock offset %d s", seconds);
        ch->PSendSysMessage("Decision clock offset set to %d s.", seconds);
        ch->PSendSysMessage("%s", DecisionClockLine().c_str());
        return true;
    }

    static bool DebugClockClear(ChatHandler* ch, char*)
    {
        McmLabSetClockOffset(0);
        WakeEventDecisions();
        sLog.Out(LOG_BASIC, LOG_LVL_BASIC, "Decision clock offset %d s", 0);
        ch->SendSysMessage("Decision clock offset cleared.");
        ch->PSendSysMessage("%s", DecisionClockLine().c_str());
        return true;
    }

    // A trailing word `here` makes a lab knob hold in the GM's own map instance only (McmLabInstanceKey); it is cut off the
    // arguments. Without it the knob is global as it always was. Returns the instance key, 0 for global; false when `here`
    // was given but the GM stands in no map.
    static bool TakeHere(ChatHandler* ch, char* args, uint64& key)
    {
        key = 0;
        if (!args)
            return true;
        size_t len = std::strlen(args);
        while (len && std::isspace(static_cast<unsigned char>(args[len - 1])))
            args[--len] = '\0';
        if (len < 4 || !(std::tolower(static_cast<unsigned char>(args[len - 4])) == 'h' && std::tolower(static_cast<unsigned char>(args[len - 3])) == 'e' && std::tolower(static_cast<unsigned char>(args[len - 2])) == 'r' && std::tolower(static_cast<unsigned char>(args[len - 1])) == 'e') || (len > 4 && !std::isspace(static_cast<unsigned char>(args[len - 5]))))
            return true;
        args[len - 4] = '\0';
        WorldSession* const session = ch->GetSession();
        Player* const player = session ? session->GetPlayer() : nullptr;
        key = player ? McmLabInstanceKey(player->GetMap()) : 0;
        if (!key)
        {
            ch->SendSysMessage("here: no map to hold the knob in.");
            ch->SetSentErrorMessage(true);
            return false;
        }
        return true;
    }

    static void ShowScales(ChatHandler* ch)
    {
        ch->PSendSysMessage("Lab timer scale: %.2f", McmLabScale());
        for (auto const& entry : McmLabInstanceScales())
            ch->PSendSysMessage("Lab timer scale here (map %u instance %u): %.2f", uint32((entry.first >> 32) & 0x7fffffffu), uint32(entry.first & 0xffffffffu), entry.second);
    }

    static bool DebugTimescaleSet(ChatHandler* ch, char* args)
    {
        uint64 key = 0;
        if (!TakeHere(ch, args, key))
            return false;
        float factor = 0.0f;
        if (!ch->ExtractFloat(&args, factor) || !(key ? McmLabSetScaleFor(key, factor) : McmLabSetScale(factor)))
        {
            ch->SendSysMessage("Usage: .debug timescale set <factor> [here] (0.01..1000; 10 runs a lab timer ten times faster; here = this map instance only)");
            ch->SetSentErrorMessage(true);
            return false;
        }
        sLog.Out(LOG_BASIC, LOG_LVL_BASIC, "Lab timer scale %.2f%s", factor, key ? " (one instance)" : "");
        ch->PSendSysMessage("Lab timer scale set to %.2f%s.", factor, key ? " in this instance" : "");
        ShowScales(ch);
        return true;
    }

    static bool DebugTimescaleClear(ChatHandler* ch, char* args)
    {
        uint64 key = 0;
        if (!TakeHere(ch, args, key))
            return false;
        if (key)
            McmLabClearScaleFor(key);
        else
            McmLabSetScale(1.0f);
        sLog.Out(LOG_BASIC, LOG_LVL_BASIC, "Lab timer scale cleared%s", key ? " (one instance)" : "");
        ch->SendSysMessage(key ? "Lab timer scale of this instance cleared." : "Lab timer scale cleared.");
        ShowScales(ch);
        return true;
    }

    static bool DebugTimescaleShow(ChatHandler* ch, char*)
    {
        ShowScales(ch);
        return true;
    }

    static bool LabRollForce(ChatHandler* ch, char* args)
    {
        uint64 key = 0;
        if (!TakeHere(ch, args, key))
            return false;
        uint32 entry = 0, lo = 0, hi = 0, value = 0, uses = 1;
        if (!ch->ExtractUInt32(&args, entry) || !ch->ExtractUInt32(&args, lo) || !ch->ExtractUInt32(&args, hi) || !ch->ExtractUInt32(&args, value)
            || (*args && !ch->ExtractUInt32(&args, uses)))
        {
            ch->SendSysMessage("Usage: .lab roll force <entry> <lo> <hi> <value> [uses] [here]");
            ch->SetSentErrorMessage(true);
            return false;
        }
        if (lo > hi)
        {
            ch->SendSysMessage("lab roll force: lo is above hi");
            ch->SetSentErrorMessage(true);
            return false;
        }
        LabRoll::ForceRoll(entry, lo, hi, value, uses, key);
        ch->PSendSysMessage("lab roll force %u %u-%u -> %u x%u%s", entry, lo, hi, value, uses, key ? " (this instance)" : "");
        return true;
    }

    static bool LabPickForce(ChatHandler* ch, char* args)
    {
        uint64 key = 0;
        if (!TakeHere(ch, args, key))
            return false;
        uint32 entry = 0, uses = 1;
        char* name = nullptr;
        if (!ch->ExtractUInt32(&args, entry) || !(name = ch->ExtractLiteralArg(&args)) || (*args && !ch->ExtractUInt32(&args, uses)))
        {
            ch->SendSysMessage("Usage: .lab pick force <entry> <player> [uses] [here]");
            ch->SetSentErrorMessage(true);
            return false;
        }
        if (!LabRoll::ForcePick(entry, name, uses, key))
        {
            ch->SendSysMessage("lab pick force: a player name is needed");
            ch->SetSentErrorMessage(true);
            return false;
        }
        ch->PSendSysMessage("lab pick force %u %s x%u", entry, name, uses);
        return true;
    }

    // the trace's and the lab's handlers below the struct: they take the ChatHandler by reference
    template<bool (*Fn)(ChatHandler&, char*)>
    static bool Thunk(ChatHandler* handler, char* args) { return Fn(*handler, args); }

    static bool HandleTraceMarkCommand(ChatHandler& ch, char* args);
    static bool HandleTraceOnCommand(ChatHandler& ch, char* args);
    static bool HandleTraceOffCommand(ChatHandler& ch, char* args);
    static bool HandleTraceStatusCommand(ChatHandler& ch, char* args);
    static bool HandleTraceStateCommand(ChatHandler& ch, char* args);
    static bool HandleTraceSceneCommand(ChatHandler& ch, char* args);
    static bool HandleTraceClearCommand(ChatHandler& ch, char* args);
    static bool HandleTraceAtCommand(ChatHandler& ch, char* args);
    static bool HandleLabCastFailCommand(ChatHandler& ch, char* args);
    static bool HandleLabWalkCommand(ChatHandler& ch, char* args);
    static bool HandleLabLootCommand(ChatHandler& ch, char* args);
    static bool HandleLabSelectorCommand(ChatHandler& ch, char* args);
    static bool HandleLabInstanceDoneCommand(ChatHandler& ch, char* args);

    // The player a lab state command acts on: the selected player, else the GM's own character.
    static Player* StatePlayer(ChatHandler* ch)
    {
        Player* const me = ch->GetSession() ? ch->GetSession()->GetPlayer() : nullptr;
        if (!me)
            return nullptr;
        Player* const selected = ObjectAccessor::FindPlayer(me->GetSelectionGuid());
        return selected ? selected : me;
    }

    // .lab honor set <n> -- the spendable honor of mod-custom-merchant to exactly n (its own .merchantcurrency only adds),
    // so a lab check can bring a character below a price. Reads and writes through the shared currency header.
    static bool LabHonorSet(ChatHandler* ch, char* args)
    {
        uint32 value = 0;
        if (!args || !ch->ExtractLiteralArg(&args, "set") || !ch->ExtractUInt32(&args, value))
            return false;
        Player* const target = StatePlayer(ch);
        if (!target)
            return false;
        int64 const before = mod_custom_merchant::GetPvpCurrency(target).honor;
        uint32 const now = mod_custom_merchant::ModifySpendableHonor(target, int64(value) - before);
        sLog.Out(LOG_BASIC, LOG_LVL_BASIC, "LABSTATE honor %s %u -> %u", target->GetName(), uint32(before), now);
        ch->PSendSysMessage("lab honor: %s %u -> %u", target->GetName(), uint32(before), now);
        return true;
    }

    // .lab durability <percent> -- every equipped item of the player to that percent of its maximum durability, through the core's
    // own loss path (Player::DurabilityPointsLoss: the broken state and the item's save follow), so a lab check can wear gear down
    // without a death. Nothing happens while the core's durability loss is switched off; the reply says so.
    static bool LabDurability(ChatHandler* ch, char* args)
    {
        uint32 percent = 0;
        if (!args || !ch->ExtractUInt32(&args, percent) || percent > 100)
            return false;
        Player* const target = StatePlayer(ch);
        if (!target)
            return false;
        uint32 changed = 0, items = 0;
        for (int slot = EQUIPMENT_SLOT_START; slot < EQUIPMENT_SLOT_END; ++slot)
        {
            Item* const item = target->GetItemByPos(INVENTORY_SLOT_BAG_0, slot);
            if (!item || !item->GetUInt32Value(ITEM_FIELD_MAXDURABILITY))
                continue;
            ++items;
            uint32 const max = item->GetUInt32Value(ITEM_FIELD_MAXDURABILITY);
            uint32 const wanted = uint32(uint64(max) * percent / 100);
            int32 const points = int32(item->GetUInt32Value(ITEM_FIELD_DURABILITY)) - int32(wanted);
            if (!points)
                continue;
            target->DurabilityPointsLoss(item, points);
            if (item->GetUInt32Value(ITEM_FIELD_DURABILITY) == wanted)
                ++changed;
        }
        sLog.Out(LOG_BASIC, LOG_LVL_BASIC, "LABSTATE durability %s %u%% items %u changed %u", target->GetName(), percent, items, changed);
        ch->PSendSysMessage("lab durability: %s %u%% -- %u equipped item(s) with durability, %u moved%s", target->GetName(), percent, items, changed,
            (!changed && items) ? " (already there, or the core's durability loss is off)" : "");
        return true;
    }

    // .lab refund <itemId> -- what a refund of that item does to the player's transmog collection: Player::RemoveTransmogsToItem,
    // the core call that fires MCM_HOOK_PLAYER_REMOVE_TRANSMOGS_TO_ITEM at the modules (the refund and buyback paths call it).
    static bool LabRefund(ChatHandler* ch, char* args)
    {
        uint32 itemId = 0;
        if (!args || !ch->ExtractUInt32(&args, itemId) || !itemId)
            return false;
        Player* const target = StatePlayer(ch);
        if (!target)
            return false;
        target->RemoveTransmogsToItem(itemId);
        sLog.Out(LOG_BASIC, LOG_LVL_BASIC, "LABSTATE refund %s item %u", target->GetName(), itemId);
        ch->PSendSysMessage("lab refund: %s item %u (the transmog modules were told)", target->GetName(), itemId);
        return true;
    }

    // .lab bot on [roles=<mask 1 tank|2 healer|4 damage>] [door=<area trigger id>] | off | show | roles -- declares the player a managed bot
    // (the selected player, else the GM's own character). The core then revives it just inside the dungeon entrance when it
    // releases its spirit in a dungeon (door = another registered entrance), and counts it with `roles` in the LFG queue.
    static bool LabBot(ChatHandler* ch, char* args)
    {
        Player* const target = StatePlayer(ch);
        if (!target)
            return false;
        char* const verb = ch->ExtractLiteralArg(&args);
        if (!verb)
            return false;
        if (!strcmp(verb, "on"))
        {
            LabBotProbe probe{ 0, 0 };
            while (char* word = ch->ExtractLiteralArg(&args))
            {
                if (!strncmp(word, "roles=", 6))
                    probe.roles = uint32(strtoul(word + 6, nullptr, 10)) & 7;
                else if (!strncmp(word, "door=", 5))
                    probe.door = uint32(strtoul(word + 5, nullptr, 10));
                else
                    return false;
            }
            g_labBots[target->GetObjectGuid()] = probe;
            sLog.Out(LOG_BASIC, LOG_LVL_BASIC, "LABSTATE bot on %s roles %u door %u", target->GetName(), probe.roles, probe.door);
            ch->PSendSysMessage("lab bot on: %s roles %u door %u", target->GetName(), probe.roles, probe.door);
            return true;
        }
        if (!strcmp(verb, "off"))
        {
            g_labBots.erase(target->GetObjectGuid());
            sLog.Out(LOG_BASIC, LOG_LVL_BASIC, "LABSTATE bot off %s", target->GetName());
            ch->PSendSysMessage("lab bot off: %s", target->GetName());
            return true;
        }
        if (!strcmp(verb, "roles"))
        {
            // what the LFG queue and Group::CalculateLFGRoles would count the player with: the module's mask, 0 = the class roles
            uint32 const roles = uint32(LFGMgr::GetManagedBotRoles(target));
            sLog.Out(LOG_BASIC, LOG_LVL_BASIC, "LABSTATE bot lfg roles %s %u", target->GetName(), roles);
            ch->PSendSysMessage("lab bot lfg roles: %s %u", target->GetName(), roles);
            return true;
        }
        if (!strcmp(verb, "show"))
        {
            auto const it = g_labBots.find(target->GetObjectGuid());
            if (it == g_labBots.end())
                ch->PSendSysMessage("lab bot: %s is not a managed bot", target->GetName());
            else
                ch->PSendSysMessage("lab bot: %s managed, roles %u door %u", target->GetName(), it->second.roles, it->second.door);
            return true;
        }
        return false;
    }

    // .lab equip <itemId> -- a new copy of the item straight into its equipment slot (Player::EquipNewItem: the same EquipItem path as
    // a player's equip, so the modules' equip hooks run). For a lab check whose setup needs the weapon worn and cannot rely on the client's equip.
    static bool LabEquip(ChatHandler* ch, char* args)
    {
        uint32 itemId = 0;
        if (!args || !ch->ExtractUInt32(&args, itemId) || !itemId)
            return false;
        Player* const target = StatePlayer(ch);
        if (!target)
            return false;
        // a lab character may lack the weapon skill the item needs (no skill row although the spell is known): give it, then equip
        if (ItemPrototype const* proto = sObjectMgr.GetItemPrototype(itemId))
            if (uint32 const skill = proto->GetProficiencySkill())
                if (!target->HasSkill(uint16(skill)))
                    target->SetSkill(uint16(skill), 1, 300);
        // a copy of it already worn (an earlier run) is removed first: the new equip then teaches the look to the modules again
        for (uint8 slot = EQUIPMENT_SLOT_START; slot < EQUIPMENT_SLOT_END; ++slot)
            if (Item* const worn = target->GetItemByPos(INVENTORY_SLOT_BAG_0, slot))
                if (worn->GetEntry() == itemId)
                    target->DestroyItem(INVENTORY_SLOT_BAG_0, slot, true);
        uint16 dest = 0;
        InventoryResult const res = target->CanEquipNewItem(NULL_SLOT, dest, itemId, false);
        if (res != EQUIP_ERR_OK)
        {
            ch->PSendSysMessage("lab equip: %s item %u refused (inventory result %u)", target->GetName(), itemId, uint32(res));
            return true;
        }
        Item* const item = target->EquipNewItem(dest, itemId, true);
        sLog.Out(LOG_BASIC, LOG_LVL_BASIC, "LABSTATE equip %s item %u slot %u", target->GetName(), itemId, uint32(dest & 255));
        ch->PSendSysMessage("lab equip: %s item %u %s (slot %u)", target->GetName(), itemId, item ? "worn" : "not stored", uint32(dest & 255));
        return true;
    }

    static bool LabRollList(ChatHandler* ch, char*)
    {
        ch->PSendSysMessage("%s", LabRoll::List().c_str());
        return true;
    }

    static bool LabRollClear(ChatHandler* ch, char* args)
    {
        uint64 key = 0;
        if (!TakeHere(ch, args, key))
            return false;
        uint32 entry = 0;
        if (*args && !ch->ExtractUInt32(&args, entry))
            return false;
        LabRoll::Clear(entry, key);
        ch->PSendSysMessage("lab roll cleared%s%s", entry ? "" : " (all)", key ? " in this instance" : "");
        return true;
    }
};

// .trace mark <text> -- a line in the trace of the map the GM stands in, written between two map updates
bool LabCommandAccess::HandleTraceMarkCommand(ChatHandler& ch, char* args)
{
    if (!args || !*args)
        return false;

    if (!ServerTrace::On())
    {
        ch.SendSysMessage("trace is off");
        return true;
    }

    Player* gm = ch.GetSession() ? ch.GetSession()->GetPlayer() : nullptr;
    if (!gm || !gm->GetMap())
        return false;

    Map* map = gm->GetMap();
    Unit* selection = ch.GetSelectedUnit();

    std::string const text = args;
    std::string fileName;                                   // the file name, or the reason on MARK_FAILED
    switch (LabTrace::Mark(map, gm, selection, text, fileName))
    {
        case LabTrace::MARK_OFF:
            ch.SendSysMessage("trace is off");
            return true;
        case LabTrace::MARK_NOT_TRACED:
            ch.PSendSysMessage("trace mark: map %u is not traced", map->GetId());
            return true;
        case LabTrace::MARK_FAILED:
            ch.PSendSysMessage("trace mark failed: %s", fileName.c_str());
            ch.SetSentErrorMessage(true);
            return false;
        default:
            break;
    }

    // The reply echoes the text, but `|` is the client's chat escape and would break the "trace mark <text> |" match of a test:
    // in the reply only, it becomes `/`. The file keeps the text as it was escaped for the file.
    std::string replyText = text;
    std::replace(replyText.begin(), replyText.end(), '|', '/');
    ch.PSendSysMessage("trace mark %s | map %u instance %u file %s", replyText.c_str(), map->GetId(), map->GetInstanceId(), fileName.c_str());
    sLog.Out(LOG_BASIC, LOG_LVL_BASIC, "[trace] mark %s | map %u instance %u file %s", text.c_str(), map->GetId(), map->GetInstanceId(), fileName.c_str());
    return true;
}

bool LabCommandAccess::HandleTraceOnCommand(ChatHandler& ch, char* /*args*/)
{
    std::string err;
    if (!LabTrace::SetOn(true, &err))
    {
        ch.SendSysMessage(err.c_str());
        ch.SetSentErrorMessage(true);
        return false;
    }

    ch.SendSysMessage(LabTrace::StatusText().c_str());
    return true;
}

bool LabCommandAccess::HandleTraceOffCommand(ChatHandler& ch, char* /*args*/)
{
    std::string err;
    LabTrace::SetOn(false, &err);
    ch.SendSysMessage(LabTrace::StatusText().c_str());
    return true;
}

bool LabCommandAccess::HandleTraceStatusCommand(ChatHandler& ch, char* /*args*/)
{
    ch.SendSysMessage(LabTrace::StatusText().c_str());
    return true;
}

// .trace state [<entry>|g<guid>] ... -- the state a test checks before it judges, as one JSON in numbered chat pieces
bool LabCommandAccess::HandleTraceStateCommand(ChatHandler& ch, char* args)
{
    Player* gm = ch.GetSession() ? ch.GetSession()->GetPlayer() : nullptr;
    if (!LabTrace::StateReply(ch, gm, args))
    {
        ch.SetSentErrorMessage(true);
        return false;
    }
    return true;
}

// .trace scene <entry>|g<guid> [clear=trash|none] [fresh=1] [r=<yd>] [dist=<yd>] [party=0]
bool LabCommandAccess::HandleTraceSceneCommand(ChatHandler& ch, char* args)
{
    Player* gm = ch.GetSession() ? ch.GetSession()->GetPlayer() : nullptr;
    if (!LabTrace::SceneStart(ch, gm, args))
    {
        ch.SetSentErrorMessage(true);
        return false;
    }
    return true;
}

// .trace clear [r=<yd>] [<x> <y> [<z>]]
bool LabCommandAccess::HandleTraceClearCommand(ChatHandler& ch, char* args)
{
    Player* gm = ch.GetSession() ? ch.GetSession()->GetPlayer() : nullptr;
    if (!LabTrace::ClearReply(ch, gm, args))
    {
        ch.SetSentErrorMessage(true);
        return false;
    }
    return true;
}

// .trace at creature|creature_entry|gameobject|gameobject_entry <n> [dist=<yd>]
bool LabCommandAccess::HandleTraceAtCommand(ChatHandler& ch, char* args)
{
    Player* gm = ch.GetSession() ? ch.GetSession()->GetPlayer() : nullptr;
    if (!LabTrace::AtReply(ch, gm, args))
    {
        ch.SetSentErrorMessage(true);
        return false;
    }
    return true;
}

// .lab castfail $entry $spell $word [$n] | clear | list -- a forced refusal of a creature's cast attempts, the abort paths without moving the party
bool LabCommandAccess::HandleLabCastFailCommand(ChatHandler& ch, char* args)
{
    if (!args || !*args)
        return false;
    if (ch.ExtractLiteralArg(&args, "clear"))
    {
        uint64 key = 0;
        if (!TakeHere(&ch, args, key))
            return false;
        LabTrace::CastFailClear(key);
        ch.SendSysMessage(key ? "lab castfail: cleared in this instance" : "lab castfail: cleared");
        return true;
    }
    if (ch.ExtractLiteralArg(&args, "list"))
    {
        ch.SendSysMessage(LabTrace::CastFailList().c_str());
        return true;
    }
    uint64 key = 0;
    if (!TakeHere(&ch, args, key))
        return false;
    uint32 entry = 0, spell = 0, tries = 1;
    if (!ch.ExtractUInt32(&args, entry) || !ch.ExtractUInt32(&args, spell))
        return false;
    char* word = ch.ExtractLiteralArg(&args);
    if (!word)
        return false;
    if (*args && !ch.ExtractUInt32(&args, tries))
        return false;
    std::string err;
    if (!LabTrace::CastFailSet(entry, spell, word, tries, err, key))
    {
        ch.PSendSysMessage("lab castfail: %s", err.c_str());
        ch.SetSentErrorMessage(true);
        return false;
    }
    ch.PSendSysMessage("lab castfail %u %u %s x%u%s", entry, spell, word, tries, key ? " (this instance)" : "");
    return true;
}

namespace
{
    // .lab walk: one entry per walker (guid -> generation, map); a leg event whose generation is not the current one does nothing
    struct LabWalkState { uint32 gen; uint32 map; G3D::Vector3 cur; uint32 reissues; };
    std::map<uint64, LabWalkState> g_labWalk;
    uint32 g_labWalkSeq = 0;

    void LabWalkLaunch(Unit* p, G3D::Vector3 const& to)
    {
        Movement::MoveSplineInit init(*p, "LabWalk");
        init.MoveTo(to.x, to.y, to.z);
        init.SetWalk(true);
        init.Launch();
    }

    // a bot's own AI (stay: StopMoving, then a run back to the stay spot) cancels the spline: every 250 ms the walk is put back on its current
    // leg target when the spline is gone, finished short of it, or heads elsewhere. The reissues are counted and traced, so a lab check can tell a true walk
    constexpr uint32 LAB_WALK_TICK_MS = 250;
    void LabWalkTick(Unit* p, uint32 gen)
    {
        auto it = g_labWalk.find(p->GetObjectGuid().GetRawValue());
        if (it == g_labWalk.end() || it->second.gen != gen)
            return;
        if (!p->IsInWorld() || !p->IsAlive() || p->GetMapId() != it->second.map)
        {
            g_labWalk.erase(it);
            return;
        }
        G3D::Vector3 const& cur = it->second.cur;
        float const left = (G3D::Vector3(p->GetPositionX(), p->GetPositionY(), p->GetPositionZ()) - cur).magnitude();
        if (left > 1.0f)
        {
            bool const onLeg = p->IsMoving() && !p->movespline->Finalized() && (p->movespline->FinalDestination() - cur).magnitude() < 0.5f;
            if (!onLeg)
            {
                LabWalkLaunch(p, cur);
                ++it->second.reissues;
            }
        }
        p->m_Events.AddLambdaEventAtOffset([p, gen]() { LabWalkTick(p, gen); }, LAB_WALK_TICK_MS);
    }

    // one turn of the to-and-fro, then the next one after backMs; the walk ends when the walker died, left the world or changed map
    void LabWalkLeg(Unit* p, uint32 gen, G3D::Vector3 const& a, G3D::Vector3 const& b, bool toB, uint32 backMs)
    {
        auto it = g_labWalk.find(p->GetObjectGuid().GetRawValue());
        if (it == g_labWalk.end() || it->second.gen != gen)
            return;
        if (!p->IsInWorld() || !p->IsAlive() || p->GetMapId() != it->second.map)
        {
            g_labWalk.erase(it);
            return;
        }
        // sampled before the leg's own launch: was the walker still moving when the leg came
        LabTrace::LabWalk(p, "leg", p->IsMoving(), it->second.reissues);
        it->second.cur = toB ? b : a;
        LabWalkLaunch(p, it->second.cur);
        p->m_Events.AddLambdaEventAtOffset([p, gen, a, b, toB, backMs]() { LabWalkLeg(p, gen, a, b, !toB, backMs); }, backMs);
    }
}


// .lab walk $x $y $z [$back_s] | stop -- the selected player walks a real spline to the point (IsMoving() true), and back every $back_s seconds until stop
bool LabCommandAccess::HandleLabWalkCommand(ChatHandler& ch, char* args)
{
    if (!args || !*args)
        return false;
    Player* p = ch.GetSelectedPlayer();
    if (!p || p == (ch.GetSession() ? ch.GetSession()->GetPlayer() : nullptr))
    {
        ch.SendSysMessage("lab walk: select another player (a bot), not your own character");
        ch.SetSentErrorMessage(true);
        return false;
    }
    if (ch.ExtractLiteralArg(&args, "stop"))
    {
        auto st = g_labWalk.find(p->GetObjectGuid().GetRawValue());
        uint32 const reissues = st != g_labWalk.end() ? st->second.reissues : 0;
        if (st != g_labWalk.end())
            g_labWalk.erase(st);
        LabTrace::LabWalk(p, "stop", p->IsMoving(), reissues);
        p->StopMoving(true);
        ch.SendSysMessage("lab walk stopped");
        return true;
    }
    float x = 0, y = 0, z = 0, backS = 0;
    if (!ch.ExtractFloat(&args, x) || !ch.ExtractFloat(&args, y) || !ch.ExtractFloat(&args, z))
        return false;
    if (*args && (!ch.ExtractFloat(&args, backS) || backS < 0.0f))
        return false;
    if (!p->IsInWorld() || !p->IsAlive())
    {
        ch.SendSysMessage("lab walk: the player is not alive in the world");
        ch.SetSentErrorMessage(true);
        return false;
    }
    uint32 const backMs = uint32(backS * 1000.0f);
    G3D::Vector3 const start(p->GetPositionX(), p->GetPositionY(), p->GetPositionZ());
    G3D::Vector3 const target(x, y, z);
    uint32 const gen = ++g_labWalkSeq;
    g_labWalk[p->GetObjectGuid().GetRawValue()] = LabWalkState{ gen, p->GetMapId(), target, 0 };
    LabWalkLaunch(p, target);
    LabTrace::LabWalk(p, "start", p->IsMoving(), 0);
    p->m_Events.AddLambdaEventAtOffset([p, gen]() { LabWalkTick(p, gen); }, LAB_WALK_TICK_MS);
    if (backMs)
        p->m_Events.AddLambdaEventAtOffset([p, gen, start, target, backMs]() { LabWalkLeg(p, gen, start, target, false, backMs); }, backMs);
    if (backMs)
        ch.PSendSysMessage("lab walk %s to %g %g %g (back every %g s)", p->GetName(), x, y, z, backS);
    else
        ch.PSendSysMessage("lab walk %s to %g %g %g (no return)", p->GetName(), x, y, z);
    if (p->IsBot())
        ch.SendSysMessage("lab walk: a bot's own movement is not paused; keep it on .bot stay");
    return true;
}

// .lab instance done <slot>: marks an encounter of the map's instance data DONE through its own SetData, so every DONE branch
// runs, then lets the instance data run what the real fight leaves behind. Whether a slot is offered is the instance data's say,
// asked through MCM_HOOK_LAB_ENCOUNTER.
bool LabCommandAccess::HandleLabInstanceDoneCommand(ChatHandler& ch, char* args)
{
    Player* const player = ch.GetSession() ? ch.GetSession()->GetPlayer() : nullptr;
    if (!player)
        return false;
    InstanceData* const data = player->GetMap() ? player->GetMap()->GetInstanceData() : nullptr;
    if (!data)
    {
        ch.SendSysMessage("This map has no instance data.");
        ch.SetSentErrorMessage(true);
        return false;
    }
    uint32 type;
    if (!ch.ExtractUInt32(&args, type))
        return false;

    McmHookLabEncounter hook;
    hook.size = sizeof(hook);
    hook.id = MCM_HOOK_LAB_ENCOUNTER;
    hook.map = player->GetMap();
    hook.gm = player;
    hook.type = type;
    hook.phase = 0;
    hook.offered = 0;
    ScriptRegistry<WorldScript>::ForEach([&](WorldScript* script) { script->OnMcmHook(hook.id, &hook); });
    if (!hook.offered)
    {
        // the map says which side refuses: a rows world has no event 5 row for (map, type), a module's data refuses by its own list
        ch.PSendSysMessage("This instance does not offer .lab instance done for type %u (map %u, instance data %s).", type, player->GetMapId(), typeid(*data).name());
        ch.SetSentErrorMessage(true);
        return false;
    }
    uint32 const oldState = data->GetData(type);
    data->SetData(type, DONE);
    hook.phase = 1;
    ScriptRegistry<WorldScript>::ForEach([&](WorldScript* script) { script->OnMcmHook(hook.id, &hook); });
    ch.PSendSysMessage("Instance encounter %u: state %u -> %u (DONE).", type, oldState, data->GetData(type));
    return true;
}

// ---- .lab selector: the type-36 selection (UPC_FARTHEST and the default random) on a controlled set of moving creatures ----
namespace
{
    struct LabSelUnit { char tag[4]; ObjectGuid guid; };

    // the walk of a spawned creature: back and forth between a and b, every backMs (set from its speed so it never stands), until it is despawned
    void LabSelWalkBegin(Unit* u, G3D::Vector3 const& a, G3D::Vector3 const& b, uint32 backMs)
    {
        uint32 const gen = ++g_labWalkSeq;
        g_labWalk[u->GetObjectGuid().GetRawValue()] = LabWalkState{ gen, u->GetMapId(), b, 0 };
        LabWalkLaunch(u, b);
        u->m_Events.AddLambdaEventAtOffset([u, gen]() { LabWalkTick(u, gen); }, LAB_WALK_TICK_MS);
        u->m_Events.AddLambdaEventAtOffset([u, gen, a, b, backMs]() { LabWalkLeg(u, gen, a, b, false, backMs); }, backMs);
    }

    // a passive rabbit at `dist` yd from s on the bearing `bearing` (radians from s's facing), mover: walks 8 yd tangent to its circle round s, centred on that point
    bool LabSelSpawn(Creature* s, char const* tag, float dist, float bearing, bool mover, std::vector<LabSelUnit>& units, bool cpp)
    {
        float const ang = s->GetOrientation() + bearing;
        float x = s->GetPositionX() + dist * std::cos(ang), y = s->GetPositionY() + dist * std::sin(ang), z = s->GetPositionZ();
        s->UpdateAllowedPositionZ(x, y, z);
        float const tx = -std::sin(ang), ty = std::cos(ang);
        G3D::Vector3 const a(x - 4.0f * tx, y - 4.0f * ty, z), b(x + 4.0f * tx, y + 4.0f * ty, z);
        Creature* c = s->SummonCreature(721, mover ? a.x : x, mover ? a.y : y, z, ang + 1.5707963f, TEMPSUMMON_TIMED_DESPAWN, 90000, false, 0, nullptr, nullptr);
        if (!c)
            return false;
        // the C++ selector reads the threat list: a victim that is not attackable may go to the offline hate list, so that mode keeps only PACIFIED
        c->SetFlag(UNIT_FIELD_FLAGS, cpp ? UNIT_FLAG_PACIFIED : (UNIT_FLAG_PACIFIED | UNIT_FLAG_NOT_ATTACKABLE_1));
        c->GetMotionMaster()->MoveIdle();
        LabSelUnit u{};
        std::snprintf(u.tag, sizeof(u.tag), "%s", tag);
        u.guid = c->GetObjectGuid();
        units.push_back(u);
        if (mover)
        {
            float const speed = std::max(0.5f, c->GetSpeed(MOVE_WALK));
            uint32 const backMs = std::max(500u, uint32(8.0f / speed * 1000.0f) - 150u);        // the next leg starts before the walker arrives
            LabSelWalkBegin(c, a, b, backMs);
        }
        return true;
    }

    char const* LabSelTag(std::vector<LabSelUnit> const& units, ObjectGuid const& g)
    {
        for (auto const& u : units)
            if (u.guid == g)
                return u.tag;
        return "other";
    }

    void LabSelLine(Creature* s, bool sum, char const* fmt, ...)
    {
        char buf[512];
        va_list ap;
        va_start(ap, fmt);
        vsnprintf(buf, sizeof(buf), fmt, ap);
        va_end(ap);
        if (sum)
            LabTrace::LabSelectorSum(s, buf);
        else
            LabTrace::LabSelector(s, buf);
    }

    // one round: n draws of the real GetTargetByType (type 36, radius 35, condition 10309652 = moving AND at least 5 yd), one trace line per draw, one sum line
    // cpp: the draws are the C++ Thekal selector (the real ChargeUnitSelector via Creature::ProcessThreatList on S's threat list, registered by mod-zulgurub),
    // the lines carry a `cpp` word after the round; the rows mode (the type-36 GetTargetByType, creatures round S) writes the lines as before
    void LabSelRound(Creature* s, std::vector<LabSelUnit> const& units, char const* round, uint32 param2, uint32 n, bool cpp)
    {
        char const* const mw = cpp ? "\tcpp" : "";
        if (cpp)
        {
            uint32 listed = 0;
            for (auto const* ref : s->GetThreatManager().getThreatList())
                for (auto const& u : units)
                    if (ref->getUnitGuid() == u.guid)
                        ++listed;
            LabSelLine(s, false, "round %s%s\tthreatlist %u of %u", round, mw, listed, uint32(units.size()));
        }
        std::map<std::string, uint32> counts;
        for (uint32 i = 1; i <= n; ++i)
        {
            Unit* pick = g_labCppSelector ? g_labCppSelector(s) : nullptr;
            char const* tag = pick ? LabSelTag(units, pick->GetObjectGuid()) : "none";
            ++counts[tag];
            LabSelLine(s, false, "round %s%s\tdraw %u\tpick %s\tdist %.6f", round, mw, i, tag, pick ? s->GetDistance(pick) : -1.0f);
        }
        std::string tail;
        for (auto const& u : units)
        {
            char one[40];
            std::snprintf(one, sizeof(one), "\t%s %u", u.tag, counts[u.tag]);
            tail += one;
        }
        char one[80];
        std::snprintf(one, sizeof(one), "\tother %u\tnone %u", counts["other"], counts["none"]);
        tail += one;
        if (cpp)
            LabSelLine(s, true, "round %s%s\tn %u%s", round, mw, n, tail.c_str());
        else
            LabSelLine(s, true, "round %s\tparam2 0x%X\tn %u%s", round, param2, n, tail.c_str());
    }

    void LabSelSetup(Creature* s, std::vector<LabSelUnit> const& units, char const* round, bool cpp)
    {
        char const* const mw = cpp ? "\tcpp" : "";
        if (cpp)
            for (auto const& u : units)                 // the units go on S's threat list: the C++ selector walks that list
                if (Creature* c = s->GetMap()->GetAnyTypeCreature(u.guid))
                    s->AddThreat(c, 100.0f);
        for (auto const& u : units)
        {
            Creature* c = s->GetMap()->GetAnyTypeCreature(u.guid);
            if (!c)
                LabSelLine(s, false, "round %s%s\tunit %s\tgone", round, mw, u.tag);
            else
                LabSelLine(s, false, "round %s%s\tunit %s\tentry %u\tguid %u\tdist %.6f\tmoving %u", round, mw, u.tag, c->GetEntry(), c->GetGUIDLow(), s->GetDistance(c), c->IsMoving() ? 1u : 0u);
        }
    }

    void LabSelCleanup(Creature* s, std::vector<LabSelUnit> const& units, bool cpp)
    {
        if (cpp)
            s->DeleteThreatList();
        for (auto const& u : units)
        {
            g_labWalk.erase(u.guid.GetRawValue());
            if (Creature* c = s->GetMap()->GetAnyTypeCreature(u.guid))
                c->ForcedDespawn();
        }
    }

    // phase 2: the tie. X and Y 24 yd out on mirrored bearings, started in one tick, so equal distances up to float noise
    void LabSelPhase2(Creature* s, uint32 n, bool cpp)
    {
        if (!s->IsInWorld())
            return;
        std::vector<LabSelUnit> units;
        if (!LabSelSpawn(s, "X", 24.0f, 0.349f, true, units, cpp) || !LabSelSpawn(s, "Y", 24.0f, -0.349f, true, units, cpp))
        {
            LabSelCleanup(s, units, cpp);
            LabSelLine(s, false, "round iii%s\tsetup failed", cpp ? "\tcpp" : "");
            return;
        }
        s->m_Events.AddLambdaEventAtOffset([s, units, n, cpp]()
        {
            LabSelSetup(s, units, "iii", cpp);
            LabSelRound(s, units, "iii", 0, n, cpp);
            LabSelCleanup(s, units, cpp);
            LabSelLine(s, true, "done");
        }, 2200);
    }
}

bool LabCommandAccess::HandleLabLootCommand(ChatHandler& ch, char* /*args*/)
{
    Creature* c = ch.GetSelectedCreature();
    if (!c)
    {
        ch.SendSysMessage("lab loot: select a creature first");
        ch.SetSentErrorMessage(true);
        return false;
    }
    bool const can = c->AI() ? c->AI()->CanBeLooted() : true;
    ch.PSendSysMessage("lab loot %u canbelooted=%u dynflags=0x%X recipient=%u", c->GetEntry(), can ? 1u : 0u,
        c->GetUInt32Value(UNIT_DYNAMIC_FLAGS), c->HasLootRecipient() ? 1u : 0u);
    return true;
}


bool LabCommandAccess::HandleLabSelectorCommand(ChatHandler& ch, char* args)
{
    uint32 n = 40;
    bool const cpp = args && ch.ExtractLiteralArg(&args, "cpp");
    if (!cpp)
    {
        // the rows selection (type 36, ScriptMgr GetTargetByType with the farthest/random pick) is not part of this core
        ch.SendSysMessage("lab selector: only `.lab selector cpp [$draws]` is available here (the rows selection is not in this core)");
        ch.SetSentErrorMessage(true);
        return false;
    }
    if (args && *args)
    {
        float f = 0;
        if (!ch.ExtractFloat(&args, f) || f < 1.0f || f > 400.0f)
            return false;
        n = uint32(f);
    }
    Creature* s = ch.GetSelectedCreature();
    if (!s || !s->IsInWorld() || !s->IsAlive())
    {
        ch.SendSysMessage("lab selector: select a living creature S (the source of the draws) first");
        ch.SetSentErrorMessage(true);
        return false;
    }
    if (!s->GetMap()->IsDungeon())
    {
        ch.SendSysMessage("lab selector: the server trace writes only dungeon and raid maps; run it inside an instance (Zul'Gurub), the lines would not be written here");
        ch.SetSentErrorMessage(true);
        return false;
    }
    if (cpp && !g_labCppSelector)
    {
        ch.SendSysMessage("lab selector cpp: no C++ selector registered (mod-zulgurub is not loaded: a C++ world only)");
        ch.SetSentErrorMessage(true);
        return false;
    }
    if (!ServerTrace::On())
    {
        ch.SendSysMessage("lab selector: the server trace is off (.trace on), the draws are only written to it");
        ch.SetSentErrorMessage(true);
        return false;
    }
    std::vector<LabSelUnit> units;
    bool ok = LabSelSpawn(s, "A", 21.0f, 0.0f, true, units, cpp) && LabSelSpawn(s, "B", 24.0f, 0.0f, true, units, cpp)
        && LabSelSpawn(s, "C", 40.0f, 0.0f, true, units, cpp) && LabSelSpawn(s, "D", 24.0f, 0.2f, false, units, cpp)
        && LabSelSpawn(s, "E", 3.0f, 0.0f, true, units, cpp);
    if (!ok)
    {
        LabSelCleanup(s, units, cpp);
        ch.SendSysMessage("lab selector: a test creature could not be spawned here");
        ch.SetSentErrorMessage(true);
        return false;
    }
    s->m_Events.AddLambdaEventAtOffset([s, units, n, cpp]()
    {
        LabSelSetup(s, units, "i", cpp);
        LabSelRound(s, units, "i", 0, n, cpp);
        LabSelCleanup(s, units, cpp);
        LabSelPhase2(s, n, cpp);
    }, 2200);
    ch.PSendSysMessage("lab selector%s %u draws per round started on %s: A 21 yd, B 24 yd, C 40 yd, D 24 yd standing, E 3 yd; rounds i (farthest), ii (random), iii (tie) follow in the trace as lab_selector / lab_selector_sum lines", cpp ? " cpp" : "", n, s->GetName());
    return true;
}



namespace
{
    // the tables are static: a ChatCommand keeps the pointers
    ChatCommand Row(char const* name, uint8 sec, bool console, bool (*fn)(ChatHandler*, char*), char const* help, ChatCommand* kids = nullptr)
    {
        ChatCommand c(name, sec, console, nullptr, help, kids);
        c.ModuleHandler = fn;
        return c;
    }
    ChatCommand End() { return ChatCommand(nullptr, 0, false, nullptr, "", nullptr); }

    class ModLabCommands : public CommandScript
    {
    public:
        ModLabCommands() : CommandScript("mod-lab_commands") {}

        std::vector<ChatCommand> GetCommands() const override
        {
            static ChatCommand clockTable[] =
            {
                Row("offset", SEC_ADMINISTRATOR, true, &LabCommandAccess::DebugClockOffset, "Syntax: .debug clock offset <seconds>\nShifts the decision clock by whole minutes."),
                Row("clear", SEC_ADMINISTRATOR, true, &LabCommandAccess::DebugClockClear, "Syntax: .debug clock clear"),
                Row("show", SEC_ADMINISTRATOR, true, &LabCommandAccess::DebugClockShow, "Syntax: .debug clock show"),
                End()
            };
            static ChatCommand scaleTable[] =
            {
                Row("set", SEC_ADMINISTRATOR, true, &LabCommandAccess::DebugTimescaleSet, "Syntax: .debug timescale set <factor> [here]\nEvent AI timers and script delays run <factor> times faster (0.01..1000); here = this map instance only."),
                Row("clear", SEC_ADMINISTRATOR, true, &LabCommandAccess::DebugTimescaleClear, "Syntax: .debug timescale clear [here]"),
                Row("show", SEC_ADMINISTRATOR, true, &LabCommandAccess::DebugTimescaleShow, "Syntax: .debug timescale show"),
                End()
            };
            static ChatCommand debugTable[] =
            {
                Row("clock", SEC_ADMINISTRATOR, true, nullptr, "", clockTable),
                Row("timescale", SEC_ADMINISTRATOR, true, nullptr, "", scaleTable),
                End()
            };
            static ChatCommand rollTable[] =
            {
                Row("force", SEC_ADMINISTRATOR, true, &LabCommandAccess::LabRollForce, "Syntax: .lab roll force $entry $lo $hi $value [$uses]\nThe next $uses draws of exactly ($lo, $hi) made inside the entry's AI update or script run return $value."),
                Row("list", SEC_ADMINISTRATOR, true, &LabCommandAccess::LabRollList, "Syntax: .lab roll list"),
                Row("clear", SEC_ADMINISTRATOR, true, &LabCommandAccess::LabRollClear, "Syntax: .lab roll clear [$entry] [here]\nPlain clear drops the rows that hold everywhere; here drops only the rows of the instance you stand in. Other instances' rows stay."),
                End()
            };
            static ChatCommand pickTable[] =
            {
                Row("force", SEC_ADMINISTRATOR, true, &LabCommandAccess::LabPickForce, "Syntax: .lab pick force $entry $player [$uses]\nThe next $uses random attack-target picks of the entry return that player."),
                End()
            };
            static ChatCommand traceTable[] =
            {
                Row("mark", SEC_DEVELOPER, false, &LabCommandAccess::Thunk<&LabCommandAccess::HandleTraceMarkCommand>, "Syntax: .trace mark $text\nWrites a mark line into the trace of the map you stand in and names the trace file."),
                Row("on", SEC_ADMINISTRATOR, true, &LabCommandAccess::Thunk<&LabCommandAccess::HandleTraceOnCommand>, "Syntax: .trace on\nSwitches the server trace on."),
                Row("off", SEC_ADMINISTRATOR, true, &LabCommandAccess::Thunk<&LabCommandAccess::HandleTraceOffCommand>, "Syntax: .trace off\nSwitches the server trace off and closes the trace files; .reload config never does."),
                Row("status", SEC_DEVELOPER, true, &LabCommandAccess::Thunk<&LabCommandAccess::HandleTraceStatusCommand>, "Syntax: .trace status\nShows whether the server trace is on, its directory and the maps traced."),
                Row("state", SEC_DEVELOPER, false, &LabCommandAccess::Thunk<&LabCommandAccess::HandleTraceStateCommand>, "Syntax: .trace state [$entry|g$guid] ...\nPrints the build, the d6 rev, the modules, the map and the named creatures (entry, AI class, script) as one JSON."),
                Row("scene", SEC_ADMINISTRATOR, false, &LabCommandAccess::Thunk<&LabCommandAccess::HandleTraceSceneCommand>, "Syntax: .trace scene $entry|g$guid [clear=trash|none] [fresh=1] [r=$yd] [dist=$yd] [party=0]\nBrings the GM (and his group) to the target's dungeon spot, a new instance with fresh=1, and despawns the trash around it."),
                Row("clear", SEC_ADMINISTRATOR, false, &LabCommandAccess::Thunk<&LabCommandAccess::HandleTraceClearCommand>, "Syntax: .trace clear [r=$yd] [$x $y [$z]]\nDespawns the hostile trash within r yards (default 60) of the point or of you; bosses, their groups and links stay."),
                Row("at", SEC_DEVELOPER, false, &LabCommandAccess::Thunk<&LabCommandAccess::HandleTraceAtCommand>, "Syntax: .trace at creature|creature_entry|gameobject|gameobject_entry $n [dist=$yd]\nTeleports you next to the live object, else to its DB spawn."),
                End()
            };
            static ChatCommand labInstanceTable[] =
            {
                Row("done", SEC_ADMINISTRATOR, false, &LabCommandAccess::Thunk<&LabCommandAccess::HandleLabInstanceDoneCommand>, "Syntax: .lab instance done $slot\nMarks the instance data slot DONE through the script's own SetData (doors, the next bosses' spawn conditions), then runs what the real fight leaves behind. Refused where the instance data does not offer the slot."),
                End()
            };
            static ChatCommand labTable[] =
            {
                Row("instance", SEC_ADMINISTRATOR, true, nullptr, "Syntax: .lab instance done $slot", labInstanceTable),
                Row("roll", SEC_ADMINISTRATOR, true, nullptr, "Syntax: .lab roll force|list|clear", rollTable),
                Row("pick", SEC_ADMINISTRATOR, true, nullptr, "Syntax: .lab pick force $entry $player [$uses]", pickTable),
                Row("castfail", SEC_ADMINISTRATOR, true, &LabCommandAccess::Thunk<&LabCommandAccess::HandleLabCastFailCommand>, "Syntax: .lab castfail $entry $spell $word [$n] [here]\n.lab castfail clear [here] | list (plain clear drops the rows that hold everywhere, here the rows of your instance only)\nThe next $n (default 1, 0 = until cleared) cast attempts of the creature entry with the spell are refused with $word (out_of_range, too_close, no_los, no_power, state, in_progress, aura_present) without a Spell being built; the trace says so."),
                Row("honor", SEC_ADMINISTRATOR, false, &LabCommandAccess::LabHonorSet, "Syntax: .lab honor set $n  (on the selected player, else yourself; needs mod-custom-merchant)\nSets the spendable honor of mod-custom-merchant to exactly $n; .merchantcurrency only adds."),
                Row("durability", SEC_ADMINISTRATOR, false, &LabCommandAccess::LabDurability, "Syntax: .lab durability $percent  (0..100, on the selected player, else yourself)\nBrings every equipped item to that percent of its maximum durability through the core's loss path."),
                Row("equip", SEC_ADMINISTRATOR, false, &LabCommandAccess::LabEquip, "Syntax: .lab equip $itemId  (on the selected player, else yourself)\nWears a new copy of the item in its equipment slot (Player::EquipNewItem), as a player's equip would."),
                Row("bot", SEC_ADMINISTRATOR, false, &LabCommandAccess::LabBot, "Syntax: .lab bot on [roles=$mask] [door=$areaTriggerId]\n.lab bot off\n.lab bot show\n.lab bot roles  (prints what the LFG role check counts the player with)  (on the selected player, else yourself)\nDeclares the player a module-managed bot for the core bot seams: a bot that releases its spirit inside a dungeon revives just inside the entrance (door: another registered entrance into the map); roles (1 tank, 2 healer, 4 damage) replace its class roles in the LFG queue."),
                Row("refund", SEC_ADMINISTRATOR, false, &LabCommandAccess::LabRefund, "Syntax: .lab refund $itemId  (on the selected player, else yourself)\nCalls Player::RemoveTransmogsToItem(itemId): what a refund of that item does to the transmog collection."),
                Row("loot", SEC_ADMINISTRATOR, false, &LabCommandAccess::Thunk<&LabCommandAccess::HandleLabLootCommand>, "Syntax: .lab loot\nRead-only: for the selected creature prints canbelooted (its AI CanBeLooted(), 1 when it has no AI), dynflags (UNIT_DYNAMIC_FLAGS, hex) and recipient (a loot recipient is set)."),
                Row("walk", SEC_ADMINISTRATOR, false, &LabCommandAccess::Thunk<&LabCommandAccess::HandleLabWalkCommand>, "Syntax: .lab walk $x $y $z [$back_s]\n.lab walk stop\nThe selected player (a bot, not your own character) walks a real spline to the point (it counts as moving), and when $back_s is given turns every $back_s seconds between the point and where it started, until stop, death, logout or a map change."),
                Row("selector", SEC_ADMINISTRATOR, false, &LabCommandAccess::Thunk<&LabCommandAccess::HandleLabSelectorCommand>, "Syntax: .lab selector cpp [$draws]\nRun it inside an instance (the trace writes only dungeon and raid maps) with the server trace on and mod-zulgurub loaded. Select a living creature S first (open flat ground). S gets five passive rabbits: A 21 yd, B 24 yd, C 40 yd, E 3 yd (all walking) and D 24 yd (standing), on its threat list; the draws ($draws times, default 40, 1-400) are the C++ Thekal ChargeUnitSelector run through Creature::ProcessThreatList, in round i and, with X and Y 24 yd out on mirrored bearings, round iii (the tie). Trace lines: lab_selector and lab_selector_sum."),
                End()
            };
            return { Row("debug", SEC_ADMINISTRATOR, true, nullptr, "", debugTable), Row("lab", SEC_ADMINISTRATOR, true, nullptr, "Lab-only test aids.", labTable), Row("trace", SEC_DEVELOPER, true, nullptr, "Syntax: .trace on|off|status|state|scene|clear|at|mark $text\nThe server trace: one TSV file per dungeon instance.", traceTable) };
        }
    };

    // answers MCM_HOOK_BOT_REPOP_ENTRANCE for the players `.lab bot on` declared
    class ModLabBotHook : public WorldScript
    {
    public:
        ModLabBotHook() : WorldScript("mod-lab_bot_hook", {}) {}

        bool OnMcmHook(uint32 id, McmHookArgs const* args) override
        {
            if (id != MCM_HOOK_BOT_REPOP_ENTRANCE || args->size < sizeof(McmHookBotRepopEntrance))
                return false;
            auto* hook = const_cast<McmHookBotRepopEntrance*>(static_cast<McmHookBotRepopEntrance const*>(args));
            Player* const player = static_cast<Player*>(hook->player);
            if (!player)
                return false;
            auto const it = g_labBots.find(player->GetObjectGuid());
            if (it == g_labBots.end())
                return false;
            hook->managed = 1;
            hook->trigger_id = it->second.door;
            sLog.Out(LOG_BASIC, LOG_LVL_BASIC, "LABSTATE bot repop %s map %u door %u", player->GetName(), hook->map_id, it->second.door);
            return true;
        }
    };

    // answers IsManagedBot / GetBotRoles for the same players
    class ModLabBotPlayer : public PlayerScript
    {
    public:
        ModLabBotPlayer() : PlayerScript("mod-lab_bot_player", { PLAYERHOOK_IS_MANAGED_BOT, PLAYERHOOK_GET_BOT_ROLES }) {}

        bool IsManagedBot(Player* who) override { return who && g_labBots.count(who->GetObjectGuid()); }

        uint8 GetBotRoles(Player* who) override
        {
            auto const it = who ? g_labBots.find(who->GetObjectGuid()) : g_labBots.end();
            return it == g_labBots.end() ? 0 : uint8(it->second.roles);
        }
    };

    class ModLabWorldScript : public WorldScript
    {
    public:
        ModLabWorldScript() : WorldScript("mod-lab_world", { WORLDHOOK_ON_STARTUP }) {}

        void OnStartup() override
        {
            if (ServerTrace::TestOn())
                LabTrace::LoadD6();        // the world database is up by now
            sLog.Out(LOG_BASIC, LOG_LVL_MINIMAL, "[mod-lab] module loaded: .lab, .trace, .debug clock|timescale.");
        }
    };
}

void Addmod_labScripts()
{
    if (!sConfig.GetBoolDefault("mod-lab.Enable", true))
    {
        sLog.Out(LOG_BASIC, LOG_LVL_MINIMAL, "[mod-lab] disabled by mod-lab.Enable: no commands registered.");
        return;
    }
    LabRoll::Install();                             // the core's hooks: at the load, so a module loaded while running has them too (the core drops them at its unload)
    LabTrace::Install();                            // the trace sink and the test gate follow ServerTrace.*
    new ModLabCommands();
    new ModLabWorldScript();
    McmWantHook(MCM_HOOK_BOT_REPOP_ENTRANCE);
    new ModLabBotHook();
    new ModLabBotPlayer();
}
