// The challenge modes of TortoiseWoW as a module: the create-screen choice (MCM_HOOK_CHAR_CREATE_EXTRA stores the mask, the
// first login learns the spells), the XP rules (MCM_HOOK_PLAYER_XP_RATE, OnGiveXP), War mode PvP (MCM_HOOK_PLAYER_PVP_STATE) and the
// equip rules of Craftmaster and Vagrant's Endeavor (MCM_HOOK_PLAYER_CAN_EQUIP). Hardcore is the core's own mortality status:
// bit 0 of the mask calls Player::SetupHardcoreMode and HasChallenge(CHALLENGE_HARDCORE) is Player::IsHardcore().
// Not here (open): exhaustion (no rested XP, double weapon skill), the Lunatic level override of dungeon entrances, the
// battleground ban, titles and reward mails (the core has no titles).
#include "mod_challenge_modes_api.h"
#include "../../mod-player-state/src/mod_player_state_api.h"
#include "Config/Config.h"

namespace mod_challenge_modes
{
    float g_slowXpFactor = 0.5f;
    float g_warXpFactor = 1.2f;
    uint32 g_heroicMaxLevel = 58;

    // the bits of the create-screen mask, in order
    constexpr uint32 MaskSpells[] =
    {
        SPELL_HARDCORE,         // bit 0
        SPELL_SLOW_AND_STEADY,  // bit 1
        SPELL_WAR_MODE,         // bit 2
        SPELL_VARGANT_MODE,     // bit 3
        SPELL_CRAFTMASTER,      // bit 4
        SPELL_LUNATIC,          // bit 5
        SPELL_BOARING_MODE,     // bit 6
        SPELL_EXHAUSTION_MODE,  // bit 7
        SPELL_BREWMASTER,       // bit 8
        SPELL_HEROIC,           // bit 9
    };

    class ChallengePlayer : public PlayerScript
    {
    public:
        ChallengePlayer() : PlayerScript("mod-challenge-modes_player", { PLAYERHOOK_ON_LOGIN, PLAYERHOOK_ON_GIVE_EXP, PLAYERHOOK_ON_LEVEL_CHANGED }) {}

        void OnLogin(Player* player) override
        {
            auto pending = GetPlayerVariable(player, PlayerVariables::PendingChallengeMask);
            if (pending && *pending != "0" && !pending->empty())
            {
                uint32 const mask = uint32(strtoul(pending->c_str(), nullptr, 10));
                for (uint32 i = 0; i < sizeof(MaskSpells) / sizeof(MaskSpells[0]); ++i)
                    if ((mask & (1u << i)) && !player->HasSpell(MaskSpells[i]))
                        player->LearnSpell(MaskSpells[i], false);

                if (mask & 1u)
                    player->SetupHardcoreMode();

                SetPlayerVariable(player, PlayerVariables::PendingChallengeMask, "0");
            }

            // the state is the spell: a War mode character is flagged at every login
            if (HasChallenge(player, CHALLENGE_WAR_MODE))
                player->SetPvP(true);
        }

        void OnGiveXP(Player* player, uint32& amount, Unit* victim) override
        {
            if (!amount)
                return;

            if (HasChallenge(player, CHALLENGE_BREWMASTER) && Player::GetDrunkenstateByValue(player->GetDrunkValue()) != DRUNKEN_SMASHED)
            {
                amount = 0;
                return;
            }

            if (HasChallenge(player, CHALLENGE_HEROIC))
            {
                uint32 const level = player->GetLevel();
                if (level >= g_heroicMaxLevel)
                {
                    FinishHeroic(player);
                    amount = 0;
                    return;
                }
                if (victim && victim->GetLevel() < level + 3)
                {
                    amount = 0;
                    return;
                }
                // never past the last level: the XP that would carry over is dropped
                if (level + 1 == g_heroicMaxLevel)
                {
                    uint32 const next = player->GetUInt32Value(PLAYER_NEXT_LEVEL_XP);
                    uint32 const have = player->GetUInt32Value(PLAYER_XP);
                    if (next > have && amount > next - have)
                        amount = next - have;
                }
            }

            if (HasChallenge(player, CHALLENGE_BOARING_MODE) && victim)
            {
                Creature* creature = victim->ToCreature();
                if (!creature || creature->GetCreatureInfo()->pet_family != CREATURE_FAMILY_BOAR)
                    amount = 0;
            }
        }

        void OnLevelChanged(Player* player, uint8 /*oldLevel*/) override
        {
            if (HasChallenge(player, CHALLENGE_HEROIC) && player->GetLevel() >= g_heroicMaxLevel)
                FinishHeroic(player);
        }

    private:
        static void FinishHeroic(Player* player)
        {
            player->RemoveSpell(SPELL_HEROIC, false, false);
            ChatHandler(player).SendSysMessage("You have completed the Trial of Heroism.");
            sLog.outString("[mod-challenge-modes] %s completed the Heroic challenge (no title: the core has none)", player->GetName());
        }
    };

    class ChallengeWorld : public WorldScript
    {
    public:
        ChallengeWorld() : WorldScript("mod-challenge-modes_world") {}

