-- mod-hardcore: the eight start-zone spawns of the Mysterious Stranger (creature 81030), who gives
-- quest 80388 "Stay Awhile and Listen..." (the hardcore mode entry).
-- Rows from Tortoise's sql/tools/restore_deprecated_npcs.sql (its 2026-09-01 removal deleted these
-- guids; no other row uses them). Only movement_type differs: Tortoise has 2 (waypoints) but no
-- creature_movement / creature_movement_template rows exist for these guids or for 81030, so the
-- core would log "doesn't have waypoint path" per spawn; 0 keeps them standing where Tortoise had them.
-- Creature 81030, quest 80388 and its creature_questrelation / creature_involvedrelation rows come
-- with the world copy; script_name is set again so the module's script is bound either way.

UPDATE `creature_template` SET `script_name` = 'npc_mysterious_stranger' WHERE `entry` = 81030;

DELETE FROM `creature` WHERE `guid` IN (2581911, 2561537, 2561538, 2561539, 2561542, 2561543, 2561544, 2582199);
INSERT INTO `creature` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecsmin`, `spawntimesecsmax`, `wander_distance`, `health_percent`, `mana_percent`, `movement_type`, `spawn_flags`, `visibility_mod`) VALUES
(2581911, 81030, 0, 3199.97, -2533.51, 102.17, 2.72986, 300, 300, 5, 100, 100, 0, 0, 0),     -- map 0, added after the first six (newer-race start)
(2561537, 81030, 1, -589.999, -4299.82, 37.8371, 1.87302, 260, 400, 0, 100, 100, 0, 0, 0),  -- Valley of Trials (orc, troll)
(2561538, 81030, 0, -8900.74, -197.897, 81.9403, 2.80107, 260, 400, 0, 100, 100, 0, 0, 0),  -- Northshire (human)
(2561539, 81030, 1, 10436.1, 769.769, 1322.67, 5.34224, 260, 400, 0, 100, 100, 0, 0, 0),    -- Shadowglen (night elf)
(2561542, 81030, 0, 1875.68, 1567.41, 94.3136, 6.18989, 260, 400, 0, 100, 100, 0, 0, 0),    -- Deathknell (undead)
(2561543, 81030, 1, -2883.7, -281.724, 53.9164, 5.54556, 260, 400, 0, 100, 100, 0, 0, 0),   -- Camp Narache (tauren)
(2561544, 81030, 0, -6250.74, 321.465, 382.641, 5.07476, 260, 400, 0, 100, 100, 0, 0, 0),   -- Coldridge Valley (dwarf, gnome)
(2582199, 81030, 1, -255.141, -7146.49, 15.8751, 1.89213, 300, 300, 5, 100, 100, 0, 0, 0);  -- map 1, added after the first six (newer-race start)
