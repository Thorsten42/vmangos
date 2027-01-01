DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20270101154100');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20270101154100');
-- Add your query below.

-- turtle-dump: on top
-- Shaman: the class masks have no bit for the hits of Flametongue Weapon alone
-- (the totem's hits share theirs) nor for the Nature half of Lightning Strike.
UPDATE `spell_template` SET `spellFamilyFlags`=`spellFamilyFlags` | 0x40000000000000 WHERE `entry` IN (8026, 8028, 8029, 10445, 16343, 16344, 10444);
UPDATE `spell_template` SET `spellFamilyFlags`=`spellFamilyFlags` | 0x80000000000000 WHERE `entry` IN (51386, 52419, 52421);

-- Calming Winds: 25% less threat from weapon imbues and Lightning Strike as well.
UPDATE `spell_template` SET `effectItemType2`=`effectItemType2` | 0xC0000000000000 WHERE `entry` IN (51383, 51384, 51385);

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
