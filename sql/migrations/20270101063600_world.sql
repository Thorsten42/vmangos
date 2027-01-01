DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20270101063600');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20270101063600');
-- Add your query below.

-- turtle-dump: on top
-- Blackrock Pyremaster (62555) had a loot table of level 60 enemies. The original gives the same drops as the other
-- Blackrock orcs of Northwind (table 2000310): Blackrock Coffer Key and the two reports for The Messenger Of Northwind.
UPDATE `creature_template` SET `loot_id` = 2000310 WHERE `entry` = 62555;
DELETE FROM `creature_loot_template` WHERE `entry` = 62555;
-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
