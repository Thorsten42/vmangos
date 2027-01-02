DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20270101162400');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20270101162400');
-- Add your query below.

-- turtle-dump: on top
-- Vigor: the chance belongs to each rank, 50% and 100%. Rank 2 took rank 1's 50% from its trigger row.
UPDATE `spell_proc_event` SET `CustomChance` = 0 WHERE `entry` = 14983;
UPDATE `spell_mod` SET `procChance` = 50 WHERE `Id` = 14983;
UPDATE `spell_mod` SET `procChance` = 100 WHERE `Id` = 52527;

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
