// SPDX-License-Identifier: GPL-2.0-or-later
// mod-hardcore: the rules of the hardcore mode, on the hooks of the core.
#include "mod_hardcore_internal.h"
#include "Mcm/McmHooks.h"
#include "Config/Config.h"
#include <cstdlib>

namespace mod_hardcore
{
    namespace
    {
        template<class T>
        T* Args(McmHookArgs const* args)
        {
            return args && args->size >= sizeof(T) ? const_cast<T*>(static_cast<T const*>(args)) : nullptr;
        }

        // ---- grace: a short immunity after a login, a lost socket or a transport ----
        void OnGraceEvent(McmHookPlayerGraceEvent* hook)
        {
            Player* player = static_cast<Player*>(hook->player);
            if (!IsHc(player))
                return;
            // a transport teleport and a lost socket: 20 seconds; a move on a transport (against falls from its glitches): 10
            SetImmunity(player, hook->stage == 1 ? 10 : 20);
        }

        void OnEnvDamage(McmHookPlayerEnvDamage* hook)
        {
            Player* player = static_cast<Player*>(hook->player);
            switch (hook->stage)
            {
                case 0: // environmental damage
                case 1: // fatigue and breath timers
                    if (HasImmunity(player))
                        hook->veto = 1;
                    break;
                case 2: // a fall under the map: only the graveyard teleport, no damage
                    if (IsHc(player))
                        hook->veto = 1;
                    break;
                case 3: // fall damage: a tenth
                    if (IsHc(player))
                        hook->damage /= 10;
                    break;
                default:
                    break;
            }
        }

        // ---- the config (conf/mod-hardcore.conf) ----
        bool g_disableDuel = false;

        void LoadConfig()
        {
            g_disableDuel = sConfig.GetBoolDefault("Hardcore.Disable.Duel", false);
        }

        // ---- hardcore characters trade, mail and group only with each other ----
        enum class Interaction
        {
            Allowed = 1,
            NotHardcore,
            TargetNotHardcore,
            LevelLimitExceeded
        };

        Interaction Check(Player const* player, Player const* target, bool checkLevelDiff)
        {
            bool const hc = IsHc(player);
            bool const targetHc = IsHc(target);
            if (!hc && !targetHc)
                return Interaction::Allowed;
            if (!hc)
                return Interaction::NotHardcore;
            if (!targetHc)
                return Interaction::TargetNotHardcore;
            if (checkLevelDiff && std::abs(int32(player->GetLevel()) - int32(target->GetLevel())) > 5)
                return Interaction::LevelLimitExceeded;
            return Interaction::Allowed;
        }

        char const* ToString(Interaction result)
        {
            switch (result)
            {
                case Interaction::LevelLimitExceeded:
                    return "Level difference between you and player exceeds 5.";
                case Interaction::NotHardcore:
                    return "Player is a Hardcore character while you are not.";
                case Interaction::TargetNotHardcore:
                    return "You are a Hardcore character while player is not.";
                default:
                    return "";
            }
        }

        // every member, online or not, may group with the invitee
        bool GroupAllows(Group const* group, Player const* invitee)
        {
            for (auto const& slot : group->GetMemberSlots())
            {
                if (Player const* member = sObjectMgr.GetPlayer(slot.guid))
                {
                    if (Check(member, invitee, true) != Interaction::Allowed)
                        return false;
                    continue;
                }

                PlayerCacheData const* cache = sObjectMgr.GetPlayerDataByGUID(slot.guid.GetCounter());
                if (!cache)
                    continue;

                if (!IsHardcoreStatus(StatusOfGuid(slot.guid.GetCounter())))
                {
                    if (IsHc(invitee))
                        return false;
                }
                else if (!IsHc(invitee) || std::abs(int32(invitee->GetLevel()) - int32(cache->uiLevel)) > 5)
                    return false;
            }
            return true;
        }

        char const* const GROUP_REFUSED = "You are able to group up only with other Hardcore characters as long as the difference between your levels isn't higher than 5.";