        bool OnMcmHook(uint32 id, McmHookArgs const* args) override
        {
            if (!args)
                return false;
            switch (id)
            {
                case MCM_HOOK_CHAR_CREATE_EXTRA:
                {
                    if (args->size < sizeof(McmHookCharCreateExtra))
                        return false;
                    auto const* hook = static_cast<McmHookCharCreateExtra const*>(args);
                    if (hook->challenge_mask & ((1u << (sizeof(MaskSpells) / sizeof(MaskSpells[0]))) - 1))
                        CharacterDatabase.PExecute("REPLACE INTO `character_variables` (`lowGuid`, `variableType`, `value`) VALUES (%u, %u, '%u')",
                            hook->guid_low, uint32(PlayerVariables::PendingChallengeMask), hook->challenge_mask & ((1u << (sizeof(MaskSpells) / sizeof(MaskSpells[0]))) - 1));
                    return true;
                }
                case MCM_HOOK_PLAYER_XP_RATE:
                {
                    if (args->size < sizeof(McmHookPlayerXpRate))
                        return false;
                    auto* hook = const_cast<McmHookPlayerXpRate*>(static_cast<McmHookPlayerXpRate const*>(args));
                    Player const* player = static_cast<Player const*>(hook->player);
                    bool const slow = HasChallenge(player, CHALLENGE_SLOW_AND_STEADY);
                    bool const war = HasChallenge(player, CHALLENGE_WAR_MODE);
                    if (hook->mode != 2 && slow)
                    {
                        hook->kill_rate = 1.0f;     // Slow & Steady skips the XP rates
                        hook->elite_rate = 1.0f;
                    }
                    if (hook->mode != 1)
                    {
                        if (slow)
                            hook->multiplier *= g_slowXpFactor;
                        if (war)
                            hook->multiplier *= g_warXpFactor;
                    }
                    return true;
                }
                case MCM_HOOK_PLAYER_PVP_STATE:
                {
                    if (args->size < sizeof(McmHookPlayerPvpState))
                        return false;
                    auto* hook = const_cast<McmHookPlayerPvpState*>(static_cast<McmHookPlayerPvpState const*>(args));
                    if (HasChallenge(static_cast<Player const*>(hook->player), CHALLENGE_WAR_MODE))
                        hook->state = 1;
                    return true;
                }
                case MCM_HOOK_PLAYER_CAN_EQUIP:
                {
                    if (args->size < sizeof(McmHookPlayerCanEquip))
                        return false;
                    auto* hook = const_cast<McmHookPlayerCanEquip*>(static_cast<McmHookPlayerCanEquip const*>(args));
                    Player* player = static_cast<Player*>(hook->player);
                    ItemPrototype const* proto = static_cast<ItemPrototype const*>(hook->proto);
                    Item const* item = static_cast<Item const*>(hook->item);
                    if (!proto || !player->GetSession() || player->GetLevel() >= sWorld.getConfig(CONFIG_UINT32_MAX_PLAYER_LEVEL))
                        return false;

                    if (HasChallenge(player, CHALLENGE_CRAFTMASTER) && proto->InventoryType != INVTYPE_TABARD &&
                        (!item || item->GetGuidValue(ITEM_FIELD_CREATOR) != player->GetObjectGuid()))
                    {
                        player->GetSession()->SendNotification("You can only equip items you crafted yourself in the Traveling Craftmaster challenge.");
                        hook->result = EQUIP_ERR_CANT_DO_RIGHT_NOW;
                        return true;
                    }

                    if (HasChallenge(player, CHALLENGE_VAGRANT_MODE))
                    {
                        if (proto->Quality > ITEM_QUALITY_NORMAL)
                        {
                            player->GetSession()->SendNotification("You can only equip items of poor and common quality in the Vagrant's Endeavor challenge.");
                            hook->result = EQUIP_ERR_CANT_DO_RIGHT_NOW;
                            return true;
                        }
                        if (item && item->GetEnchantmentId(PERM_ENCHANTMENT_SLOT) > 0)
                        {
                            player->GetSession()->SendNotification("You cannot equip enchanted items while participating in a Vagrant's Endeavor challenge.");
                            hook->result = EQUIP_ERR_CANT_DO_RIGHT_NOW;
                            return true;
                        }
                    }
                    return false;
                }
            }
            return false;
        }
    };
}

void Addmod_challenge_modesScripts()
{
    if (!sConfig.GetBoolDefault("mod-challenge-modes.Enable", true))
    {
        sLog.outString("[mod-challenge-modes] disabled by mod-challenge-modes.Enable -- no script registered");
        return;
    }
    mod_challenge_modes::g_slowXpFactor = sConfig.GetFloatDefault("mod-challenge-modes.SlowXpFactor", 0.5f);
    mod_challenge_modes::g_warXpFactor = sConfig.GetFloatDefault("mod-challenge-modes.WarXpFactor", 1.2f);
    mod_challenge_modes::g_heroicMaxLevel = sConfig.GetIntDefault("mod-challenge-modes.HeroicMaxLevel", 58);
    new mod_challenge_modes::ChallengePlayer();
    new mod_challenge_modes::ChallengeWorld();
    sLog.outString("[mod-challenge-modes] create-screen challenges, XP rules, War mode PvP and equip rules registered");
}
