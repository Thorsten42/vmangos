// SPDX-License-Identifier: GPL-2.0-or-later
// mod-hardcore: the death of a hardcore character, its levels, the way into the mode and its deletion.
#include "mod_hardcore_internal.h"
#include "Bag.h"
#include "Language.h"
#include "Mail.h"
#include "MasterPlayer.h"
#include "Guild.h"
#include "GuildMgr.h"
#include "AuctionHouseMgr.h"
#include <cstdarg>
#include <sstream>
#include <memory>

namespace mod_hardcore
{
    namespace
    {
        enum
        {
            SPELL_SPIRIT_OF_REDEMPTION_DAMAGE = 27965,
            NPC_INFERNAL                      = 89,
            NPC_DOOMGUARD                     = 14385,
            ITEM_HEARTHSTONE                  = 6948,
            ITEM_IMMORTAL_LOCKBOX             = 80189,
            ITEM_MYSTERIOUS_MISSIVE           = 61457,
            HARDCORE_LETTER_SENDER            = 51550,  // the letters of the mode stay when it starts
            STRING_DEATH                      = 50300,
            STRING_LEVEL                      = 50301,
            STRING_IMMORTAL                   = 50302,
        };

        // `characters`.`custom_flags`: the letter that starts the Inferno attunement was sent
        constexpr uint32 CUSTOM_FLAG_SENT_INFERNO_INVITE = 0x02;

        // "A tragedy has occurred. Hardcore character %s (level %u) %s." for everyone whose message
        // level (default 40) is reached; Inferno deaths go to GMs.
        void AnnounceDeath(Player* player, Unit const* killer)
        {
            if (player->GetLevel() < 10)
                return;

            Unit const* attacker = killer ? killer->GetCharmerOrOwnerPlayerOrPlayerItself() : nullptr;
            if (!attacker)
                attacker = killer;

            bool const inferno = IsHcInferno(player);
            std::ostringstream deathReason;
            if (inferno)
                deathReason << "A tragedy has occured. Inferno character " << player->GetName() << " (level " << player->GetLevel() << ") ";

            if (attacker && attacker != player)
            {
                deathReason << "has fallen ";
                if (attacker->IsPlayer())
                    deathReason << "in PvP ";
                deathReason << "to " << attacker->GetName() << " (level " << attacker->GetLevel() << ")";
            }
            else if (player->IsMirrorTimerActive(MirrorTimer::BREATH))
                deathReason << "has drowned";
            else if (player->IsMirrorTimerActive(MirrorTimer::ENVIRONMENTAL))
                deathReason << "has burned to death";
            else if (player->IsMirrorTimerActive(MirrorTimer::FATIGUE))
                deathReason << "has died from exhaustion";
            else
                deathReason << "died of natural causes";

            if (AreaEntry const* area = AreaEntry::GetById(player->GetCachedAreaId()))
                deathReason << " in " << area->Name;

            if (inferno)
            {
                deathReason << ". They laughed in the face of death, but have learnt that death always has the last laugh.";
                sWorld.SendGMText(LANG_GM_ANNOUNCE_COLOR, "Inferno", deathReason.str().c_str());
            }
            else
                SendHardcoreWorldText(STRING_DEATH, player->GetLevel(), 40, player->GetName(), player->GetLevel(), deathReason.str().c_str());
        }

        void LogDeath(Player const* player)
        {
            uint32 attackerEntry = 0;
            if (!player->GetAttackers().empty())
                if (Creature const* attacker = (*player->GetAttackers().begin())->ToCreature())
                    attackerEntry = attacker->GetEntry();

            CharacterDatabase.PExecute("REPLACE INTO `hardcore_deaths` (`guid`, `race`, `class`, `level`, `attacker_entry`, `position_x`, `position_y`, `position_z`, `map`) "
                "VALUES (%u, %u, %u, %u, %u, %f, %f, %f, %u)", player->GetGUIDLow(), player->GetRace(), player->GetClass(), player->GetLevel(), attackerEntry,
                player->GetPositionX(), player->GetPositionY(), player->GetPositionZ(), player->GetMapId());
        }