        void OnGroupInvite(McmHookPlayerCanGroupInvite* hook)
        {
            Player* player = static_cast<Player*>(hook->player);
            Player* target = static_cast<Player*>(hook->target);
            Group const* group = static_cast<Group const*>(hook->group);
            switch (hook->stage)
            {
                case 0:
                {
                    Interaction const result = Check(player, target, true);
                    if (result != Interaction::Allowed)
                    {
                        player->GetSession()->SendPartyResult(PARTY_OP_INVITE, target->GetName(), ERR_BAD_PLAYER_NAME_S);
                        player->GetSession()->SendNotification("%s", ToString(result));
                        hook->result = 1;
                    }
                    break;
                }
                case 1:
                    if (group && !GroupAllows(group, target))
                    {
                        player->GetSession()->SendPartyResult(PARTY_OP_INVITE, target->GetName(), ERR_BAD_PLAYER_NAME_S);
                        player->GetSession()->SendNotification("%s", GROUP_REFUSED);
                        hook->result = 1;
                    }
                    break;
                case 2:
                    if (group && !GroupAllows(group, player))
                    {
                        player->GetSession()->SendNotification("%s", GROUP_REFUSED);
                        hook->result = 1;
                    }
                    break;
                default:
                    break;
            }
        }

        void OnTrade(McmHookPlayerCanTrade* hook)
        {
            Player* player = static_cast<Player*>(hook->player);
            Interaction const result = Check(player, static_cast<Player*>(hook->other), true);
            if (result == Interaction::Allowed)
                return;
            player->GetSession()->SendNotification("%s", ToString(result));
            player->GetSession()->SendTradeStatus(TRADE_STATUS_TRIAL_ACCOUNT);
            hook->result = 1;
        }

        // mail of hardcore characters carries no money nor items
        void OnSendMail(McmHookPlayerCanSendMail* hook)
        {
            Player* player = static_cast<Player*>(hook->player);
            if (!player)
                return;
            if (IsHc(player))
            {
                player->GetSession()->SendMailResult(0, MAIL_SEND, MAIL_ERR_DISABLED_FOR_TRIAL_ACC);
                player->GetSession()->SendNotification("Hardcore characters can use mail, but with no attachments.");
                hook->result = 1;
                return;
            }
            if (IsHardcoreStatus(StatusOfGuid(ObjectGuid(hook->receiver_guid).GetCounter())))
            {
                player->GetSession()->SendMailResult(0, MAIL_SEND, MAIL_ERR_RECIPIENT_NOT_FOUND);
                player->GetSession()->SendNotification("Hardcore characters can not receive attachments and gold in mail.");
                hook->result = 1;
            }
        }

        void OnUseAuction(McmHookPlayerCanUseAuction* hook)
        {
            Player* player = static_cast<Player*>(hook->player);
            if (!IsHc(player))
                return;
            player->GetSession()->SendNotification("Hardcore characters can not trade, nor buy on Auction House.");
            hook->result = 1;
        }

        // no auction mail (money back, the item, the earnings) to a hardcore character: what it carried is lost
        void OnAuctionMail(McmHookAuctionMailSend* hook)
        {
            if (IsHardcoreStatus(StatusOfGuid(ObjectGuid(hook->character_guid).GetCounter())))
                hook->skip = 1;
        }

        // hardcore characters meet only each other in the queue (bit 0 of the key)
        void OnLfgMatchKey(McmHookLfgMatchKey* hook)
        {
            if (IsHc(static_cast<Player const*>(hook->player)))
                hook->key |= 1;
        }

        void OnDuel(McmHookPlayerCanDuel* hook)
        {
            Player* player = static_cast<Player*>(hook->player);
            Player* target = static_cast<Player*>(hook->target);
            if (!g_disableDuel)
                return;
            bool const hc = IsHc(player);
            if (!hc && !IsHc(target))
                return;
            ChatHandler(hc ? player : target).SendSysMessage("Hardcore players are not allowed to duel.");
            hook->result = 1;
        }

