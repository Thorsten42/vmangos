DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20270101160700');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20270101160700');
-- Add your query below.

-- turtle-dump: on top
-- Libram of the Faithful: also when enemies stand in the Consecration.
UPDATE `spell_proc_event` SET `procEx` = 524288 WHERE `entry` = 45863 AND `procEx` = 0;

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
