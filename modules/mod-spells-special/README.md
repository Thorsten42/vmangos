# mod-spells-special

The Tortoise special, turtle and gameobject scripts (`spell_special.cpp`, `spells_turtle.cpp`, and the two gameobject
scripts `go_wsg_flag` / `go_av_ryson_eye` of the battleground files) as one module for the MCM core. Needs core API
minor 30 (spell hooks; OnCanCastNonCombatSpellInCombat of minor 28, Spell::ForceConsumeCastItem of minor 30) plus the
exports of `sLockStore` and `TerrainInfo::IsOutdoors` (commit "exports: special", minor 27).

Each script is the Tortoise body, with the Tortoise file and line above its struct. Changes against Tortoise are only
API shims (see the status column). `mod-spells-special.Enable = 0` registers nothing and leaves the core's own scripts bound.

Source files: `mod_spells_special_special.cpp`, `mod_spells_special_turtle.cpp`, `mod_spells_special_go.cpp`,
shared helpers in `mod_spells_special.h`. The generic creature AI `generic_spell_ai` (needs `creature_template.spell_id1..4`
data), the Sunnyglade battleground NPCs (need a core battleground) and the boss scripts of mod-onyxias-lair are not part of this module.

## Scripts

| script name | spell ids | Tortoise file:line | status |
|---|---|---|---|
| `spell_emperor_mutate_bug` | 802 (1) | spell_special.cpp:42 | replaces core |
| `spell_emperor_explode_bug` | 804 (1) | spell_special.cpp:42 | replaces core |
| `spell_shazzrah_gate` | 23138 (1) | spell_special.cpp:42 | replaces core |
| `spell_emerald_dragons_dream_fog` | 24781 (1) | spell_special.cpp:42 | replaces core |
| `spell_meteor` | 24340,26558,26789,28884 (4) | spell_special.cpp:50 | replaces core |
| `spell_special_split_weapon_damage` | 47350,51164 (2) | spell_special.cpp:79 | ported |
| `spell_crustaceous_claws` | 51233 (1) | spell_special.cpp:95 | ported |
| `spell_special_summon_at_target` | 51289,51296 (2) | spell_special.cpp:108 | ported |
| `spell_harrowing_nets` | 51238 (1) | spell_special.cpp:130 | ported |
| `spell_winterax_ritual_suicide` | 46436 (1) | spell_special.cpp:141 | ported |
| `spell_simone_seductress_chain_lightning` | 23206 (1) | spell_special.cpp:303 | replaces core |
| `spell_darkmoon_steam_tonk_cannon` | 24933 (1) | spell_special.cpp:315 | replaces core |
| `spell_cannibalize_aura` | 20578 (1) | spell_special.cpp:327 | replaces core |
| `spell_activate_mg_turret` | 25026 (1) | spell_special.cpp:345 | replaces core |
| `spell_flamethrower` | 25027 (1) | spell_special.cpp:345 | replaces core |
| `spell_shadowmeld` | 20580 (1) | spell_special.cpp:364 | replaces core |
| `spell_stoneform` | 20594 (1) | spell_special.cpp:379 | replaces core |
| `spell_silithyst` | 29519 (1) | spell_special.cpp:389 | replaces core |
| `spell_controlling_steam_tonk` | 24937 (1) | spell_special.cpp:416 | replaces core |
| `spell_battleground_banner_open` | 21651 (1) | spell_special.cpp:441 | ported |
| `spell_decoy_place_loot` | 25720 (1) | spell_special.cpp:498 | ported |
| `spell_forbidden_capital_restriction` | 27433 (1) | spell_special.cpp:510 | ported |
| `spell_turtle_av_tied_up` | 46432,46433 (2) | spell_special.cpp:476 | ported |
| `spell_superconducting_magnet` | 45872 (1) | spell_special.cpp:616 | ported |
| `spell_baxxil_dummy` | 50060 (1) | spell_special.cpp:647 | ported |
| `spell_spell_momentum_passive` | 51003 (1) | spell_special.cpp:662 | ported |
| `spell_wisdom_of_the_makaru` | 51271 (1) | spell_special.cpp:683 | ported |
| `spell_frostfire` | 51280 (1) | spell_special.cpp:702 | ported |
| `spell_snowball_knockback` | 25677 (1) | spell_special.cpp:723 | ported |
| `spell_cast_in_combat` | (creature spells, by script name) | spell_special.cpp:725 (Tortoise development line) | ported (core hook SpellScript::OnCanCastNonCombatSpellInCombat, API minor 28) |
| `spell_burning_blood_visual` | 46434 (1) | spell_special.cpp:218 | ported |
| `spell_dust_of_disappearance` | 52503 (1) | spell_special.cpp:229 | ported |
| `spell_inactive_tracker` | 44025 (1) | spell_special.cpp:238 | ported |
| `spell_vampirism` | 45420,45421,45422,45423,45424,51001 (6) | spell_special.cpp:279 | ported (heal arithmetic widened to int64: Modifier::m_amount is signed here) |
| `spell_freezing_cold_passive` | 51276 (1) | spell_special.cpp:292 | ported |
| `spell_mechanical_companion` | 23074,23075,23076,23133 (4) | spells_turtle.cpp:37 | ported |
| `spell_item_lunar_lantern` | 50100 (1) | spells_turtle.cpp:79 | ported |
| `spell_item_travelers_boat` | 46060 (1) | spells_turtle.cpp:115 | ported |
| `spell_item_travelers_tent` | 46058 (1) | spells_turtle.cpp:149 | ported |
| `spell_item_simple_wooden_planter` | 46062 (1) | spells_turtle.cpp:189 | ported |
| `spell_item_portable_wormhole` | 46012 (1) | spells_turtle.cpp:232 | ported |
| `spell_item_picnic_basket` | 56067 (1) | spells_turtle.cpp:270 | ported |
| `spell_item_toy_train_set` | 45840 (1) | spells_turtle.cpp:298 | ported |
| `spell_item_summon_utility_object` | 36600,46001,46002 (3) | spells_turtle.cpp:326 | ported |
| `spell_item_guild_house_teleport` | 46010 (1) | spells_turtle.cpp:378 | ported (the guild house store of Tortoise ObjectMgr is kept by the module: characters table `guild_house`, created when missing, and `.guildhouse on/off/reload`; no core change) |
| `spell_item_city_protector_teleport` | 46035 (1) | spells_turtle.cpp:420 | ported |
| `spell_item_ritual_table` | 45407,45920 (2) | spells_turtle.cpp:476 | ported |
| `spell_item_skin_change_token` | 56053 (1) | spells_turtle.cpp:508 | not registered: provided by mod-custom-character-skins |
| `spell_item_teleport_to_gm_island` | 46028 (1) | spells_turtle.cpp:550 | ported |
| `spell_item_toggle_gm_invisibility` | 56047 (1) | spells_turtle.cpp:562 | ported |
| `spell_item_teresas_copper_coin` | 48304 (1) | spells_turtle.cpp:585 | ported (core Spell::ForceConsumeCastItem, API minor 30) |
| `spell_item_spitelash_shrine_offering` | 48305 (1) | spells_turtle.cpp:609 | ported (core Spell::ForceConsumeCastItem, API minor 30) |
| `spell_turtle_toy_collection` | 46003,46096 (2) | spells_turtle.cpp:633 | not registered: provided by mod-collection-toy |
| `spell_item_display_debug` | 56043,56044,56045 (3) | spells_turtle.cpp:652 | ported |
| `spell_item_gm_flight_mode` | 56046 (1) | spells_turtle.cpp:681 | ported (`Player::SetFlying` and the space-bar re-sync in `HandleMovementOpcodes`) |
| `spell_item_jukebox` | 29999 (1) | spells_turtle.cpp:713 | ported |
| `spell_item_illusion` | 31960,31961,31962,31963,31964,31965,3... (40) | spells_turtle.cpp:741 | ported (Player::hasIllusion flag writes dropped: member absent in this core, only read by the Tortoise per-viewer display filter) |
| `spell_item_jukebox_music` | 57531,57532,57533,57534,57535,57536,5... (16) | spells_turtle.cpp:954 | ported |
| `spell_item_green_glow` | 12709 (1) | spells_turtle.cpp:995 | ported |
| `spell_item_hallowed_wand` | 24717,24718,24719,24720,24737 (5) | spells_turtle.cpp:1037 | ported |
| `spell_item_trick` | 24714 (1) | spells_turtle.cpp:1053 | ported |
| `spell_item_magic_wings` | 24742 (1) | spells_turtle.cpp:1081 | ported |
| `spell_item_trick_or_treat` | 24751 (1) | spells_turtle.cpp:1092 | ported |
| `spell_reindeer_transformation` | 25860 (1) | spells_turtle.cpp:1106 | replaces core |
| `spell_turtle_companion_collection` | 46498 (1) | spells_turtle.cpp:1130 | not registered: provided by mod-collection-pet (also needs AwardTitle/HasEarnedTitle, ForceConsumeCastItem) |
| `spell_turtle_mount_collection` | 46499 (1) | spells_turtle.cpp:1169 | not registered: provided by mod-collection-mount |
| `spell_turtle_glyph_of_the_beastkeeper` | 57580 (1) | spells_turtle.cpp:1201 | ported (core Spell::ForceConsumeCastItem, API minor 30; inert while the core's MAX_PET_STABLES is 2: the cast is always refused with the Tortoise "unlock the third slot" notice) |
| `spell_turtle_taming_quest_credit` | 44000,44002,44004,44006,44008,44010,4... (18) | spells_turtle.cpp:1245 | ported |
| `go_wsg_flag` | GO 179830,179831 | battleground.cpp:212 | ported (GameObjectAI) |
| `go_av_ryson_eye` | GO 178584 | battleground_alterac.cpp:3986 | ported (GameObjectAI) |

Registered by the module: 51 ported new (spell_cast_in_combat and the three ForceConsumeCastItem scripts with API
minors 28 and 30; gm_flight_mode and guild_house_teleport without a core change), 15 replace a script of the same name
that the core registers itself, none blocked, 4 not registered because another module already provides the script.

## Guild houses

Tortoise keeps the guild house teleport points in the characters table `guild_house` (guild_id, map_id, position_x/y/z,
orientation), loaded by `ObjectMgr::LoadGuildHouses` and set by `.guild house on/off` with `.reload housing` (Tortoise
ObjectMgr.cpp:5690-5720, Commands.cpp:333, 2696). The module keeps that store itself: at startup it creates the table if
it is missing (same columns) and reads it; `.guildhouse on` (security 5) sets the house of the GM's guild to where the GM
stands, `.guildhouse off` removes it, `.guildhouse reload` reads the table again. On/off change the store at once (Tortoise
needed the reload). A Tortoise characters database brings its rows along unchanged.

## GM flight mode

Tortoise `Player::SetFlying` (Player.cpp:24919) sets the swimming and levitating move flags and the Tortoise movement handler
keeps the swim flag while the player flies (MovementHandler.cpp:392). `Player::SetFlying` here does the same: swimming and
keep-swim-state flags (Tortoise's levitating flag is this core's keep-swim-state flag), no hover, jumping and falling removed, the
swimming flag kept on switching off in water, and the fly cheat option for the movement anticheat. The movement handler adds
the swimming flag again to a flying player's packet that lacks it (the space bar) and sends the correction to the player too.
`.cheat status` lists the flight as "Fly".