        void OnCreatureCanAggro(McmHookCreatureCanAggro* hook)
        {
            Unit const* target = static_cast<Unit const*>(hook->target);
            switch (hook->stage)
            {
                case 0: // proximity aggro
                case 2: // a pet's line of sight
                    if (HasImmunity(target))
                        hook->result = 1;
                    break;
                case 1: // the warlock's Infernal (89) and Doomguard (11859) leave hardcore characters alone
                {
                    uint32 const entry = static_cast<Creature const*>(hook->creature)->GetEntry();
                    if ((entry == 89 || entry == 11859) && IsHc(target))
                        hook->result = 1;
                    break;
                }
                case 3: // civilians don't call guards on hardcore characters
                case 4: // no charm on hardcore characters
                    if (IsHc(target))
                        hook->result = 1;
                    break;
                default:
                    break;
            }
        }

        // quests only for hardcore characters, quests they may not take, PvP quests
        void OnTakeQuest(McmHookPlayerCanTakeQuest* hook)
        {
            Player* player = static_cast<Player*>(hook->player);
            Quest const* quest = static_cast<Quest const*>(hook->quest);
            switch (hook->stage)
            {
                case 0:
                    if (quest->HasSpecialFlag(QUEST_SPECIAL_FLAG_HARDCORE_ONLY) && !IsHc(player))
                    {
                        if (hook->msg)
                            player->GetSession()->SendNotification("You are not Hardcore.");
                        hook->result = 1;
                    }
                    else if (quest->HasSpecialFlag(QUEST_SPECIAL_FLAG_NOT_HARDCORE) && IsHc(player))
                    {
                        if (hook->msg)
                            player->GetSession()->SendNotification("Hardcore characters cannot complete this quest.");
                        hook->result = 1;
                    }
                    break;
                case 1: // a PvP quest does not flag a hardcore character
                    if (IsHc(player))
                        hook->result = 1;
                    break;
                case 2: // the warning before a PvP quest
                    if (IsHc(player) && quest->GetType() == QUEST_TYPE_PVP)
                        player->GetSession()->SendNotification("This quest will flag you for PvP.");
                    break;
                default:
                    break;
            }
        }

        // no experience in battlegrounds; the reward window shows none either
        void OnQuestXp(McmHookPlayerQuestXp* hook)
        {
            Player* player = static_cast<Player*>(hook->player);
            if (IsHc(player) && player->InBattleGround())
            {
                hook->base_xp = 0;
                hook->rate = 0.0f;
                hook->give_multiplier = 0.0f;
            }
        }

        // an unflagged hardcore character doesn't flag itself by accident
        void OnUnitCanTarget(McmHookUnitCanTarget* hook)
        {
            Player const* casterPlayer = static_cast<Player const*>(hook->caster_player);
            if (!casterPlayer || casterPlayer->IsPvP() || !IsHc(casterPlayer))
                return;
            Unit const* target = static_cast<Unit const*>(hook->target);
            switch (hook->stage)
            {
                case 0: // an explicitly selected spell target
                    if (static_cast<WorldObject const*>(hook->caster)->IsPlayer() && target->IsPvP() && target->IsCharmerOrOwnerPlayerOrPlayerItself())
                        hook->result = 1;
                    break;
                case 1: // a friendly area spell leaves out flagged players
                    if (target->IsPlayer() && target->IsPvP())
                        hook->result = 1;
                    break;
                case 2: // the target is a flagged player
                    hook->result = 1;
                    break;
                default:
                    break;
            }
        }
    }

    class HardcoreRulesWorld : public WorldScript
    {
    public:
        HardcoreRulesWorld() : WorldScript("mod-hardcore_rules_world", { WORLDHOOK_ON_AFTER_CONFIG_LOAD }) {}

        void OnAfterConfigLoad(bool /*reload*/) override
        {
            LoadConfig();
        }
    };

    class HardcoreRulesPlayer : public PlayerScript
    {
    public:
        HardcoreRulesPlayer() : PlayerScript("mod-hardcore_rules", { PLAYERHOOK_ON_LOGIN }) {}

