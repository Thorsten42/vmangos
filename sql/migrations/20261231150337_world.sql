DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20261231150337');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20261231150337');
-- Add your query below.

-- turtle-dump: on top
-- Set and item bonuses reach the spells their texts name, and no others.
-- Set bonuses.
UPDATE `spell_template` SET `effectItemType1` = 77309546498 WHERE `entry` = 28751 AND `effectItemType1` = 135168;
UPDATE `spell_template` SET `effectItemType1` = 549789368326 WHERE `entry` = 28815 AND `effectItemType1` = 33554438;
UPDATE `spell_template` SET `effectItemType2` = 4295033862 WHERE `entry` = 28746 AND `effectItemType2` = 66566;
UPDATE `spell_template` SET `effectItemType1` = 8589934592 WHERE `entry` = 51789 AND `effectItemType1` = 10737418240;
UPDATE `spell_template` SET `effectItemType2` = 8589934592 WHERE `entry` = 52940 AND `effectItemType2` = 10737418240;
UPDATE `spell_template` SET `effectItemType1` = 8589934592 WHERE `entry` = 52605 AND `effectItemType1` = 10737418240;
UPDATE `spell_template` SET `effectItemType2` = 8589934592 WHERE `entry` = 52605 AND `effectItemType2` = 10737418240;
UPDATE `spell_template` SET `effectItemType3` = 8589934592 WHERE `entry` = 52605 AND `effectItemType3` = 10737418240;
UPDATE `spell_template` SET `effectItemType1` = 12904038400 WHERE `entry` = 24544 AND `effectItemType1` = 13961003008;
UPDATE `spell_template` SET `effectItemType2` = 12887261184 WHERE `entry` = 24544 AND `effectItemType2` = 13961003008;

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