        // A gravestone with the character's name and level marks the place.
        void SpawnGravestone(Player* player)
        {
            // None below level 10: characters were made and killed to leave their names as messages.
            uint32 const level = player->GetLevel();
            if (level < 10)
                return;

            auto info = std::make_unique<GameObjectInfo>();
            info->type = GAMEOBJECT_TYPE_GENERIC;
            info->name = std::string("Grave of ") + player->GetName() + " (level " + std::to_string(level) + ")";
            info->size = 1.0f;
            info->_generic.floatingTooltip = 1;
            info->_generic.highlight = 1;
            if (level >= 50)
                info->displayId = 2452;
            else if (level >= 40)
                info->displayId = 19;
            else if (level >= 30)
                info->displayId = 399;
            else if (level >= 20)
                info->displayId = 403;
            else
                info->displayId = player->GetTeam() == HORDE ? 499 : 22660;

            uint32 const entry = sObjectMgr.AddRuntimeGameObjectTemplate(std::move(info));
            uint32 const duration = level * level * 2 * MINUTE;
            player->SummonGameObject(entry, player->GetPositionX(), player->GetPositionY(), player->GetPositionZ(), player->GetOrientation(), 0, 0, 0, 0, duration, false);
        }

        void HandleDeath(Player* player)
        {
            ChangeStatus(player, HARDCORE_STATUS_DEAD);
            // Written at once, not with the next save: the death is announced and
            // recorded now, and a crash before the save would bring the character back.
            CharacterDatabase.PExecute("UPDATE `characters` SET `mortality_status` = %u WHERE `guid` = %u", uint32(HARDCORE_STATUS_DEAD), player->GetGUIDLow());
            player->PlayDirectMusic(1171, player);
            player->GetSession()->SendNotification("YOU HAVE DIED.\nYou will be disconnected in 300 seconds.");
            ChatHandler(player).SendSysMessage("YOU HAVE DIED.\nYou will be disconnected in 300 seconds.");

            sLog.Player(player->GetSession(), LOG_CHAR, LOG_LVL_MINIMAL, "Hardcore character %s died at %f %f %f map %u, level %u",
                player->GetGuidStr().c_str(), player->GetPositionX(), player->GetPositionY(), player->GetPositionZ(), player->GetMapId(), player->GetLevel());

            // On the world thread: the guild's next leader may be on another map.
            if (player->GetGuildId())
            {
                sWorld.GetMessager().AddMessage([guildId = player->GetGuildId(), guid = player->GetObjectGuid()](World* /*world*/)
                {
                    if (Guild* guild = sGuildMgr.GetGuildById(guildId))
                        if (guild->GetLeaderGuid() == guid)
                            guild->PassLeadership();
                });
            }

            SpawnGravestone(player);
            player->BuildPlayerRepop();
            SetKickTimer(player, 300 * IN_MILLISECONDS);
        }

        void MailReward(Player* player, uint32 itemId, char const* subject, std::string const& body)
        {
            Item* item = Item::CreateItem(itemId, 1, player->GetObjectGuid());
            if (!item)
                return;
            item->SaveToDB();

            MailDraft(subject, body)
                .AddItem(item)
                .SendMailTo(player, MailSender(MAIL_CREATURE, uint32(16547), MAIL_STATIONERY_DEFAULT), MAIL_CHECK_MASK_COPIED, 0, 30 * DAY);
        }

        // Hardcore characters between 55 and 59 get the letter that starts the Inferno attunement, once.
        void CheckInfernoInvite(Player* player, uint32 level)
        {
            if (level < 55 || level >= PLAYER_MAX_LEVEL || !IsHc(player) || player->HasCustomFlag(CustomPlayerFlags(CUSTOM_FLAG_SENT_INFERNO_INVITE)))
                return;

            Item* item = Item::CreateItem(ITEM_MYSTERIOUS_MISSIVE, 1, player->GetObjectGuid());
            if (!item)
                return;
            item->SaveToDB();

            MailDraft("A Mysterious Missive", "This quest is the beginning of the Inferno Mode attunement.\n\nCompletion of this chain will result in PERMANENT hardcore gameplay, even upon reaching level 60.")
                .AddItem(item)
                .SendMailTo(player, MailSender(MAIL_CREATURE, uint32(81030), MAIL_STATIONERY_DEFAULT), MAIL_CHECK_MASK_COPIED, 0, 30 * DAY);

            player->SetCustomFlag(CustomPlayerFlags(CUSTOM_FLAG_SENT_INFERNO_INVITE));
        }

