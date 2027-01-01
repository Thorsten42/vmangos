DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20270101155500');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20270101155500');
-- Add your query below.

-- turtle-dump: on top
-- Rapid Deterioration: Siphon Life and Dark Harvest too.
UPDATE `spell_template` SET `effectItemType1`=`effectItemType1` | 0x4100000000, `effectItemType2`=`effectItemType2` | 0x4100000000 WHERE `entry` IN (52555, 52556);

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
