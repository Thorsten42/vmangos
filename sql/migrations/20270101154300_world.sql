DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20270101154300');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20270101154300');
-- Add your query below.

-- turtle-dump: on top
-- Primal Ferocity: the collected stacks end with the set bonus.
UPDATE `spell_template` SET `script_name`='spell_druid_primal_ferocity' WHERE `entry`=52372;

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
