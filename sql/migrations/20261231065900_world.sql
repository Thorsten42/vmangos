DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20261231065900');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20261231065900');
-- Add your query below.

-- turtle-dump: on top
-- Three service characters of 1.18.1: a stable master in Powder Town (Stonetalon Mountains), an innkeeper in Moonglade
-- and a vendor of cooking recipes in Durotar.
INSERT INTO `creature_template` (`entry`, `name`, `subname`, `level_min`, `level_max`, `faction`, `npc_flags`, `gossip_menu_id`, `display_id1`, `display_probability1`, `display_total_probability`, `type`, `unit_class`, `health_multiplier`, `damage_multiplier`, `armor_multiplier`, `base_attack_time`, `ranged_attack_time`, `ai_name`, `inhabit_type`, `equipment_id`, `vendor_id`, `static_flags1`, `unit_flags`, `flags_extra`) VALUES
(62099, 'Guzhek', 'Stable Master', 35, 35, 29, 8192, 0, 7170, 1, 1, 7, 1, 1.309, 1.22, 1.034, 2000, 2000, 'EventAI', 3, 0, 0, 138936390, 4608, 2),
(63178, 'Haldaan Dawnbranch', 'Innkeeper', 40, 40, 994, 135, 63178, 1711, 1, 1, 7, 1, 1.264, 1.174, 0.987, 2000, 2000, 'EventAI', 3, 63178, 0, 138936390, 4608, 2),
(63200, 'Zippel Greasefire', 'Recipe Vendor', 30, 30, 29, 4, 0, 7340, 1, 1, 7, 1, 1.154, 1.053, 1.034, 1500, 2000, 'EventAI', 3, 63200, 0, 138936390, 4608, 2);

INSERT INTO `creature_equip_template` (`entry`, `probability`, `item1`, `item2`, `item3`) VALUES
(63178, 1, 0, 13861, 0),
(63200, 1, 2718, 0, 0);

INSERT INTO `creature` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecsmin`, `spawntimesecsmax`, `wander_distance`, `movement_type`) VALUES
(2599217, 62099, 1, 1367.03, 1719.93, 143.66, 3.14, 300, 300, 0, 0),
(2599218, 63178, 1, 7886.3, -2510.2, 489.27, 1.62, 300, 300, 0, 0),
(2599219, 63200, 1, 926.37, -5004.4, 5.96, 0, 300, 300, 0, 0);

-- The innkeeper's menu, as the other innkeepers of the wilds have it.
INSERT INTO `gossip_menu` (`entry`, `text_id`) VALUES (63178, 820);
INSERT INTO `gossip_menu_option` (`menu_id`, `id`, `option_icon`, `option_text`, `option_broadcast_text`, `option_id`, `npc_option_npcflag`) VALUES
(63178, 0, 5, 'Make this inn my home.', 2822, 8, 128),
(63178, 1, 1, 'Let me browse your goods.', 8097, 3, 4);

INSERT INTO `npc_vendor` (`entry`, `slot`, `item`, `maxcount`, `incrtime`) VALUES
(63200, 0, 728, 0, 0),
(63200, 1, 2665, 0, 0),
(63200, 2, 3683, 0, 0),
(63200, 3, 3682, 0, 0),
(63200, 4, 3681, 0, 0),
(63200, 5, 3680, 0, 0),
(63200, 6, 3679, 0, 0),
(63200, 7, 3678, 0, 0),
(63200, 8, 2889, 0, 0),
(63200, 9, 2701, 0, 0),
(63200, 10, 2700, 0, 0),
(63200, 11, 2699, 0, 0),
(63200, 12, 2698, 0, 0),
(63200, 13, 2697, 0, 0),
(63200, 14, 2894, 0, 0);

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
