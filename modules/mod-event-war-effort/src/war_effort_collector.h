// SPDX-License-Identifier: GPL-2.0-or-later
// The War Effort collector's gossip texts and supply-pile tables: the NPC script's own data,
// moved out of the core header. The event's state stays in the core
// (src/scripts/events/war_effort_state.h).

#pragma once

#include "events/war_effort_state.h"

namespace mod_event_war_effort
{

struct WarEffortGossip
{
    uint32 itemId;
    uint32 progressTextAlliance;
    uint32 progressTextHorde;
    uint32 completeTextAlliance;
    uint32 completeTextHorde;
};

static const WarEffortGossip WarEffortGossipText[NUM_SHARED_OBJECTIVES + 2*NUM_FACTION_OBJECTIVES] = 
{
    // Shared
    { 2840, 7824, 7866, 7823, 7867 },   // Copper Bars
    { 8831, 7835, 7907, 7836, 7908 },   // Purple Lotus
    { 4304, 7845, 7912, 7846, 7846 },   // Thick Leather
    { 6887, 7861, 7927, 7862, 7928 },   // Spotted Yellowtail
    { 14529, 7853, 7923, 7854, 7924 },  // Runecloth Bandages

    // Alliance
    { 3575, 7829, 0, 7830, 0 },         // Iron Bar
    { 12359, 7831, 0, 7832, 0 },        // Thorium Bar
    { 8836, 7837, 0, 7838, 0 },         // Arthas' Tear
    { 3820, 7833, 0, 7834, 0 },         // Stranglekelp
    { 2318, 7840, 0, 7842, 0 },         // Light Leather
    { 2319, 7843, 0, 7844, 0 },         // Medium Leather
    { 12210, 7859, 0, 7860, 0 },        // Roast Raptor
    { 5095, 7856, 0, 7857, 0 },         // Rainbow Fin Albacore
    { 1251, 7847, 0, 7848, 0 },         // Linen Bandage
    { 6450, 7851, 0, 7852, 0 },         // Silk Bandage

    // Horde
    { 3576, 0, 7870, 0, 7871 },         // Tin Bar
    { 3860, 0, 7876, 0, 7877 },         // Mithril Bar
    { 2447, 0, 7878, 0, 7879 },         // Peacebloom
    { 4625, 0, 7905, 0, 7906 },         // Firebloom
    { 4234, 0, 7909, 0, 7910 },         // Heavy Leather
    { 8170, 0, 7914, 0, 7915 },         // Rugged Leather
    { 12209, 0, 7925, 0, 7926 },        // Lean Wolf Steak
    { 13935, 0, 7929, 0, 7930 },        // Baked Salmon
    { 3530, 0, 7918, 0, 7919 },         // Wool Bandage
    { 8544, 0, 7920, 0, 7921 }          // Mageweave Bandage
};

struct GOWarEffort
{
    int tier;      // The tier of the gobj. range from 1-5
    uint32 GOEntry;
    int faction;    // = GetTeamId() // Alliance = 0 Horde = 1
};

static const GOWarEffort GOBars[10] =
{
    // Alliance
    { 1, 180780, 0 },
    { 2, 180781, 0 },
    { 3, 180782, 0 },
    { 4, 180783, 0 },
    { 5, 180784, 0 },
    // Horde
    { 1, 180839, 1 },
    { 2, 180840, 1 },
    { 3, 180841, 1 },
    { 4, 180842, 1 },
    { 5, 180843, 1 }
};

static const GOWarEffort GOCooking[10] =
{
    // Alliance
    { 1, 180800, 0 },
    { 2, 180806, 0 },
    { 3, 180807, 0 },
    { 4, 180808, 0 },
    { 5, 180809, 0 },
    // Horde
    { 1, 180833, 1 },
    { 2, 180834, 1 },
    { 3, 180835, 1 },
    { 4, 180836, 1 },
    { 5, 180837, 1 }
};

static const GOWarEffort GOHerbs[10] =
{
    // Alliance
    { 1, 180801, 0 },
    { 2, 180802, 0 },
    { 3, 180803, 0 },
    { 4, 180804, 0 },
    { 5, 180805, 0 },
    // Horde
    { 1, 180819, 1 },
    { 2, 180820, 1 },
    { 3, 180821, 1 },
    { 4, 180822, 1 },
    { 5, 180823, 1 }
};

static const GOWarEffort GOSkins[10] =
{
    // Alliance
    { 1, 180692, 0 },
    { 2, 180693, 0 },
    { 3, 180694, 0 },
    { 4, 180695, 0 },
    { 5, 180696, 0 },
    // Horde
    { 1, 180813, 1 },
    { 2, 180814, 1 },
    { 3, 180815, 1 },
    { 4, 180816, 1 },
    { 5, 180817, 1 }
};

static const GOWarEffort GOBandages[10] =
{
    // Alliance
    { 1, 180674, 0 },
    { 2, 180675, 0 },
    { 3, 180676, 0 },
    { 4, 180677, 0 },
    { 5, 180678, 0 },
    // Horde
    { 1, 180827, 1 },
    { 2, 180828, 1 },
    { 3, 180829, 1 },
    { 4, 180830, 1 },
    { 5, 180831, 1 }
};

const WarEffortGossip& GetWarEffortGossip(uint32 item);
uint32 GetWarEffortGossipTextId(uint32 item, TeamId team, bool objectiveReached);

} // namespace mod_event_war_effort
