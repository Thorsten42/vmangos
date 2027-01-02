DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20270101164800');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20270101164800');
-- Add your query below.

-- turtle-dump: on top
-- Mirror Magic (52596): a tenth or a fifth of the hit again
UPDATE `spell_template` SET `script_name`='spell_mage_mirror_magic' WHERE `entry`=52596;

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
