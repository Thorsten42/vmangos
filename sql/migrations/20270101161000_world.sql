DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20270101161000');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20270101161000');
-- Add your query below.

-- turtle-dump: on top
-- Predator's Armor, 5 pieces: Serpent Sting's ticks come a fifth faster too. The effect was there but switched off.
UPDATE `spell_template` SET `effect2` = 6 WHERE `entry` = 24467 AND `effect2` = 0;

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
