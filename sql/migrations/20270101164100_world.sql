DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20270101164100');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20270101164100');
-- Add your query below.

-- turtle-dump: on top
-- Earthquake's splash and aftershock: critical when the strike was. The script decides that, so the "cannot be critical" flag goes
UPDATE `spell_template` SET `script_name`='spell_shaman_earthquake' WHERE `entry`=51489;
UPDATE `spell_template` SET `attributesEx2`=`attributesEx2` & ~0x20000000 WHERE `entry` IN (51489, 52878);

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
