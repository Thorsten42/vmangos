// Honor rules where they differ from the core's weekly pool: earned honor becomes rank points at once (x10, capped by level),
// a fixed rank point table, a weekly decay that never drops below the highest rank reached, dishonorable kills that may
// make the rank points negative, and spendable honor (the currency of mod-custom-merchant) with a weekly cap.
//   MCM_HOOK_HONOR_ADD           rank points, currency credit, the record of the day, the PvP credit line
//   MCM_HOOK_HONOR_RANK          the rank table (CalculateRank / CalculateRankInfo)
//   MCM_HOOK_HONOR_MAINTENANCE   no weekly pool and no standing; decay with the highest-rank floor and the level cap
//   MCM_HOOK_PLAYER_HONOR_RANK_DISPLAY   the honor bar, clamped to the rank's range
//   MCM_HOOK_GM_MODIFY_HONOR     .modify honor currency <amount>
//   TW_HONOR addon request       the spendable honor of the character
#include "scriptPCH.h"
#include "ScriptObjects.h"
#include "Mcm/McmHooks.h"
#include "Config/Config.h"
#include "Chat.h"
#include "HonorMgr.h"
#include "../../mod-custom-merchant/src/mod_custom_merchant_currency.h"

#include <algorithm>
#include <cmath>
#include <cstring>

namespace mod_honor_rules
{
    float const HONOR_TO_RANK_POINTS = 10.0f;

    // [visual rank] = { rank points where it begins, rank points where the next begins }; [0] pads the table
    float const RankPointBounds[POSITIVE_HONOR_RANK_COUNT][2] =
    {
        { 0.0f,      0.0f       },
        { 0.0f,      2000.0f    },
        { 2000.0f,   5000.0f    },
        { 5000.0f,   10000.0f   },
        { 10000.0f,  20000.0f   },
        { 20000.0f,  35000.0f   },
        { 35000.0f,  55000.0f   },
        { 55000.0f,  80000.0f   },
        { 80000.0f,  110000.0f  },
        { 110000.0f, 145000.0f  },
        { 145000.0f, 185000.0f  },
        { 185000.0f, 300000.0f  },
        { 300000.0f, 475000.0f  },
        { 475000.0f, 700000.0f  },
        { 700000.0f, 1000000.0f },
    };

    float g_rate = 1.0f;
    uint32 g_weeklyCap = 20000;
    float g_racialLeaderHonor = 49.0f;

    float MaximumRpAtLevel(uint32 level)
    {
        if (level <= 29)
            return 6500.0f;
        if (level <= 35)
            return 7150.0f + 1380.0f * (level - 30);
        if (level <= 39)
            return 14050.0f + 3156.25f * (level - 35);
        if (level <= 43)
            return 26675.0f + 5806.25f * (level - 39);
        if (level <= 52)
            return 49900.0f + 14300.0f * (level - 43);
        if (level <= 60)
            return 178600.0f + 102675.0f * (level - 52);
        return 1000000.0f;
    }

    struct RankInfo
    {
        uint32 rank = 0;        // internal 0..18
        int32 visual = 0;       // -4..14
        float minRp = 0.0f;
        float maxRp = 2000.0f;
        bool positive = true;
    };

    // the bounds of info.rank (info.positive as the caller set it)
    void CalculateRankInfo(RankInfo& info)
    {
        if (info.rank == 0)
        {
            info = RankInfo();
            return;
        }
        info.visual = info.rank > NEGATIVE_HONOR_RANK_COUNT ? int32(info.rank) - NEGATIVE_HONOR_RANK_COUNT : -int32(info.rank);
        if (info.positive && info.visual > 0)
        {
            uint32 visual = std::min<uint32>(uint32(info.visual), POSITIVE_HONOR_RANK_COUNT - 1);
            info.minRp = RankPointBounds[visual][0];
            info.maxRp = RankPointBounds[visual][1];
            return;
        }
        float maxRp = (int32(info.rank) - NEGATIVE_HONOR_RANK_COUNT) * 5000.0f;
        if (maxRp < 0.0f)
            maxRp = -maxRp;
        info.maxRp = maxRp;
        info.minRp = maxRp > 5000.0f ? maxRp - 5000.0f : 2000.0f;
    }

    RankInfo CalculateRank(float rankPoints)
    {
        RankInfo info;
        if (rankPoints == 0.0f)
            return info;
        info.positive = rankPoints > 0.0f;
        if (!info.positive)
        {
            rankPoints = -rankPoints;
            if (rankPoints < 2000.0f)
                info.rank = NEGATIVE_HONOR_RANK_COUNT;
            else if (rankPoints > (NEGATIVE_HONOR_RANK_COUNT - 1) * 5000.0f)
                info.rank = 1;
            else
                info.rank = NEGATIVE_HONOR_RANK_COUNT - (uint32(rankPoints / 5000.0f) + 1);
            CalculateRankInfo(info);
            return info;
        }
        info.rank = HONOR_RANK_COUNT - 1;
        for (uint32 visual = 1; visual < POSITIVE_HONOR_RANK_COUNT; ++visual)
            if (rankPoints < RankPointBounds[visual][1])
            {
                info.rank = NEGATIVE_HONOR_RANK_COUNT + visual;
                break;
            }
        CalculateRankInfo(info);
        return info;
    }

