DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20270101162200');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20270101162200');
-- Add your query below.

-- turtle-dump: on top
-- Honor Among Thieves: 1.5 seconds between two of them, not 2.
UPDATE `spell_proc_event` SET `Cooldown` = 1500 WHERE `entry` = 52512;

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
