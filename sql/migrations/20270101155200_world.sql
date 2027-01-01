DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20270101155200');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20270101155200');
-- Add your query below.

-- turtle-dump: on top
-- Uncoiled Shadows and Spiritual Elevation: after critical strikes and heals only.
REPLACE INTO `spell_proc_event` (`entry`, `procEx`) VALUES (51797, 2), (52897, 2);

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