        // level is the new level; levelBefore the one the character had (the invite looks at it)
        void HandleLevelUp(Player* player, uint32 level, uint32 levelBefore)
        {
            if (!IsHc(player))
                return;

            if (level == PLAYER_MAX_LEVEL)
            {
                if (IsHcInferno(player))
                {
                    sWorld.SendGMText(LANG_GM_ANNOUNCE_COLOR, "Inferno",
                        (std::string(player->GetName()) + " has laughed in the face of death in the Hardcore challenge. " + player->GetName() + " has begun the Inferno Challenge!").c_str());
                    return;
                }

                sWorld.SendWorldText(STRING_IMMORTAL, player->GetName(), player->GetName());
                ChangeStatus(player, HARDCORE_STATUS_IMMORTAL);
                MailReward(player, ITEM_IMMORTAL_LOCKBOX, "Lockbox of the Immortal Soul",
                    "Greetings, hero! Like you I undertook the same journey you have. I weathered the greatest dangers and foes without ever losing consciousness or falling to the brink of death.\n\n"
                    "Now I stand immortal, just as you do. I have reached the peak of my power!\n\n"
                    "To celebrate your ascension in the ranks of immortality, I have attached a tabard that only we can wear.\n\n"
                    " Wear it with pride and continue to avoid death! If you continue on this path, we shall meet one day.");
                return;
            }

            if (level == 20 || level == 30 || level == 40 || level == 50)
                SendHardcoreWorldText(STRING_LEVEL, level, 35, player->GetName(), level);

            CheckInfernoInvite(player, levelBefore);
        }

        bool InBattleGround(Player const* player)
        {
            return IsHc(player) && player->InBattleGround();
        }

        class HardcoreDeathPlayer : public PlayerScript
        {
        public:
            HardcoreDeathPlayer() : PlayerScript("mod-hardcore_death", { PLAYERHOOK_ON_BEFORE_UPDATE, PLAYERHOOK_ON_LEVEL_CHANGED,
                PLAYERHOOK_ON_GIVE_EXP, PLAYERHOOK_ON_LOGIN, PLAYERHOOK_ON_LOGOUT }) {}

            void OnBeforeUpdate(Player* player, uint32 diff) override
            {
                if (player->IsInWorld())
                    UpdateTimers(player, diff);
            }

            void OnLevelChanged(Player* player, uint8 oldLevel) override
            {
                HandleLevelUp(player, player->GetLevel(), oldLevel);
            }

            // no experience in battlegrounds
            void OnGiveXP(Player* player, uint32& amount, Unit* /*victim*/) override
            {
                if (InBattleGround(player))
                    amount = 0;
            }

            void OnLogin(Player* player) override
            {
                CheckInfernoInvite(player, player->GetLevel());
            }

            void OnLogout(Player* player) override
            {
                Forget(player);
            }
        };

        void OnDealDamage(McmHookUnitDealDamage* hook)
        {
            Unit* attacker = static_cast<Unit*>(hook->attacker);
            Unit* victim = static_cast<Unit*>(hook->victim);
            if (hook->stage == 0)
            {
                // the warlock's Infernal and Doomguard turn on their summoner; against hardcore characters they hit and last a tenth
                if (attacker->IsCreature() && (attacker->GetEntry() == NPC_INFERNAL || attacker->GetEntry() == NPC_DOOMGUARD) && IsHc(victim))
                    hook->damage /= 10;
                // and a hardcore character hits both ten times as hard (the original tests the attacker's entry for the
                // Doomguard, a slip: a player is never one, so only the Infernal took ten times)
                else if (IsHc(attacker) && victim->IsCreature() && (victim->GetEntry() == NPC_INFERNAL || victim->GetEntry() == NPC_DOOMGUARD))
                    hook->damage *= 10;
            }
            // no death while the server lags
            else if (hook->stage == 1 && IsHc(victim) && HitsDiffThreshold())
            {
                DiffVetoLog(victim);
                hook->veto = 1;
            }
        }

        void OnUnitKilled(McmHookUnitKilled* hook)
        {
            Player* victim = static_cast<Player*>(hook->victim);
            SpellEntry const* spell = static_cast<SpellEntry const*>(hook->spell_info);
            if (IsHc(victim) && !(spell && spell->Id == SPELL_SPIRIT_OF_REDEMPTION_DAMAGE))
            {
                AnnounceDeath(victim, static_cast<Unit const*>(hook->killer));
                LogDeath(victim);
            }
        }
    }

