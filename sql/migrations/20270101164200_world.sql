DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20270101164200');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20270101164200');
-- Add your query below.

-- turtle-dump: on top
-- Gift of the Gathering Storm (52701): a Purge that removes something gives the casting speed
UPDATE `spell_template` SET `script_name`='spell_shaman_purge' WHERE `entry` IN (370, 8012);

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
