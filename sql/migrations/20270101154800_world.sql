DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20270101154800');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20270101154800');
-- Add your query below.

-- turtle-dump: on top
-- Ancestral Swiftness: 25% less damage for the spells it makes instant (Lightning Bolt, Chain Lightning, Earthquake), not for every Nature spell.
UPDATE `spell_template` SET `effectApplyAuraName2`=108, `effectMiscValue2`=0, `effectItemType2`=0x4000000000003 WHERE `entry`=16188;

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
