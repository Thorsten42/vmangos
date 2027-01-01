DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20270101090000');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20270101090000');
-- Add your query below.

-- turtle-dump: on top
-- Elisandra Spellbinder, the Shen'dralar's quartermaster, stood only on a test map (451) instead of Dire Maul's library.
-- The direction is a guess: back to the wall.
UPDATE `creature` SET `map` = 429, `position_x` = 152.2, `position_y` = 589.6, `position_z` = -48.47, `orientation` = 1.57 WHERE `guid` = 2583554 AND `id` = 80945;
-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
