DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20270101161400');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20270101161400');
-- Add your query below.

-- turtle-dump: on top
-- Mortal Shots counts for Steady Shot too.
UPDATE `spell_template` SET `effectItemType1` = `effectItemType1` | 0x1000000000 WHERE `entry` IN (19485, 19487, 19488, 19489, 19490);

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
