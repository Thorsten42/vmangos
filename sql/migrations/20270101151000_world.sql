DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20270101151000');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20270101151000');
-- Add your query below.

-- turtle-dump: on top
-- Shaman: Ancestral Swiftness makes Earthquake (class bit 50) instant, a Nature spell with a cast time of 2.5 s.
UPDATE `spell_template` SET `effectItemType1` = `effectItemType1` | 1125899906842624 WHERE `entry` = 16188;

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
