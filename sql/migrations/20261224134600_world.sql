DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20261224134600');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20261224134600');
-- Add your query below.


-- turtle-dump: on top
-- TortoiseWoW's world was saved with the Lunar Festival (7) and Love is in the
-- Air (8) switched off by hand. Both come every year, on VMaNGOS as on the
-- original (quest 41274, Testaments Of True Love, belongs to event 8).
UPDATE `game_event` SET `disabled` = 0 WHERE `entry` IN (7, 8);

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