    // the weekly decay of rank points without earning; never below the first rank point of the highest rank reached
    float CalculateRpDecay(float oldRp, uint32 highestRank)
    {
        float decay = std::floor(0.2f * oldRp + 0.5f);
        float delta = 0.0f - decay;
        if (delta < 0.0f)
            delta = delta / 2;
        if (delta < -2500.0f)
            delta = -2500.0f;
        float newRp = oldRp + delta;
        if (highestRank > 1 + NEGATIVE_HONOR_RANK_COUNT)
        {
            uint32 visual = std::min<uint32>(highestRank - NEGATIVE_HONOR_RANK_COUNT, POSITIVE_HONOR_RANK_COUNT - 1);
            newRp = std::max(newRp, RankPointBounds[visual][0]);
        }
        return newRp;
    }

    uint8 HonorBar(float rankPoints, RankInfo const& rank)
    {
        float span = rank.maxRp - rank.minRp;
        float progress = span > 0.0f ? (std::fabs(rankPoints) - rank.minRp) / span : 0.0f;
        progress = std::max(0.0f, std::min(1.0f, progress));
        return uint8(int32(progress * (rank.positive ? 255.0f : -255.0f)));
    }

    void OnHonorAdd(McmHookHonorAdd* hook)
    {
        Player* player = static_cast<Player*>(hook->player);
        float cp = hook->cp;
        if (cp <= 0.0f || !player)
        {
            hook->skip = 1;
            return;
        }

        // a racial leader gives a fixed honor (the core's value is for the 1.12 pool)
        if (hook->type == HONORABLE && g_racialLeaderHonor > 0.0f && hook->source)
            if (Creature const* creature = static_cast<Unit const*>(hook->source)->ToCreature())
                if (creature->IsRacialLeader())
                    cp = g_racialLeaderHonor;

        // a creature that is not a racial leader shows the first rank in the credit line
        hook->creature_credit_rank = (HONOR_RANK_COUNT - POSITIVE_HONOR_RANK_COUNT) + 1;

        if (hook->type == DISHONORABLE)
        {
            // taken from the rank points at once, which may become negative
            hook->rank_points = hook->old_rank_points - cp;
            hook->record_cp = cp;
            hook->credit = -cp;
            return;
        }

        cp *= g_rate;
        if (cp <= 0.0f)
        {
            hook->skip = 1;
            return;
        }

        hook->rank_points = std::min(MaximumRpAtLevel(player->GetLevel()), hook->old_rank_points + cp * HONOR_TO_RANK_POINTS);
        uint32 credited = mod_custom_merchant::AddSpendableHonor(player, uint32(std::max(1.0f, std::ceil(cp))), hook->week_begin_day, g_weeklyCap);
        // after the weekly cap the kill still counts (record 0) but no credit line is shown
        hook->record_cp = float(credited);
        hook->credit = float(credited);
    }

    void OnHonorRank(McmHookHonorRank* hook)
    {
        RankInfo info;
        if (hook->stage == 0)
            info = CalculateRank(hook->rank_points);
        else
        {
            info.rank = hook->rank;
            info.positive = hook->positive != 0;
            CalculateRankInfo(info);
        }
        hook->rank = info.rank;
        hook->visual_rank = info.visual;
        hook->min_rp = info.minRp;
        hook->max_rp = info.maxRp;
        hook->positive = info.positive ? 1 : 0;
    }

    void OnMaintenance(McmHookHonorMaintenance* hook)
    {
        if (hook->stage == 0)
        {
            hook->no_standing = 1;
            return;
        }
        float newRp = CalculateRpDecay(hook->old_rp, hook->highest_rank);
        hook->earning = 0.0f;
        hook->standing = 0;
        hook->new_rp = std::min(MaximumRpAtLevel(hook->level), newRp);
    }

    void OnRankDisplay(McmHookPlayerHonorRankDisplay* hook)
    {
        Player* player = static_cast<Player*>(hook->player);
        if (!player)
            return;
        float rankPoints = player->GetHonorMgr().GetRankPoints();
        hook->bar = HonorBar(rankPoints, CalculateRank(rankPoints));
    }

