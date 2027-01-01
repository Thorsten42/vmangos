DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20270101152000');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20270101152000');
-- Add your query below.

-- turtle-dump: on top
-- Shaman: the 8% that Bloodlust gives the party apply to casting and ranged speed too; the base die of both effects was 0.
UPDATE `spell_template` SET `effectBaseDice2` = 1, `effectBaseDice3` = 1 WHERE `entry` = 51394 AND `effectBaseDice2` = 0;

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