    // ---- the way in: money, items (equipped ones worth up to a silver, the hearthstone and quivers'
    // ammunition stay), received mail, auctions, sent mail and the group are dropped ----
    bool EnterMode(Player* player)
    {
        if (IsHc(player))
            return false;

        ChangeStatus(player, HARDCORE_STATUS_ALIVE);

        if (Group* group = player->GetGroup())
        {
            group->RemoveAllInvites();
            group->RemoveMember(player->GetObjectGuid(), GROUP_LEAVE);
        }

        if (player->GetTradeData())
            player->TradeCancel(true);

        player->SetMoney(0);

        for (uint8 i = EQUIPMENT_SLOT_START; i < EQUIPMENT_SLOT_END; ++i)
        {
            if (Item* item = player->GetItemByPos(INVENTORY_SLOT_BAG_0, i))
            {
                if (item->GetProto()->SellPrice > 1 * SILVER)
                    player->DestroyItem(INVENTORY_SLOT_BAG_0, i, true);
                else
                {
                    item->ClearEnchantment(TEMP_ENCHANTMENT_SLOT, true);
                    item->ClearEnchantment(PERM_ENCHANTMENT_SLOT, true);
                }
            }
        }

        for (uint8 i = INVENTORY_SLOT_ITEM_START; i < INVENTORY_SLOT_ITEM_END; ++i)
            if (Item* item = player->GetItemByPos(INVENTORY_SLOT_BAG_0, i))
                if (item->GetEntry() != ITEM_HEARTHSTONE)
                    player->DestroyItem(INVENTORY_SLOT_BAG_0, i, true);

        for (uint8 i = INVENTORY_SLOT_BAG_START; i < INVENTORY_SLOT_BAG_END; ++i)
        {
            Item* bagItem = player->GetItemByPos(INVENTORY_SLOT_BAG_0, i);
            if (!bagItem)
                continue;

            bool const isQuiver = bagItem->GetProto()->Class == ITEM_CLASS_QUIVER;
            Bag* bag = static_cast<Bag*>(bagItem);
            for (uint32 j = 0; j < bag->GetBagSize(); ++j)
                if (Item* item = bag->GetItemByPos(j))
                    if (!isQuiver || item->GetProto()->Class != ITEM_CLASS_PROJECTILE)
                        player->DestroyItem(i, j, true);

            if (!isQuiver)
                player->DestroyItem(INVENTORY_SLOT_BAG_0, i, true);
        }

        for (uint8 i = BANK_SLOT_ITEM_START; i < BANK_SLOT_ITEM_END; ++i)
            if (player->GetItemByPos(INVENTORY_SLOT_BAG_0, i))
                player->DestroyItem(INVENTORY_SLOT_BAG_0, i, true);

        for (uint8 i = BANK_SLOT_BAG_START; i < BANK_SLOT_BAG_END; ++i)
        {
            Item* bagItem = player->GetItemByPos(INVENTORY_SLOT_BAG_0, i);
            if (!bagItem)
                continue;

            Bag* bag = static_cast<Bag*>(bagItem);
            for (uint32 j = 0; j < bag->GetBagSize(); ++j)
                if (bag->GetItemByPos(j))
                    player->DestroyItem(i, j, true);
            player->DestroyItem(INVENTORY_SLOT_BAG_0, i, true);
        }

        for (uint32 i = BUYBACK_SLOT_START; i < BUYBACK_SLOT_END; ++i)
            player->RemoveItemFromBuyBackSlot(i, true);

        // received mail, except the letters of the mode
        if (MasterPlayer* master = player->GetSession()->GetMasterPlayer())
        {
            for (auto itr = master->GetMailBegin(); itr != master->GetMailEnd(); ++itr)
            {
                Mail* mail = *itr;
                if (mail->state == MAIL_STATE_DELETED || (mail->messageType == MAIL_CREATURE && mail->sender == HARDCORE_LETTER_SENDER))
                    continue;
                mail->state = MAIL_STATE_DELETED;
            }
            master->MarkMailsUpdated();
        }

        // Auctions without a bidder are taken off the houses (world thread: the houses change only there);
        // mail the character sent is deleted, the letters of the mode stay.
        uint32 const guidLow = player->GetGUIDLow();
        sWorld.GetMessager().AddMessage([guidLow](World* /*world*/)
        {
            sAuctionMgr.RemoveOwnerAuctions(guidLow);
        });
        CharacterDatabase.PExecute("DELETE FROM `item_instance` WHERE `guid` IN (SELECT `item_guid` FROM `mail_items` WHERE `mail_id` IN (SELECT `id` FROM `mail` WHERE `sender_guid` = %u AND `sender_guid` <> 51550))", guidLow);
        CharacterDatabase.PExecute("DELETE FROM `mail_items` WHERE `mail_id` IN (SELECT `id` FROM `mail` WHERE `sender_guid` = %u AND `sender_guid` <> 51550)", guidLow);
        CharacterDatabase.PExecute("DELETE FROM `mail` WHERE `sender_guid` = %u AND `sender_guid` <> 51550", guidLow);

        sLog.Player(player->GetSession(), LOG_CHAR, LOG_LVL_MINIMAL, "%s turned on Hardcore mode.", player->GetGuidStr().c_str());

        ScheduleItemSave(player);
        return true;
    }

