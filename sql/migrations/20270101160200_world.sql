DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20270101160200');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20270101160200');
-- Add your query below.

-- turtle-dump: on top
-- Improved Siphon Life (Nemesis, 52628): the 25% are entered for direct damage, which never reaches the ticks
UPDATE `spell_template` SET `effectMiscValue2`=22 WHERE `entry`=52628;

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