        void OnLogin(Player* player) override
        {
            // safe for a moment after login
            if (IsHc(player))
                SetImmunity(player, 20);
        }
    };

    void RegisterRules()
    {
        McmWantHook(MCM_HOOK_PLAYER_GRACE_EVENT);
        McmWantHook(MCM_HOOK_PLAYER_ENV_DAMAGE);
        McmWantHook(MCM_HOOK_CREATURE_CAN_AGGRO);
        McmWantHook(MCM_HOOK_PLAYER_CAN_GROUP_INVITE);
        McmWantHook(MCM_HOOK_PLAYER_CAN_TRADE);
        McmWantHook(MCM_HOOK_PLAYER_CAN_SEND_MAIL);
        McmWantHook(MCM_HOOK_PLAYER_CAN_USE_AUCTION);
        McmWantHook(MCM_HOOK_AUCTION_MAIL_SEND);
        McmWantHook(MCM_HOOK_LFG_MATCH_KEY);
        McmWantHook(MCM_HOOK_PLAYER_CAN_DUEL);
        McmWantHook(MCM_HOOK_UNIT_CAN_TARGET);
        McmWantHook(MCM_HOOK_PLAYER_CAN_TAKE_QUEST);
        McmWantHook(MCM_HOOK_PLAYER_QUEST_XP);
        LoadConfig();
        new HardcoreRulesPlayer();
        new HardcoreRulesWorld();
    }

    bool OnRulesHook(uint32 id, McmHookArgs const* args)
    {
        switch (id)
        {
            case MCM_HOOK_PLAYER_GRACE_EVENT:
                if (auto* hook = Args<McmHookPlayerGraceEvent>(args))
                    OnGraceEvent(hook);
                break;
            case MCM_HOOK_PLAYER_ENV_DAMAGE:
                if (auto* hook = Args<McmHookPlayerEnvDamage>(args))
                    OnEnvDamage(hook);
                break;
            case MCM_HOOK_CREATURE_CAN_AGGRO:
                if (auto* hook = Args<McmHookCreatureCanAggro>(args))
                    OnCreatureCanAggro(hook);
                break;
            case MCM_HOOK_PLAYER_CAN_GROUP_INVITE:
                if (auto* hook = Args<McmHookPlayerCanGroupInvite>(args))
                    OnGroupInvite(hook);
                break;
            case MCM_HOOK_PLAYER_CAN_TRADE:
                if (auto* hook = Args<McmHookPlayerCanTrade>(args))
                    OnTrade(hook);
                break;
            case MCM_HOOK_PLAYER_CAN_SEND_MAIL:
                if (auto* hook = Args<McmHookPlayerCanSendMail>(args))
                    OnSendMail(hook);
                break;
            case MCM_HOOK_PLAYER_CAN_USE_AUCTION:
                if (auto* hook = Args<McmHookPlayerCanUseAuction>(args))
                    OnUseAuction(hook);
                break;
            case MCM_HOOK_AUCTION_MAIL_SEND:
                if (auto* hook = Args<McmHookAuctionMailSend>(args))
                    OnAuctionMail(hook);
                break;
            case MCM_HOOK_LFG_MATCH_KEY:
                if (auto* hook = Args<McmHookLfgMatchKey>(args))
                    OnLfgMatchKey(hook);
                break;
            case MCM_HOOK_PLAYER_CAN_TAKE_QUEST:
                if (auto* hook = Args<McmHookPlayerCanTakeQuest>(args))
                    OnTakeQuest(hook);
                break;
            case MCM_HOOK_PLAYER_QUEST_XP:
                if (auto* hook = Args<McmHookPlayerQuestXp>(args))
                    OnQuestXp(hook);
                break;
            case MCM_HOOK_UNIT_CAN_TARGET:
                if (auto* hook = Args<McmHookUnitCanTarget>(args))
                    OnUnitCanTarget(hook);
                break;
            case MCM_HOOK_PLAYER_CAN_DUEL:
                if (auto* hook = Args<McmHookPlayerCanDuel>(args))
                    OnDuel(hook);
                break;
            default:
                break;
        }
        return false;
    }
}
