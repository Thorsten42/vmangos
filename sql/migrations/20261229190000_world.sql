DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20261229190000');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20261229190000');
-- Add your query below.

-- turtle-dump: on top

-- Stormwrought Ruins: these spells go to a random enemy and have a cooldown, but were flagged as the creature's main ranged spell.
-- After the first cast the creature then neither moved nor swung until the cooldown ran out, and so on after every cast.
-- Without the flag it fights its target in melee and casts whenever the spell is ready.
UPDATE `creature_spells` SET `castFlags_1` = (`castFlags_1` & ~8) WHERE `entry` = 62534; -- Stormreaver Hunter: Shoot
UPDATE `creature_spells` SET `castFlags_1` = (`castFlags_1` & ~8) WHERE `entry` = 62535; -- Stormreaver Firecaller: Fireball
UPDATE `creature_spells` SET `castFlags_1` = (`castFlags_1` & ~8) WHERE `entry` = 62536; -- Stormreaver Slaver: Hooked Net
UPDATE `creature_spells` SET `castFlags_1` = (`castFlags_1` & ~8) WHERE `entry` = 62539; -- Stormreaver Sorcerer: Frostbolt
UPDATE `creature_spells` SET `castFlags_1` = (`castFlags_1` & ~8) WHERE `entry` = 62540; -- Stormreaver Necrolyte: Shadow Bolt
UPDATE `creature_spells` SET `castFlags_1` = (`castFlags_1` & ~8) WHERE `entry` = 62543; -- Tethered Noble: Smite
UPDATE `creature_spells` SET `castFlags_1` = (`castFlags_1` & ~8) WHERE `entry` = 62545; -- Stormcage Skeleton: Chain Lightning
UPDATE `creature_spells` SET `castFlags_1` = (`castFlags_1` & ~8) WHERE `entry` = 62647; -- Shadow Council Summoner: Shadow Bolt
UPDATE `creature_spells` SET `castFlags_1` = (`castFlags_1` & ~8) WHERE `entry` = 62653; -- Corroding Sludge: Corrosive Bolt
UPDATE `creature_spells` SET `castFlags_1` = (`castFlags_1` & ~8) WHERE `entry` = 62659; -- Shadow Council Torturer: Piercing Pain

-- The same pattern in two other places.
UPDATE `creature_spells` SET `castFlags_1` = (`castFlags_1` & ~8) WHERE `entry` = 62053; -- Dragonmaw Retreat, Mosshide Shaman: Lightning Bolt
UPDATE `creature_spells` SET `castFlags_1` = (`castFlags_1` & ~8) WHERE `entry` = 62077; -- Dragonmaw Retreat, Wandering Forebearer: Veil of Shadow
UPDATE `creature_spells` SET `castFlags_2` = (`castFlags_2` & ~8) WHERE `entry` = 62077; -- Dragonmaw Retreat, Wandering Forebearer: Fear
UPDATE `creature_spells` SET `castFlags_1` = (`castFlags_1` & ~8) WHERE `entry` = 62453; -- Dragonmaw Retreat, Dragonmaw Enchanter: Chain Lightning
UPDATE `creature_spells` SET `castFlags_1` = (`castFlags_1` & ~8) WHERE `entry` = 62328; -- Balor, Abiding Crypt Keeper: Frostbolt

-- Stormreaver Sorcerer: backs away from the enemy it has just frozen with Frost Nova.
DELETE FROM `creature_spells_scripts` WHERE `id` = 11831;
INSERT INTO `creature_spells_scripts` (`id`, `delay`, `command`, `datalong`, `x`, `comments`) VALUES
(11831, 1, 20, 19, 15, 'Stormreaver Sorcerer - Frost Nova - Move Away from Target');
UPDATE `creature_spells` SET `scriptId_3` = 11831 WHERE `entry` = 62539 AND `spellId_3` = 11831;

-- Ighal'for: the Broken Bloodstone Pendant starts a Horde quest, so only Horde characters get it.
UPDATE `creature_loot_template` SET `condition_id` = 2 WHERE `entry` = 62671 AND `item` = 41939;

-- Mergothid's two announcements.
DELETE FROM `script_texts` WHERE `entry` IN (-1999995, -1999996);
INSERT INTO `script_texts` (`entry`, `content_default`, `sound`, `type`, `language`, `emote`, `comment`) VALUES
(-1999995, '%s fixates on $N.', 0, 3, 0, 0, 'Stormwrought Ruins - Mergothid - Fixate'),
(-1999996, '%s gazes into the rift.', 0, 3, 0, 0, 'Stormwrought Ruins - Mergothid - Rifttorn Nether Imps');

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
