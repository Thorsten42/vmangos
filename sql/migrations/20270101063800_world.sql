DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20270101063800');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20270101063800');
-- Add your query below.

-- turtle-dump: on top
-- Frostmane Hollow: five of the dungeon's items had no source. The original's creatures always drop them, next to the
-- item out of three they have here.
UPDATE `creature_template` SET `loot_id` = 63132 WHERE `entry` = 63132 AND `loot_id` = 0;
INSERT INTO `creature_loot_template` (`entry`, `item`, `ChanceOrQuestChance`, `groupid`, `mincountOrRef`, `maxcount`, `condition_id`, `patch_min`, `patch_max`) VALUES
(63129, 33972, 100, 0, 1, 1, 0, 0, 10), -- Kan'za the Seer: Kan'za's Skinner
(63130, 33973, 100, 0, 1, 1, 0, 0, 10), -- Hailar the Frigid: Frostbound Breastplate
(63130, 33974, 100, 0, 1, 1, 0, 0, 10), -- Hailar the Frigid: Frost-Tipped Pike
(63131, 33971, 100, 0, 1, 1, 0, 0, 10), -- Battlemaster Ubukaz: Berserker's Tomahawk
(63132, 33970, 100, 0, 1, 1, 0, 0, 10), -- Handler Oboka: Frostmane's Fury
(63133, 33970, 100, 0, 1, 1, 0, 0, 10); -- Tan'sha the Sleek: Frostmane's Fury
-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
