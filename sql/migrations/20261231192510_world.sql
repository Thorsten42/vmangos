DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20261231192510');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20261231192510');
-- Add your query below.

-- turtle-dump: on top
-- Talents that did not do what their tooltips say.

-- Talents that triggered on everything instead of on what they name.
DELETE FROM `spell_proc_event` WHERE `entry` IN (45823, 51591, 51614, 45734);
INSERT INTO `spell_proc_event` (`entry`, `SchoolMask`, `SpellFamilyName`, `SpellFamilyMask0`, `SpellFamilyMask1`, `SpellFamilyMask2`, `procFlags`, `procEx`, `ppmRate`, `CustomChance`, `Cooldown`, `build_min`, `build_max`) VALUES
(45823, 0, 0, 0, 0, 0, 0, 64, 0, 0, 0, 0, 5875),         -- Reckoning: after a block
(51591, 0, 4, 8589934592, 0, 0, 0, 0, 0, 0, 0, 0, 5875),  -- Improved Intervene: Intervene
(51614, 0, 4, 8, 0, 0, 0, 0, 0, 0, 0, 0, 5875),           -- Improved Pummel: Pummel
(45734, 0, 0, 0, 0, 0, 0, 0, 0, 0, 20000, 0, 5875);       -- Owlkin Frenzy: once every 20 seconds

-- Nightfall: Dark Harvest too.
UPDATE `spell_template` SET `effectItemType1` = `effectItemType1` | 274877906944 WHERE `entry` IN (18094, 18095);

-- Precision (paladin): spell hit was one lower than melee hit on every rank.
UPDATE `spell_template` SET `effectBaseDice2` = 1 WHERE `entry` IN (20189, 20192, 20193) AND `effectBaseDice2` = 0;

-- Accelerated Arcana: the cooldowns of Arcane Surge and Arcane Rupture, and the caster's haste counts.
UPDATE `spell_template` SET `effectItemType1` = 12884901888 WHERE `entry` = 51979 AND `effectItemType1` = 0;
UPDATE `spell_template` SET `script_name` = 'spell_mage_accelerated_arcana' WHERE `entry` IN (51979, 51981);

-- Master Demonologist: the greater demons' bonus for the Infernal, as for the Doomguard.
DELETE FROM `spell_pet_auras` WHERE `pet` = 89 AND `spell` IN (23785, 23822, 23823, 23824, 23825);
INSERT INTO `spell_pet_auras` (`spell`, `pet`, `aura`) VALUES
(23785, 89, 51725), (23822, 89, 51726), (23823, 89, 51727), (23824, 89, 51728), (23825, 89, 51729);

-- Earth Shield: ranks 2 and 3 heal with the same share of healing power as rank 1.
UPDATE `spell_template` SET `effectBonusCoefficient1` = 0.2 WHERE `entry` IN (51523, 51524, 51525, 51526) AND `effectBonusCoefficient1` = -1;

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
