DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20261227110000');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20261227110000');
-- Add your query below.


-- turtle-dump: on top
-- Timbermaw Hold (map 819), after two more logs of the original fights.

-- Peroth'arn holds the Dirk of the Beast: a disarm has to find a weapon.
DELETE FROM `creature_equip_template` WHERE `entry` = 60686;
INSERT INTO `creature_equip_template` (`entry`, `probability`, `item1`, `item2`, `item3`, `patch_min`, `patch_max`) VALUES
(60686, 1, 46603, 0, 0, 0, 10);
UPDATE `creature_template` SET `equipment_id` = 60686 WHERE `entry` = 60686;

-- The Withermaw Shaman shields a friend from blows, the Twisted Rumbler spits fire. The repeats are estimated.
DELETE FROM `creature_spells` WHERE `entry` IN (62871, 62880);
INSERT INTO `creature_spells` (`entry`, `name`, `spellId_1`, `probability_1`, `castTarget_1`, `targetParam1_1`, `targetParam2_1`, `castFlags_1`, `delayInitialMin_1`, `delayInitialMax_1`, `delayRepeatMin_1`, `delayRepeatMax_1`) VALUES
(62871, 'Timbermaw Hold - Withermaw Shaman', 52789, 100, 19, 30, 52789, 0, 9, 14, 60, 60),
(62880, 'Timbermaw Hold - Twisted Rumbler', 33468, 100, 1, 0, 0, 0, 9, 12, 20, 25);
UPDATE `creature_template` SET `spell_list_id` = `entry` WHERE `entry` IN (62871, 62880);

-- The Enraged Withermaw rages earlier than in the first log: after 2 to 17 seconds.
UPDATE `creature_spells` SET `delayInitialMin_1` = 2 WHERE `entry` = 62867;


-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
