DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20270101161200');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20270101161200');
-- Add your query below.

-- turtle-dump: on top
-- Block Mastery (Lionheart Battleplate): a modifier without a class never reached Holy Shield.
UPDATE `spell_template` SET `spellFamilyName`=10 WHERE `entry`=51836;

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
