DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20270101154400');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20270101154400');
-- Add your query below.

-- turtle-dump: on top
-- Shadow Weaving: stacks on the priest (58136) decide how many the enemy has (15258).
UPDATE `spell_template` SET `effectApplyAuraName1`=42, `effectTriggerSpell1`=58136, `script_name`='spell_priest_shadow_weaving' WHERE `entry` IN (15257, 15331, 15332, 15333, 15334);

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
