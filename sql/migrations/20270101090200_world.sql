DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20270101090200');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20270101090200');
-- Add your query below.

-- turtle-dump: on top
-- More Silk for the Wounded: Hara'ne (62993) asks for it, the Elder Sage (62923) only takes the silk.
UPDATE `creature_questrelation` SET `id` = 62993 WHERE `id` = 62923 AND `quest` = 41919;
-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