    void SendHardcoreWorldText(int32 stringId, uint32 level, uint32 defaultMinLevel, ...)
    {
        for (auto const& itr : sWorld.GetAllSessions())
        {
            WorldSession* session = itr.second;
            Player* player = session ? session->GetPlayer() : nullptr;
            if (!player || !player->IsInWorld())
                continue;

            if (MessageLevel(player, defaultMinLevel) > level)
                continue;

            char const* text = sObjectMgr.GetMangosString(stringId, session->GetSessionDbLocaleIndex());
            char str[2048];
            va_list ap;
            va_start(ap, defaultMinLevel);
            vsnprintf(str, sizeof(str), text, ap);
            va_end(ap);
            ChatHandler(session).SendSysMessage(str);
        }
    }

    void RegisterDeath()
    {
        McmWantHook(MCM_HOOK_UNIT_DEAL_DAMAGE);
        McmWantHook(MCM_HOOK_UNIT_KILLED);
        McmWantHook(MCM_HOOK_PLAYER_RELEASE_WINDOW);
        McmWantHook(MCM_HOOK_PLAYER_KILLED);
        McmWantHook(MCM_HOOK_PLAYER_BUILD_REPOP);
        McmWantHook(MCM_HOOK_PLAYER_CAN_RESURRECT);
        McmWantHook(MCM_HOOK_CHAR_DELETE);
        LoadStateConfig();
        new HardcoreDeathPlayer();
    }

    bool OnDeathHook(uint32 id, McmHookArgs const* args)
    {
        switch (id)
        {
            case MCM_HOOK_UNIT_DEAL_DAMAGE:
                if (auto* hook = HookArgs<McmHookUnitDealDamage>(args))
                    OnDealDamage(hook);
                return true;
            case MCM_HOOK_UNIT_KILLED:
                if (auto* hook = HookArgs<McmHookUnitKilled>(args))
                    OnUnitKilled(hook);
                return true;
            // one life: no release window, no corpse, no resurrection unless forced
            case MCM_HOOK_PLAYER_RELEASE_WINDOW:
                if (auto* hook = HookArgs<McmHookPlayerReleaseWindow>(args))
                    if (IsHc(static_cast<Player const*>(hook->player)))
                        hook->no_release = 1;
                return true;
            case MCM_HOOK_PLAYER_KILLED:
                if (auto* hook = HookArgs<McmHookPlayerKilled>(args))
                {
                    Player* player = static_cast<Player*>(hook->player);
                    if (hook->just_died && IsHc(player) && StatusOf(player) != HARDCORE_STATUS_DEAD)
                        HandleDeath(player);
                }
                return true;
            case MCM_HOOK_PLAYER_BUILD_REPOP:
                // no corpse: the character stays where it died
                if (auto* hook = HookArgs<McmHookPlayerBuildRepop>(args))
                {
                    Player* player = static_cast<Player*>(hook->player);
                    if (IsHc(player))
                    {
                        player->SetHealth(1);
                        player->SetRooted(true);
                        player->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_SKINNABLE);
                        player->InterruptSpellsCastedOnMe(false, true);
                        hook->no_corpse = 1;
                    }
                }
                return true;
            case MCM_HOOK_PLAYER_CAN_RESURRECT:
                if (auto* hook = HookArgs<McmHookPlayerCanResurrect>(args))
                    if (!hook->force && IsHc(static_cast<Player const*>(hook->player)))
                        hook->result = 1;
                return true;
            case MCM_HOOK_CHAR_DELETE:
                // a hardcore character is always deleted for good
                if (auto* hook = HookArgs<McmHookCharDelete>(args))
                    if (IsHardcoreStatus(StatusOfGuid(hook->guid_low)))
                        hook->force_final = 1;
                return false;   // mod_hardcore.cpp pays the purchases back as well
            default:
                return false;
        }
    }
}