    bool OnModifyHonor(McmHookGmModifyHonor* hook)
    {
        if (!hook->field || !hook->handler || !hook->target)
            return false;
        // the same abbreviation rule as the core's fields: "cur" is "currency"
        std::size_t len = strlen(hook->field);
        if (!len || len > strlen("currency") || strncmp(hook->field, "currency", len) != 0)
            return false;
        ChatHandler* handler = static_cast<ChatHandler*>(hook->handler);
        Player* target = static_cast<Player*>(hook->target);
        uint32 honor = mod_custom_merchant::ModifySpendableHonor(target, hook->amount);
        handler->PSendSysMessage("Honor currency of %s is now %u.", target->GetName(), honor);
        hook->handled = 1;
        return true;
    }

    class HonorRulesWorld : public WorldScript
    {
    public:
        HonorRulesWorld() : WorldScript("mod-honor-rules_world", { WORLDHOOK_ON_LOAD_CUSTOM_DATABASE_TABLE }) {}

        void OnLoadCustomDatabaseTable() override { mod_custom_merchant::EnsurePvpCurrencyTable(); }

        bool OnMcmHook(uint32 id, McmHookArgs const* args) override
        {
            switch (id)
            {
                case MCM_HOOK_HONOR_ADD:
                    if (args->size < sizeof(McmHookHonorAdd))
                        return false;
                    OnHonorAdd(const_cast<McmHookHonorAdd*>(static_cast<McmHookHonorAdd const*>(args)));
                    return true;
                case MCM_HOOK_HONOR_RANK:
                    if (args->size < sizeof(McmHookHonorRank))
                        return false;
                    OnHonorRank(const_cast<McmHookHonorRank*>(static_cast<McmHookHonorRank const*>(args)));
                    return true;
                case MCM_HOOK_HONOR_MAINTENANCE:
                    if (args->size < sizeof(McmHookHonorMaintenance))
                        return false;
                    OnMaintenance(const_cast<McmHookHonorMaintenance*>(static_cast<McmHookHonorMaintenance const*>(args)));
                    return true;
                case MCM_HOOK_PLAYER_HONOR_RANK_DISPLAY:
                    if (args->size < sizeof(McmHookPlayerHonorRankDisplay))
                        return false;
                    OnRankDisplay(const_cast<McmHookPlayerHonorRankDisplay*>(static_cast<McmHookPlayerHonorRankDisplay const*>(args)));
                    return false;   // the rank byte and keep stay with whoever else answers
                case MCM_HOOK_GM_MODIFY_HONOR:
                    if (args->size < sizeof(McmHookGmModifyHonor))
                        return false;
                    return OnModifyHonor(const_cast<McmHookGmModifyHonor*>(static_cast<McmHookGmModifyHonor const*>(args)));
            }
            return false;
        }
    };

    class HonorRulesPlayer : public PlayerScript
    {
    public:
        HonorRulesPlayer() : PlayerScript("mod-honor-rules_player", { PLAYERHOOK_ON_ADDON_MESSAGE }) {}

        // "TW_HONOR\tC2S_HONOR_REQUEST" (guild addon message): answer with the spendable honor
        bool OnAddonMessage(Player* from, std::string const& msg) override
        {
            static char const prefix[] = "TW_HONOR\t";
            if (!from || !from->GetSession() || msg.compare(0, sizeof(prefix) - 1, prefix) != 0)
                return false;
            if (msg.find("C2S_HONOR_REQUEST", sizeof(prefix) - 1) != std::string::npos)
                mod_custom_merchant::SendHonorCurrencyUpdate(from);
            return true;
        }
    };
}

void Addmod_honor_rulesScripts()
{
    if (!sConfig.GetBoolDefault("mod-honor-rules.Enable", true))
    {
        sLog.outString("[mod-honor-rules] disabled by mod-honor-rules.Enable -- no script registered");
        return;
    }
    mod_honor_rules::g_rate = sConfig.GetFloatDefault("mod-honor-rules.Rate", 1.0f);
    mod_honor_rules::g_weeklyCap = sConfig.GetIntDefault("mod-honor-rules.WeeklyHonorCap", 20000);
    mod_honor_rules::g_racialLeaderHonor = sConfig.GetFloatDefault("mod-honor-rules.RacialLeaderHonor", 49.0f);
    McmWantHook(MCM_HOOK_HONOR_ADD);
    McmWantHook(MCM_HOOK_HONOR_RANK);
    McmWantHook(MCM_HOOK_HONOR_MAINTENANCE);
    McmWantHook(MCM_HOOK_PLAYER_HONOR_RANK_DISPLAY);
    McmWantHook(MCM_HOOK_GM_MODIFY_HONOR);
    new mod_honor_rules::HonorRulesWorld();
    new mod_honor_rules::HonorRulesPlayer();
    sLog.outString("[mod-honor-rules] immediate rank points, the fixed rank table, decay with the highest-rank floor, spendable honor (weekly cap %u) and TW_HONOR registered",
        mod_honor_rules::g_weeklyCap);
}
