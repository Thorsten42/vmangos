DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20270101100000');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20270101100000');
-- Add your query below.

-- turtle-dump: on top
-- Schematic: Unstable Mining Dynamite (51269) had the chance of a quest item (-60), but no quest asks for it, so the
-- Venture Co. never dropped it. 2% is what Capybara Paradise's database shows for six of its creatures (61670-61674, 61795).
UPDATE `creature_loot_template` SET `ChanceOrQuestChance` = 2 WHERE `item` = 51269 AND `entry` IN (61670, 61671, 61795, 2000271) AND `ChanceOrQuestChance` = -60;
-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
