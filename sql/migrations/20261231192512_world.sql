DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20261231192512');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20261231192512');
-- Add your query below.

-- turtle-dump: on top
-- Set and item bonuses that did not do what their tooltips say.

-- Bonuses that named no spell.
UPDATE `spell_template` SET `effectItemType1` = 549755813888 WHERE `entry` = 52326 AND `effectItemType1` = 0;    -- Owlkin Frenzy
UPDATE `spell_template` SET `effectItemType1` = 8796093022208 WHERE `entry` = 52364 AND `effectItemType1` = 0;   -- bear forms
UPDATE `spell_template` SET `script_name` = 'spell_druid_set_bonus_value' WHERE `entry` IN (45735, 51428, 51429, 1178, 9635) AND `script_name` = '';
UPDATE `spell_template` SET `effectItemType1` = 17179869184 WHERE `entry` = 52603 AND `effectItemType1` = 0;     -- Quick Shots, Quick Strikes
UPDATE `spell_template` SET `effectItemType1` = 309237645312, `effectItemType2` = 309237645312 WHERE `entry` = 52402 AND `effectItemType1` = 0; -- Lacerate, Piercing Shots

-- Energized Shield: Lightning Shield, Earth Shield and Water Shield, not Reincarnation.
UPDATE `spell_template` SET `effectItemType1` = 281474976711680, `effect2` = 6, `effectDieSides2` = 1, `effectBaseDice2` = 1, `effectBasePoints2` = 24,
    `effectImplicitTargetA2` = 1, `effectApplyAuraName2` = 108, `effectMiscValue2` = 30, `effectItemType2` = 274877906944 WHERE `entry` = 24499;

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
