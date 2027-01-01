DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20270101051835');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20270101051835');
-- Add your query below.

-- turtle-dump: on top
-- The Moonhoof Celebration (42085) asks the player to watch the ceremony. It has no objective and lacked the mark for a
-- quest that an event completes (2), so it was complete as soon as it was accepted.
UPDATE `quest_template` SET `SpecialFlags` = `SpecialFlags` | 2 WHERE `entry` = 42085;

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
