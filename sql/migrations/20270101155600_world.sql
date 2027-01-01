DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20270101155600');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20270101155600');
-- Add your query below.

-- turtle-dump: on top
-- Resilient Shadows: Siphon Life too.
UPDATE `spell_template` SET `effectItemType1`=`effectItemType1` | 0x100000000 WHERE `entry` IN (52547, 52548, 52549);

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
