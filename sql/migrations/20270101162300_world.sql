DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20270101162300');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20270101162300');
-- Add your query below.

-- turtle-dump: on top
-- Maddened Strikes: an extra attack after 7% of the hits, not after each one.
UPDATE `spell_template` SET `procChance` = 7 WHERE `entry` = 58122;

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
