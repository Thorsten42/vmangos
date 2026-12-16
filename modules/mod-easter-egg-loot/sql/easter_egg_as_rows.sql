-- The Holiday Cache (92010) and Gizbert Eggwell (60150): its C++ as rows -- EPIC10 tier 2.
-- Written by the trt repo's scripts/tier2/a48_easter_egg.py from d6_world; easter_egg_restore.sql puts
-- back what this replaces. R8: a person applies it, into the world database.
--
-- The C++ keeps its script names: mod-easter-egg-loot is the switch (AM1, handoff/manager-091).
-- Loaded, the C++ runs as before -- a script found by name comes first. Unloaded
-- (`module unload mod-easter-egg-loot`, which gives every creature standing a new AI at once),
-- the names find no script and the creatures run these rows (their ai_name).
--
-- Gizbert Eggwell (60150): gossip_menu_id 0 -> 6015000 (gossip_menu text 64000, as the C++ sent), and one option of type 19
-- (GOSSIP_OPTION_LOOT_REFUND): one menu item per refundable loot ledger record, "<item name> -> 40 tokens". Needs the core G22-G24.
-- The Holiday Cache (92010): item_scripts 92010 -- one CREATE_ITEM, datalong3 7 (reference roll + ledger + AddItem), datalong4 92010 (consume the used egg), dataint 6471 ("Try again!").
-- reference_loot_template 9201000: the pool's 56 items in one group, chance = weight / 4554 * 100, the last (92019) 0 = the
-- remainder. Weights are 10000 / price (shop_items, else the C++'s hardcoded price), the first item +1; frozen here (D2).
-- Open differences, none accepted (A25, spec section 6): D1 the SEA pool (NiHao) is not carried; D2 weights frozen at generation;
-- D3 odds to float precision; D4 the roll runs on the next map script pass, one tick after the use.

UPDATE `creature_template` SET `gossip_menu_id` = 6015000 WHERE `entry` = 60150;

DELETE FROM `item_scripts` WHERE `id` IN (92010);
INSERT INTO `item_scripts`
(`id`, `delay`, `priority`, `command`, `datalong`, `datalong2`, `datalong3`, `datalong4`, `target_param1`, `target_param2`, `target_type`, `data_flags`, `dataint`, `dataint2`, `dataint3`, `dataint4`, `x`, `y`, `z`, `o`, `condition_id`, `comments`)
VALUES
(92010, 0, 0, 17, 9201000, 1, 7, 92010, 0, 0, 0, 0, 6471, 0, 0, 0, 0, 0, 0, 0, 0, 'Holiday Cache - one item rolled from reference loot 9201000, stored with AddItem, the ledger written, the used egg consumed; "Try again!" and the egg kept when it cannot be stored (trt B297)');

DELETE FROM `gossip_menu` WHERE `entry` = 6015000 AND `text_id` = 64000;
INSERT INTO `gossip_menu`
(`entry`, `text_id`, `script_id`, `condition_id`)
VALUES
(6015000, 64000, 0, 0);

DELETE FROM `gossip_menu_option` WHERE `menu_id` = 6015000 AND `id` = 0;
INSERT INTO `gossip_menu_option`
(`menu_id`, `id`, `option_icon`, `option_text`, `option_broadcast_text`, `option_id`, `npc_option_npcflag`, `action_menu_id`, `action_poi_id`, `action_script_id`, `box_coded`, `box_money`, `box_text`, `box_broadcast_text`, `condition_id`)
VALUES
(6015000, 0, 6, ' -> 40 tokens', 0, 19, 1, 0, 0, 0, 0, 0, NULL, 0, 0);

DELETE FROM `reference_loot_template` WHERE `entry` = 9201000 AND `item` = 12303;
INSERT INTO `reference_loot_template`
(`entry`, `item`, `ChanceOrQuestChance`, `groupid`, `mincountOrRef`, `maxcount`, `condition_id`)
VALUES
(9201000, 12303, 2.2178305, 1, 1, 1, 0);

DELETE FROM `reference_loot_template` WHERE `entry` = 9201000 AND `item` = 13582;
INSERT INTO `reference_loot_template`
(`entry`, `item`, `ChanceOrQuestChance`, `groupid`, `mincountOrRef`, `maxcount`, `condition_id`)
VALUES
(9201000, 13582, 2.1958718, 1, 1, 1, 0);

DELETE FROM `reference_loot_template` WHERE `entry` = 9201000 AND `item` = 13584;
INSERT INTO `reference_loot_template`
(`entry`, `item`, `ChanceOrQuestChance`, `groupid`, `mincountOrRef`, `maxcount`, `condition_id`)
VALUES
(9201000, 13584, 5.4896794, 1, 1, 1, 0);

DELETE FROM `reference_loot_template` WHERE `entry` = 9201000 AND `item` = 18768;
INSERT INTO `reference_loot_template`
(`entry`, `item`, `ChanceOrQuestChance`, `groupid`, `mincountOrRef`, `maxcount`, `condition_id`)
VALUES
(9201000, 18768, 1.6688625, 1, 1, 1, 0);

DELETE FROM `reference_loot_template` WHERE `entry` = 9201000 AND `item` = 23193;
INSERT INTO `reference_loot_template`
(`entry`, `item`, `ChanceOrQuestChance`, `groupid`, `mincountOrRef`, `maxcount`, `condition_id`)
VALUES
(9201000, 23193, 1.4492754, 1, 1, 1, 0);

DELETE FROM `reference_loot_template` WHERE `entry` = 9201000 AND `item` = 23705;
INSERT INTO `reference_loot_template`
(`entry`, `item`, `ChanceOrQuestChance`, `groupid`, `mincountOrRef`, `maxcount`, `condition_id`)
VALUES
(9201000, 23705, 2.1958718, 1, 1, 1, 0);

DELETE FROM `reference_loot_template` WHERE `entry` = 9201000 AND `item` = 50003;
INSERT INTO `reference_loot_template`
(`entry`, `item`, `ChanceOrQuestChance`, `groupid`, `mincountOrRef`, `maxcount`, `condition_id`)
VALUES
(9201000, 50003, 2.1958718, 1, 1, 1, 0);

DELETE FROM `reference_loot_template` WHERE `entry` = 9201000 AND `item` = 50004;
INSERT INTO `reference_loot_template`
(`entry`, `item`, `ChanceOrQuestChance`, `groupid`, `mincountOrRef`, `maxcount`, `condition_id`)
VALUES
(9201000, 50004, 1.4492754, 1, 1, 1, 0);

DELETE FROM `reference_loot_template` WHERE `entry` = 9201000 AND `item` = 50005;
INSERT INTO `reference_loot_template`
(`entry`, `item`, `ChanceOrQuestChance`, `groupid`, `mincountOrRef`, `maxcount`, `condition_id`)
VALUES
(9201000, 50005, 2.1958718, 1, 1, 1, 0);

DELETE FROM `reference_loot_template` WHERE `entry` = 9201000 AND `item` = 50007;
INSERT INTO `reference_loot_template`
(`entry`, `item`, `ChanceOrQuestChance`, `groupid`, `mincountOrRef`, `maxcount`, `condition_id`)
VALUES
(9201000, 50007, 1.7566974, 1, 1, 1, 0);

DELETE FROM `reference_loot_template` WHERE `entry` = 9201000 AND `item` = 50009;
INSERT INTO `reference_loot_template`
(`entry`, `item`, `ChanceOrQuestChance`, `groupid`, `mincountOrRef`, `maxcount`, `condition_id`)
VALUES
(9201000, 50009, 2.1958718, 1, 1, 1, 0);

DELETE FROM `reference_loot_template` WHERE `entry` = 9201000 AND `item` = 50011;
INSERT INTO `reference_loot_template`
(`entry`, `item`, `ChanceOrQuestChance`, `groupid`, `mincountOrRef`, `maxcount`, `condition_id`)
VALUES
(9201000, 50011, 2.1958718, 1, 1, 1, 0);

DELETE FROM `reference_loot_template` WHERE `entry` = 9201000 AND `item` = 50081;
INSERT INTO `reference_loot_template`
(`entry`, `item`, `ChanceOrQuestChance`, `groupid`, `mincountOrRef`, `maxcount`, `condition_id`)
VALUES
(9201000, 50081, 2.1958718, 1, 1, 1, 0);

DELETE FROM `reference_loot_template` WHERE `entry` = 9201000 AND `item` = 50399;
INSERT INTO `reference_loot_template`
(`entry`, `item`, `ChanceOrQuestChance`, `groupid`, `mincountOrRef`, `maxcount`, `condition_id`)
VALUES
(9201000, 50399, 2.1958718, 1, 1, 1, 0);

DELETE FROM `reference_loot_template` WHERE `entry` = 9201000 AND `item` = 50400;
INSERT INTO `reference_loot_template`
(`entry`, `item`, `ChanceOrQuestChance`, `groupid`, `mincountOrRef`, `maxcount`, `condition_id`)
VALUES
(9201000, 50400, 2.1958718, 1, 1, 1, 0);

DELETE FROM `reference_loot_template` WHERE `entry` = 9201000 AND `item` = 50407;
INSERT INTO `reference_loot_template`
(`entry`, `item`, `ChanceOrQuestChance`, `groupid`, `mincountOrRef`, `maxcount`, `condition_id`)
VALUES
(9201000, 50407, 2.1958718, 1, 1, 1, 0);

DELETE FROM `reference_loot_template` WHERE `entry` = 9201000 AND `item` = 50602;
INSERT INTO `reference_loot_template`
(`entry`, `item`, `ChanceOrQuestChance`, `groupid`, `mincountOrRef`, `maxcount`, `condition_id`)
VALUES
(9201000, 50602, 2.1958718, 1, 1, 1, 0);

DELETE FROM `reference_loot_template` WHERE `entry` = 9201000 AND `item` = 51421;
INSERT INTO `reference_loot_template`
(`entry`, `item`, `ChanceOrQuestChance`, `groupid`, `mincountOrRef`, `maxcount`, `condition_id`)
VALUES
(9201000, 51421, 1.7566974, 1, 1, 1, 0);

DELETE FROM `reference_loot_template` WHERE `entry` = 9201000 AND `item` = 51700;
INSERT INTO `reference_loot_template`
(`entry`, `item`, `ChanceOrQuestChance`, `groupid`, `mincountOrRef`, `maxcount`, `condition_id`)
VALUES
(9201000, 51700, 1.4492754, 1, 1, 1, 0);

DELETE FROM `reference_loot_template` WHERE `entry` = 9201000 AND `item` = 51715;
INSERT INTO `reference_loot_template`
(`entry`, `item`, `ChanceOrQuestChance`, `groupid`, `mincountOrRef`, `maxcount`, `condition_id`)
VALUES
(9201000, 51715, 2.1958718, 1, 1, 1, 0);

DELETE FROM `reference_loot_template` WHERE `entry` = 9201000 AND `item` = 51891;
INSERT INTO `reference_loot_template`
(`entry`, `item`, `ChanceOrQuestChance`, `groupid`, `mincountOrRef`, `maxcount`, `condition_id`)
VALUES
(9201000, 51891, 1.4492754, 1, 1, 1, 0);

DELETE FROM `reference_loot_template` WHERE `entry` = 9201000 AND `item` = 60982;
INSERT INTO `reference_loot_template`
(`entry`, `item`, `ChanceOrQuestChance`, `groupid`, `mincountOrRef`, `maxcount`, `condition_id`)
VALUES
(9201000, 60982, 0.7246377, 1, 1, 1, 0);

DELETE FROM `reference_loot_template` WHERE `entry` = 9201000 AND `item` = 69001;
INSERT INTO `reference_loot_template`
(`entry`, `item`, `ChanceOrQuestChance`, `groupid`, `mincountOrRef`, `maxcount`, `condition_id`)
VALUES
(9201000, 69001, 2.1958718, 1, 1, 1, 0);

DELETE FROM `reference_loot_template` WHERE `entry` = 9201000 AND `item` = 69002;
INSERT INTO `reference_loot_template`
(`entry`, `item`, `ChanceOrQuestChance`, `groupid`, `mincountOrRef`, `maxcount`, `condition_id`)
VALUES
(9201000, 69002, 2.1958718, 1, 1, 1, 0);

DELETE FROM `reference_loot_template` WHERE `entry` = 9201000 AND `item` = 69004;
INSERT INTO `reference_loot_template`
(`entry`, `item`, `ChanceOrQuestChance`, `groupid`, `mincountOrRef`, `maxcount`, `condition_id`)
VALUES
(9201000, 69004, 2.1958718, 1, 1, 1, 0);

DELETE FROM `reference_loot_template` WHERE `entry` = 9201000 AND `item` = 69006;
INSERT INTO `reference_loot_template`
(`entry`, `item`, `ChanceOrQuestChance`, `groupid`, `mincountOrRef`, `maxcount`, `condition_id`)
VALUES
(9201000, 69006, 2.1958718, 1, 1, 1, 0);

DELETE FROM `reference_loot_template` WHERE `entry` = 9201000 AND `item` = 80430;
INSERT INTO `reference_loot_template`
(`entry`, `item`, `ChanceOrQuestChance`, `groupid`, `mincountOrRef`, `maxcount`, `condition_id`)
VALUES
(9201000, 80430, 0.1097936, 1, 1, 1, 0);

DELETE FROM `reference_loot_template` WHERE `entry` = 9201000 AND `item` = 80449;
INSERT INTO `reference_loot_template`
(`entry`, `item`, `ChanceOrQuestChance`, `groupid`, `mincountOrRef`, `maxcount`, `condition_id`)
VALUES
(9201000, 80449, 1.4492754, 1, 1, 1, 0);

DELETE FROM `reference_loot_template` WHERE `entry` = 9201000 AND `item` = 81081;
INSERT INTO `reference_loot_template`
(`entry`, `item`, `ChanceOrQuestChance`, `groupid`, `mincountOrRef`, `maxcount`, `condition_id`)
VALUES
(9201000, 81081, 2.1958718, 1, 1, 1, 0);

DELETE FROM `reference_loot_template` WHERE `entry` = 9201000 AND `item` = 81082;
INSERT INTO `reference_loot_template`
(`entry`, `item`, `ChanceOrQuestChance`, `groupid`, `mincountOrRef`, `maxcount`, `condition_id`)
VALUES
(9201000, 81082, 2.1958718, 1, 1, 1, 0);

DELETE FROM `reference_loot_template` WHERE `entry` = 9201000 AND `item` = 81085;
INSERT INTO `reference_loot_template`
(`entry`, `item`, `ChanceOrQuestChance`, `groupid`, `mincountOrRef`, `maxcount`, `condition_id`)
VALUES
(9201000, 81085, 2.1958718, 1, 1, 1, 0);

DELETE FROM `reference_loot_template` WHERE `entry` = 9201000 AND `item` = 81091;
INSERT INTO `reference_loot_template`
(`entry`, `item`, `ChanceOrQuestChance`, `groupid`, `mincountOrRef`, `maxcount`, `condition_id`)
VALUES
(9201000, 81091, 0.8783487, 1, 1, 1, 0);

DELETE FROM `reference_loot_template` WHERE `entry` = 9201000 AND `item` = 81102;
INSERT INTO `reference_loot_template`
(`entry`, `item`, `ChanceOrQuestChance`, `groupid`, `mincountOrRef`, `maxcount`, `condition_id`)
VALUES
(9201000, 81102, 1.4492754, 1, 1, 1, 0);

DELETE FROM `reference_loot_template` WHERE `entry` = 9201000 AND `item` = 81152;
INSERT INTO `reference_loot_template`
(`entry`, `item`, `ChanceOrQuestChance`, `groupid`, `mincountOrRef`, `maxcount`, `condition_id`)
VALUES
(9201000, 81152, 2.1958718, 1, 1, 1, 0);

DELETE FROM `reference_loot_template` WHERE `entry` = 9201000 AND `item` = 81153;
INSERT INTO `reference_loot_template`
(`entry`, `item`, `ChanceOrQuestChance`, `groupid`, `mincountOrRef`, `maxcount`, `condition_id`)
VALUES
(9201000, 81153, 1.0979359, 1, 1, 1, 0);

DELETE FROM `reference_loot_template` WHERE `entry` = 9201000 AND `item` = 81155;
INSERT INTO `reference_loot_template`
(`entry`, `item`, `ChanceOrQuestChance`, `groupid`, `mincountOrRef`, `maxcount`, `condition_id`)
VALUES
(9201000, 81155, 1.0979359, 1, 1, 1, 0);

DELETE FROM `reference_loot_template` WHERE `entry` = 9201000 AND `item` = 81158;
INSERT INTO `reference_loot_template`
(`entry`, `item`, `ChanceOrQuestChance`, `groupid`, `mincountOrRef`, `maxcount`, `condition_id`)
VALUES
(9201000, 81158, 1.0979359, 1, 1, 1, 0);

DELETE FROM `reference_loot_template` WHERE `entry` = 9201000 AND `item` = 81207;
INSERT INTO `reference_loot_template`
(`entry`, `item`, `ChanceOrQuestChance`, `groupid`, `mincountOrRef`, `maxcount`, `condition_id`)
VALUES
(9201000, 81207, 2.9205094, 1, 1, 1, 0);

DELETE FROM `reference_loot_template` WHERE `entry` = 9201000 AND `item` = 81231;
INSERT INTO `reference_loot_template`
(`entry`, `item`, `ChanceOrQuestChance`, `groupid`, `mincountOrRef`, `maxcount`, `condition_id`)
VALUES
(9201000, 81231, 2.1958718, 1, 1, 1, 0);

DELETE FROM `reference_loot_template` WHERE `entry` = 9201000 AND `item` = 81232;
INSERT INTO `reference_loot_template`
(`entry`, `item`, `ChanceOrQuestChance`, `groupid`, `mincountOrRef`, `maxcount`, `condition_id`)
VALUES
(9201000, 81232, 2.7448397, 1, 1, 1, 0);

DELETE FROM `reference_loot_template` WHERE `entry` = 9201000 AND `item` = 81234;
INSERT INTO `reference_loot_template`
(`entry`, `item`, `ChanceOrQuestChance`, `groupid`, `mincountOrRef`, `maxcount`, `condition_id`)
VALUES
(9201000, 81234, 2.1958718, 1, 1, 1, 0);

DELETE FROM `reference_loot_template` WHERE `entry` = 9201000 AND `item` = 81235;
INSERT INTO `reference_loot_template`
(`entry`, `item`, `ChanceOrQuestChance`, `groupid`, `mincountOrRef`, `maxcount`, `condition_id`)
VALUES
(9201000, 81235, 1.4492754, 1, 1, 1, 0);

DELETE FROM `reference_loot_template` WHERE `entry` = 9201000 AND `item` = 81236;
INSERT INTO `reference_loot_template`
(`entry`, `item`, `ChanceOrQuestChance`, `groupid`, `mincountOrRef`, `maxcount`, `condition_id`)
VALUES
(9201000, 81236, 2.1958718, 1, 1, 1, 0);

DELETE FROM `reference_loot_template` WHERE `entry` = 9201000 AND `item` = 81258;
INSERT INTO `reference_loot_template`
(`entry`, `item`, `ChanceOrQuestChance`, `groupid`, `mincountOrRef`, `maxcount`, `condition_id`)
VALUES
(9201000, 81258, 2.1958718, 1, 1, 1, 0);

DELETE FROM `reference_loot_template` WHERE `entry` = 9201000 AND `item` = 83150;
INSERT INTO `reference_loot_template`
(`entry`, `item`, `ChanceOrQuestChance`, `groupid`, `mincountOrRef`, `maxcount`, `condition_id`)
VALUES
(9201000, 83150, 1.2077295, 1, 1, 1, 0);

DELETE FROM `reference_loot_template` WHERE `entry` = 9201000 AND `item` = 83300;
INSERT INTO `reference_loot_template`
(`entry`, `item`, `ChanceOrQuestChance`, `groupid`, `mincountOrRef`, `maxcount`, `condition_id`)
VALUES
(9201000, 83300, 1.4492754, 1, 1, 1, 0);

DELETE FROM `reference_loot_template` WHERE `entry` = 9201000 AND `item` = 83301;
INSERT INTO `reference_loot_template`
(`entry`, `item`, `ChanceOrQuestChance`, `groupid`, `mincountOrRef`, `maxcount`, `condition_id`)
VALUES
(9201000, 83301, 1.4492754, 1, 1, 1, 0);

DELETE FROM `reference_loot_template` WHERE `entry` = 9201000 AND `item` = 83302;
INSERT INTO `reference_loot_template`
(`entry`, `item`, `ChanceOrQuestChance`, `groupid`, `mincountOrRef`, `maxcount`, `condition_id`)
VALUES
(9201000, 83302, 1.4492754, 1, 1, 1, 0);

DELETE FROM `reference_loot_template` WHERE `entry` = 9201000 AND `item` = 92011;
INSERT INTO `reference_loot_template`
(`entry`, `item`, `ChanceOrQuestChance`, `groupid`, `mincountOrRef`, `maxcount`, `condition_id`)
VALUES
(9201000, 92011, 0.8783487, 1, 1, 1, 0);

DELETE FROM `reference_loot_template` WHERE `entry` = 9201000 AND `item` = 92012;
INSERT INTO `reference_loot_template`
(`entry`, `item`, `ChanceOrQuestChance`, `groupid`, `mincountOrRef`, `maxcount`, `condition_id`)
VALUES
(9201000, 92012, 0.8783487, 1, 1, 1, 0);

DELETE FROM `reference_loot_template` WHERE `entry` = 9201000 AND `item` = 92013;
INSERT INTO `reference_loot_template`
(`entry`, `item`, `ChanceOrQuestChance`, `groupid`, `mincountOrRef`, `maxcount`, `condition_id`)
VALUES
(9201000, 92013, 0.8783487, 1, 1, 1, 0);

DELETE FROM `reference_loot_template` WHERE `entry` = 9201000 AND `item` = 92014;
INSERT INTO `reference_loot_template`
(`entry`, `item`, `ChanceOrQuestChance`, `groupid`, `mincountOrRef`, `maxcount`, `condition_id`)
VALUES
(9201000, 92014, 0.8783487, 1, 1, 1, 0);

DELETE FROM `reference_loot_template` WHERE `entry` = 9201000 AND `item` = 92016;
INSERT INTO `reference_loot_template`
(`entry`, `item`, `ChanceOrQuestChance`, `groupid`, `mincountOrRef`, `maxcount`, `condition_id`)
VALUES
(9201000, 92016, 2.1958718, 1, 1, 1, 0);

DELETE FROM `reference_loot_template` WHERE `entry` = 9201000 AND `item` = 92017;
INSERT INTO `reference_loot_template`
(`entry`, `item`, `ChanceOrQuestChance`, `groupid`, `mincountOrRef`, `maxcount`, `condition_id`)
VALUES
(9201000, 92017, 0.7246377, 1, 1, 1, 0);

DELETE FROM `reference_loot_template` WHERE `entry` = 9201000 AND `item` = 92018;
INSERT INTO `reference_loot_template`
(`entry`, `item`, `ChanceOrQuestChance`, `groupid`, `mincountOrRef`, `maxcount`, `condition_id`)
VALUES
(9201000, 92018, 0.7246377, 1, 1, 1, 0);

DELETE FROM `reference_loot_template` WHERE `entry` = 9201000 AND `item` = 92019;
INSERT INTO `reference_loot_template`
(`entry`, `item`, `ChanceOrQuestChance`, `groupid`, `mincountOrRef`, `maxcount`, `condition_id`)
VALUES
(9201000, 92019, 0, 1, 1, 1, 0);

