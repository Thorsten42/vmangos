DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20261231070000');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20261231070000');
-- Add your query below.

-- turtle-dump: on top
-- Thorn Gorge, 1.18.1's battleground for 15 against 15 from level 31.
INSERT INTO `battleground_template` (`id`, `patch`, `min_players_per_team`, `max_players_per_team`, `min_level`, `max_level`, `alliance_win_spell`, `alliance_lose_spell`, `horde_win_spell`, `horde_lose_spell`, `alliance_start_location`, `horde_start_location`, `player_loot_id`) VALUES
(6, 0, 5, 15, 31, 60, 0, 0, 0, 0, 165, 166, 0);
DELETE FROM `world_safe_locs_facing` WHERE `id` IN (165, 166);
INSERT INTO `world_safe_locs_facing` (`id`, `orientation`) VALUES (165, 3.14159), (166, 0);

-- Its battlemasters. They also give the quests, and two of them were missing in the world.
DELETE FROM `battlemaster_entry` WHERE `entry` IN (20123, 63203, 63204, 63205, 63206, 63207, 63208);
INSERT INTO `battlemaster_entry` (`entry`, `bg_template`) VALUES
(20123, 6), (63203, 6), (63204, 6), (63205, 6), (63206, 6), (63207, 6), (63208, 6);
UPDATE `creature_template` SET `npc_flags` = `npc_flags` | 2 WHERE `entry` BETWEEN 63203 AND 63208;
INSERT INTO `gossip_menu_option` (`menu_id`, `id`, `option_icon`, `option_text`, `option_broadcast_text`, `option_id`, `npc_option_npcflag`) VALUES
(63206, 1, 9, 'I wish to join the battle!', 10553, 12, 2048);
INSERT INTO `creature` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecsmin`, `spawntimesecsmax`, `wander_distance`, `movement_type`) VALUES
(2599220, 63205, 1, 9907.54, 2316.17, 1330.79, 1.5, 300, 300, 0, 0),
(2599221, 63207, 1, 2002.8, -4790.8, 56.77, 3, 300, 300, 0, 0);

-- The quests are for this battleground, not for Moonwhisper Coast, and it gives their credit.
UPDATE `quest_template` SET `ZoneOrSort` = 5722, `SpecialFlags` = `SpecialFlags` | 2 WHERE `entry` IN (42098, 42099);

-- The gates fill their passages.
UPDATE `gameobject_template` SET `size` = 2.25 WHERE `entry` = 2020407;
UPDATE `gameobject_template` SET `size` = 0.5 WHERE `entry` = 2020408;
UPDATE `gameobject_template` SET `size` = 2.5 WHERE `entry` = 2020421;

-- Picking up and dropping the flag.
UPDATE `spell_template` SET `script_name` = 'spell_thorn_gorge_flag_pickup' WHERE `entry` = 59011;
UPDATE `spell_template` SET `script_name` = 'spell_thorn_gorge_flag_drop' WHERE `entry` = 59006;

INSERT INTO `mangos_string` (`entry`, `content_default`) VALUES
(11111, 'The Battle for Thorn Gorge begins in 1 minute.'),
(11112, 'The Battle for Thorn Gorge begins in 30 seconds. Prepare yourselves!'),
(11113, 'The Battle for Thorn Gorge has begun!'),
(11114, 'The %s has been claimed by %s!'),
(11115, '$n has taken the Thorn Gorge flag!'),
(11116, '$n has dropped the Thorn Gorge flag!'),
(11117, '$n has captured the Thorn Gorge flag!'),
(11118, 'The Thorn Gorge flag has respawned!'),
(11119, 'Amberhorn Village'),
(11120, 'Farseer Spire'),
(11121, 'Grimtotem Ruins'),
(11122, 'Mage Tower');

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
