DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20270101145000');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20270101145000');
-- Add your query below.

-- turtle-dump: on top
-- Shaman: Molten Blast (class bit 49) belongs to the talents that name Fire, Frost and Nature spells.
-- Convection, Concussion, Call of Flame, Elemental Fury and both Clearcasting effects:
UPDATE `spell_template` SET `effectItemType1` = `effectItemType1` | 562949953421312 WHERE `entry` IN (16039, 16109, 16110, 16111, 16112, 16035, 16105, 16106, 16107, 16108, 16038, 16160, 16161, 56556, 56557, 45542, 46761);
-- Elemental Mastery, the mana cost:
UPDATE `spell_template` SET `effectItemType2` = `effectItemType2` | 562949953421312 WHERE `entry` = 16166;

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
