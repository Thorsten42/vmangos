DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20270101164000');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20270101164000');
-- Add your query below.

-- turtle-dump: on top
-- Totem of the Calming River (47357): the 8 mana every 5 seconds come from the script, not on top of every globe
UPDATE `spell_template` SET `effectItemType1`=0 WHERE `entry`=47357;

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
