DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20270101161500');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20270101161500');
-- Add your query below.

-- turtle-dump: on top
-- Envenom and Shadow of Death are finishing moves for Relentless Strikes too.
UPDATE `spell_template` SET `effectItemType1` = `effectItemType1` | 0x5000000000 WHERE `entry` = 14179;

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
