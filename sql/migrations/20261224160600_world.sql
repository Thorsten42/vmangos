DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20261224160600');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20261224160600');
-- Add your query below.


-- turtle-dump: on top
-- Small corrections from the 1.18.1 patch notes of August 2025 that the world did not have.

-- Copper veins in the Deadmines come back after 7 days.
UPDATE `gameobject` SET `spawntimesecsmin`=604800, `spawntimesecsmax`=604800 WHERE `guid` IN (26186, 26199, 34847, 3996298, 5018535) AND `id`=1731;

-- More dungeon objects that came back during a run. Stratholme's supply crates (some hold a plagued surprise)
-- have 7 days on VMaNGOS, on TortoiseWoW and on the original realm. The giant clams and the stranglekelp in
-- Blackfathom Deeps and the solid chest in Zul'Farrak get the same.
UPDATE `gameobject` SET `spawntimesecsmin`=604800, `spawntimesecsmax`=604800 WHERE `map`=329 AND `id` IN (176224, 176304);
UPDATE `gameobject` SET `spawntimesecsmin`=604800, `spawntimesecsmax`=604800 WHERE `map`=48 AND `id`=19018;
UPDATE `gameobject` SET `spawntimesecsmin`=604800, `spawntimesecsmax`=604800 WHERE `guid` IN (5022468, 5022300);
-- The quest object in Razorfen Kraul is there for everyone in the group again after 5 seconds, as on the original realm.
UPDATE `gameobject` SET `spawntimesecsmin`=5, `spawntimesecsmax`=5 WHERE `guid`=5020151 AND `id`=2020134;

-- Thane Falod Swifthammer is undead: immune to charm, fear, bleed, horror and poison. The Shadow-Cursed are immune to poison.
UPDATE `creature_template` SET `mechanic_immune_mask`=`mechanic_immune_mask`|8405008, `immunity_flags`=`immunity_flags`|32 WHERE `entry`=62746;
UPDATE `creature_template` SET `immunity_flags`=`immunity_flags`|32 WHERE `entry` IN (62744, 62745);

-- Nadia Geringt sells horses to humans and to players who are exalted with Stormwind, like the other horse sellers.
UPDATE `gossip_menu` SET `condition_id`=4116 WHERE `entry`=62184 AND `text_id`=6218401;
REPLACE INTO `gossip_menu` (`entry`, `text_id`, `script_id`, `condition_id`) VALUES (62184, 5855, 0, 0);
UPDATE `gossip_menu_option` SET `condition_id`=4116 WHERE `menu_id`=62184 AND `id`=0;

-- Benedict's Chest: one marine every 2 minutes at most.
UPDATE `event_scripts` SET `datalong2`=120000, `datalong3`=1, `datalong4`=50, `dataint`=8, `dataint4`=3 WHERE `id`=498 AND `command`=10 AND `datalong`=3129;

-- Sigil of Ancient Accord: 2 seconds of cooldown.
REPLACE INTO `spell_proc_event` (`entry`, `Cooldown`, `build_min`, `build_max`) VALUES (44096, 2000, 0, 5875);

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
