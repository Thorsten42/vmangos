DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20261226200000');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20261226200000');
-- Add your query below.


-- turtle-dump: on top
-- Timbermaw Hold (map 819): what its enemies do. The scripts are in kalimdor/felwood/timbermaw_hold,
-- the abilities of the ordinary enemies are the lists below. Source: a combat log of the original
-- fights; "estimated" marks what it does not show.
UPDATE `map_template` SET `script_name` = 'instance_timbermaw_hold', `reset_delay` = 7 WHERE `entry` = 819; -- reset estimated

UPDATE `creature_template` SET `script_name` = 'boss_karrsh' WHERE `entry` = 62934;
UPDATE `creature_template` SET `script_name` = 'boss_rotgrowl' WHERE `entry` = 62936;
UPDATE `creature_template` SET `script_name` = 'boss_kodiak' WHERE `entry` = 62937;
UPDATE `creature_template` SET `script_name` = 'boss_loktanag' WHERE `entry` = 2139;
UPDATE `creature_template` SET `script_name` = 'npc_corrupted_globule' WHERE `entry` = 2141;
UPDATE `creature_template` SET `script_name` = 'boss_ormanos' WHERE `entry` = 62935;
UPDATE `creature_template` SET `script_name` = 'npc_tremor_of_ormanos' WHERE `entry` = 51608;
UPDATE `creature_template` SET `script_name` = 'boss_kronn' WHERE `entry` = 62938;
UPDATE `creature_template` SET `script_name` = 'npc_dreamform_of_kronn' WHERE `entry` = 60699;
UPDATE `creature_template` SET `script_name` = 'npc_kronn_miasma' WHERE `entry` IN (57646, 57647);
UPDATE `creature_template` SET `script_name` = 'npc_xavian_form' WHERE `entry` IN (57648, 57649);
UPDATE `creature_template` SET `script_name` = 'boss_partath' WHERE `entry` = 62941;
UPDATE `creature_template` SET `script_name` = 'npc_withermaw_illuminator' WHERE `entry` = 62942;
UPDATE `creature_template` SET `script_name` = 'npc_withermaw_shadowkeeper' WHERE `entry` = 62943;
UPDATE `creature_template` SET `script_name` = 'boss_trioch' WHERE `entry` = 62946;
UPDATE `creature_template` SET `script_name` = 'npc_creeping_expulsion' WHERE `entry` = 65152;
UPDATE `creature_template` SET `script_name` = 'boss_selenaxx' WHERE `entry` = 62940;
UPDATE `creature_template` SET `script_name` = 'npc_impish_fiend' WHERE `entry` IN (62970, 62944);
UPDATE `creature_template` SET `script_name` = 'boss_ursol' WHERE `entry` = 62947;
UPDATE `creature_template` SET `script_name` = 'npc_withermaw_corrupter' WHERE `entry` = 29480;
UPDATE `creature_template` SET `script_name` = 'npc_ursan_horror' WHERE `entry` = 29481;
UPDATE `creature_template` SET `script_name` = 'npc_nightmare_fiend' WHERE `entry` = 29482;
UPDATE `creature_template` SET `script_name` = 'npc_totem_of_corruption' WHERE `entry` = 29483;
UPDATE `creature_template` SET `script_name` = 'boss_perotharn' WHERE `entry` = 60686;
UPDATE `creature_template` SET `script_name` = 'npc_foulheart_manipulator' WHERE `entry` = 60684;

UPDATE `spell_template` SET `script_name` = 'spell_karrsh_seed_of_corruption' WHERE `entry` = 33046;
UPDATE `spell_template` SET `script_name` = 'spell_karrsh_sweep' WHERE `entry` = 40712;
UPDATE `spell_template` SET `script_name` = 'spell_rampaging_earth' WHERE `entry` = 49030;
UPDATE `spell_template` SET `script_name` = 'spell_attune_to_earth' WHERE `entry` = 49037;
UPDATE `spell_template` SET `script_name` = 'spell_ultimate_sacrifice' WHERE `entry` = 34779;
UPDATE `spell_template` SET `script_name` = 'spell_dark_leech' WHERE `entry` = 34745;
UPDATE `spell_template` SET `script_name` = 'spell_trioch_flame_spew' WHERE `entry` IN (34712, 34713);
UPDATE `spell_template` SET `script_name` = 'spell_oozing_expulsion' WHERE `entry` = 34719;
UPDATE `spell_template` SET `script_name` = 'spell_flames_of_purgation' WHERE `entry` = 36825;
UPDATE `spell_template` SET `script_name` = 'spell_impish_fiends' WHERE `entry` = 41376;
UPDATE `spell_template` SET `script_name` = 'spell_essence_of_purification' WHERE `entry` IN (34764, 34765);
UPDATE `spell_template` SET `script_name` = 'spell_torch_of_purifying_embers' WHERE `entry` = 52047;

-- Two bosses had no rank, and Partath's side gets the faction of the other Withermaw.
UPDATE `creature_template` SET `rank` = 3 WHERE `entry` IN (62934, 62940);
UPDATE `creature_template` SET `faction` = 82 WHERE `entry` IN (62941, 62942, 62943);
UPDATE `creature_template` SET `faction` = 82 WHERE `entry` = 29483;

-- The immunities of other raid bosses. Trioch bleeds like they do; Peroth'arn's blade can be taken from him.
UPDATE `creature_template` SET `mechanic_immune_mask` = 2798337883 WHERE `entry` IN (2139, 62934, 62935, 62936, 62937, 62938, 62940, 62941, 62946, 62947);
UPDATE `creature_template` SET `mechanic_immune_mask` = 2798337883 WHERE `entry` = 60686;
UPDATE `creature_template` SET `immunity_flags` = `immunity_flags` | 2 WHERE `entry` = 62934; -- no taunt

-- Copper instead of gold for three bosses, nothing for Trioch: now like Ormanos (estimated).
UPDATE `creature_template` SET `gold_min` = 545206, `gold_max` = 666363 WHERE `entry` IN (62934, 62936, 62941, 62946);

-- The health of a full raid of 20 from the log. The old values were seen in raids that were scaled
-- down (Loktanag had exactly 60%); the ordinary enemies had the right ones.
UPDATE `creature_template` SET `health_multiplier` = 395.2567 WHERE `entry` = 62934; -- 1316600
UPDATE `creature_template` SET `health_multiplier` = 268.1477 WHERE `entry` = 62936; -- 893200
UPDATE `creature_template` SET `health_multiplier` = 100.7505 WHERE `entry` = 62937; -- 335600
UPDATE `creature_template` SET `health_multiplier` = 307.2050 WHERE `entry` = 2139; -- 1023300
UPDATE `creature_template` SET `health_multiplier` = 357.6103 WHERE `entry` = 62935; -- 1191200
UPDATE `creature_template` SET `health_multiplier` = 330.2912 WHERE `entry` = 62938; -- 1100200
UPDATE `creature_template` SET `health_multiplier` = 484.5692 WHERE `entry` = 62941; -- 1614100
UPDATE `creature_template` SET `health_multiplier` = 306.2144 WHERE `entry` = 62946; -- 1020000
UPDATE `creature_template` SET `health_multiplier` = 371.0898 WHERE `entry` = 62940; -- 1236100
UPDATE `creature_template` SET `health_multiplier` = 498.4689 WHERE `entry` = 62947; -- 1660400
UPDATE `creature_template` SET `health_multiplier` = 540.5884 WHERE `entry` = 60686; -- 1800700
UPDATE `creature_template` SET `health_multiplier` = 21.6151 WHERE `entry` = 51608; -- 72000

-- The ordinary enemies.
DELETE FROM `creature_spells` WHERE `entry` IN (62867, 62870, 62871, 62872, 62873, 62875, 62876, 62877, 62878, 62879, 62881, 62882, 62883, 62884, 62885);
INSERT INTO `creature_spells` (`entry`, `name`, `spellId_1`, `probability_1`, `castTarget_1`, `castFlags_1`, `delayInitialMin_1`, `delayInitialMax_1`, `delayRepeatMin_1`, `delayRepeatMax_1`) VALUES
(62867, 'Timbermaw Hold - Enraged Withermaw', 33454, 100, 0, 32, 5, 17, 120, 120);
INSERT INTO `creature_spells` (`entry`, `name`, `spellId_1`, `probability_1`, `castTarget_1`, `castFlags_1`, `delayInitialMin_1`, `delayInitialMax_1`, `delayRepeatMin_1`, `delayRepeatMax_1`, `spellId_2`, `probability_2`, `castTarget_2`, `castFlags_2`, `delayInitialMin_2`, `delayInitialMax_2`, `delayRepeatMin_2`, `delayRepeatMax_2`) VALUES
(62870, 'Timbermaw Hold - Withermaw Defiler', 52866, 100, 4, 0, 0, 2, 15, 20, 52796, 100, 4, 0, 6, 11, 18, 24);
INSERT INTO `creature_spells` (`entry`, `name`, `spellId_1`, `probability_1`, `castTarget_1`, `castFlags_1`, `delayInitialMin_1`, `delayInitialMax_1`, `delayRepeatMin_1`, `delayRepeatMax_1`, `spellId_2`, `probability_2`, `castTarget_2`, `castFlags_2`, `delayInitialMin_2`, `delayInitialMax_2`, `delayRepeatMin_2`, `delayRepeatMax_2`) VALUES
(62871, 'Timbermaw Hold - Withermaw Shaman (estimated)', 33457, 100, 1, 0, 0, 2, 5, 8, 52798, 100, 0, 0, 6, 10, 60, 60);
INSERT INTO `creature_spells` (`entry`, `name`, `spellId_1`, `probability_1`, `castTarget_1`, `castFlags_1`, `delayInitialMin_1`, `delayInitialMax_1`, `delayRepeatMin_1`, `delayRepeatMax_1`, `spellId_2`, `probability_2`, `castTarget_2`, `castFlags_2`, `delayInitialMin_2`, `delayInitialMax_2`, `delayRepeatMin_2`, `delayRepeatMax_2`) VALUES
(62872, 'Timbermaw Hold - Withermaw Pathfinder', 52773, 100, 0, 0, 6, 11, 20, 25, 52774, 100, 1, 32, 9, 16, 20, 25);
INSERT INTO `creature_spells` (`entry`, `name`, `spellId_1`, `probability_1`, `castTarget_1`, `castFlags_1`, `delayInitialMin_1`, `delayInitialMax_1`, `delayRepeatMin_1`, `delayRepeatMax_1`) VALUES
(62873, 'Timbermaw Hold - Withermaw Totemic', 33458, 100, 0, 0, 0, 6, 18, 20);
INSERT INTO `creature_spells` (`entry`, `name`, `spellId_1`, `probability_1`, `castTarget_1`, `castFlags_1`, `delayInitialMin_1`, `delayInitialMax_1`, `delayRepeatMin_1`, `delayRepeatMax_1`, `spellId_2`, `probability_2`, `castTarget_2`, `castFlags_2`, `delayInitialMin_2`, `delayInitialMax_2`, `delayRepeatMin_2`, `delayRepeatMax_2`, `spellId_3`, `probability_3`, `castTarget_3`, `castFlags_3`, `delayInitialMin_3`, `delayInitialMax_3`, `delayRepeatMin_3`, `delayRepeatMax_3`, `spellId_4`, `probability_4`, `castTarget_4`, `castFlags_4`, `delayInitialMin_4`, `delayInitialMax_4`, `delayRepeatMin_4`, `delayRepeatMax_4`) VALUES
(62875, 'Timbermaw Hold - Withermaw Tracker', 52859, 100, 1, 8, 0, 3, 2, 5, 33460, 100, 1, 0, 2, 4, 8, 14, 33461, 100, 4, 0, 3, 7, 20, 25, 33459, 100, 1, 0, 4, 7, 9, 10);
INSERT INTO `creature_spells` (`entry`, `name`, `spellId_1`, `probability_1`, `castTarget_1`, `castFlags_1`, `delayInitialMin_1`, `delayInitialMax_1`, `delayRepeatMin_1`, `delayRepeatMax_1`) VALUES
(62876, 'Timbermaw Hold - Withermaw Den Watcher (estimated)', 52759, 100, 1, 0, 4, 8, 12, 16);
INSERT INTO `creature_spells` (`entry`, `name`, `spellId_1`, `probability_1`, `castTarget_1`, `castFlags_1`, `delayInitialMin_1`, `delayInitialMax_1`, `delayRepeatMin_1`, `delayRepeatMax_1`, `spellId_2`, `probability_2`, `castTarget_2`, `castFlags_2`, `delayInitialMin_2`, `delayInitialMax_2`, `delayRepeatMin_2`, `delayRepeatMax_2`, `spellId_3`, `probability_3`, `castTarget_3`, `castFlags_3`, `delayInitialMin_3`, `delayInitialMax_3`, `delayRepeatMin_3`, `delayRepeatMax_3`, `spellId_4`, `probability_4`, `castTarget_4`, `castFlags_4`, `delayInitialMin_4`, `delayInitialMax_4`, `delayRepeatMin_4`, `delayRepeatMax_4`, `spellId_5`, `probability_5`, `castTarget_5`, `castFlags_5`, `delayInitialMin_5`, `delayInitialMax_5`, `delayRepeatMin_5`, `delayRepeatMax_5`) VALUES
(62877, 'Timbermaw Hold - Withermaw Ursa', 52765, 100, 0, 32, 0, 0, 60, 60, 33463, 100, 4, 0, 0, 2, 12, 22, 33462, 100, 0, 32, 7, 15, 120, 120, 52767, 100, 0, 32, 28, 32, 60, 60, 52768, 100, 0, 0, 32, 34, 40, 45);
INSERT INTO `creature_spells` (`entry`, `name`, `spellId_1`, `probability_1`, `castTarget_1`, `castFlags_1`, `delayInitialMin_1`, `delayInitialMax_1`, `delayRepeatMin_1`, `delayRepeatMax_1`, `spellId_2`, `probability_2`, `castTarget_2`, `castFlags_2`, `delayInitialMin_2`, `delayInitialMax_2`, `delayRepeatMin_2`, `delayRepeatMax_2`, `spellId_3`, `probability_3`, `castTarget_3`, `castFlags_3`, `delayInitialMin_3`, `delayInitialMax_3`, `delayRepeatMin_3`, `delayRepeatMax_3`) VALUES
(62878, 'Timbermaw Hold - Tainted Mass', 33464, 100, 1, 0, 0, 5, 7, 14, 33465, 100, 1, 0, 1, 5, 9, 10, 52866, 100, 4, 0, 0, 5, 12, 17);
INSERT INTO `creature_spells` (`entry`, `name`, `spellId_1`, `probability_1`, `castTarget_1`, `castFlags_1`, `delayInitialMin_1`, `delayInitialMax_1`, `delayRepeatMin_1`, `delayRepeatMax_1`, `spellId_2`, `probability_2`, `castTarget_2`, `castFlags_2`, `delayInitialMin_2`, `delayInitialMax_2`, `delayRepeatMin_2`, `delayRepeatMax_2`, `spellId_3`, `probability_3`, `castTarget_3`, `castFlags_3`, `delayInitialMin_3`, `delayInitialMax_3`, `delayRepeatMin_3`, `delayRepeatMax_3`) VALUES
(62879, 'Timbermaw Hold - Corruption of Loktanag', 33467, 100, 1, 0, 2, 4, 8, 10, 52793, 100, 4, 0, 11, 12, 20, 25, 33466, 100, 1, 0, 12, 13, 15, 20);
INSERT INTO `creature_spells` (`entry`, `name`, `spellId_1`, `probability_1`, `castTarget_1`, `castFlags_1`, `delayInitialMin_1`, `delayInitialMax_1`, `delayRepeatMin_1`, `delayRepeatMax_1`) VALUES
(62881, 'Timbermaw Hold - Foulheart Deceiver (estimated)', 52764, 100, 5, 0, 10, 15, 30, 40);
INSERT INTO `creature_spells` (`entry`, `name`, `spellId_1`, `probability_1`, `castTarget_1`, `castFlags_1`, `delayInitialMin_1`, `delayInitialMax_1`, `delayRepeatMin_1`, `delayRepeatMax_1`) VALUES
(62882, 'Timbermaw Hold - Foulheart Satyr (estimated)', 52763, 100, 0, 0, 5, 10, 30, 35);
INSERT INTO `creature_spells` (`entry`, `name`, `spellId_1`, `probability_1`, `castTarget_1`, `castFlags_1`, `delayInitialMin_1`, `delayInitialMax_1`, `delayRepeatMin_1`, `delayRepeatMax_1`) VALUES
(62883, 'Timbermaw Hold - Foulheart Trickster', 52770, 100, 4, 0, 8, 10, 15, 20);
INSERT INTO `creature_spells` (`entry`, `name`, `spellId_1`, `probability_1`, `castTarget_1`, `castFlags_1`, `delayInitialMin_1`, `delayInitialMax_1`, `delayRepeatMin_1`, `delayRepeatMax_1`, `spellId_2`, `probability_2`, `castTarget_2`, `castFlags_2`, `delayInitialMin_2`, `delayInitialMax_2`, `delayRepeatMin_2`, `delayRepeatMax_2`) VALUES
(62884, 'Timbermaw Hold - Foulheart Hellcaller', 52791, 100, 1, 0, 3, 8, 6, 8, 52771, 100, 0, 0, 8, 16, 60, 60);
INSERT INTO `creature_spells` (`entry`, `name`, `spellId_1`, `probability_1`, `castTarget_1`, `castFlags_1`, `delayInitialMin_1`, `delayInitialMax_1`, `delayRepeatMin_1`, `delayRepeatMax_1`, `spellId_2`, `probability_2`, `castTarget_2`, `castFlags_2`, `delayInitialMin_2`, `delayInitialMax_2`, `delayRepeatMin_2`, `delayRepeatMax_2`) VALUES
(62885, 'Timbermaw Hold - Son of Ursol (estimated)', 33456, 100, 0, 32, 2, 4, 30, 30, 33455, 100, 1, 0, 4, 8, 12, 16);
UPDATE `creature_template` SET `spell_list_id` = `entry` WHERE `entry` IN (62867, 62870, 62871, 62872, 62873, 62875, 62876, 62877, 62878, 62879, 62881, 62882, 62883, 62884, 62885);

-- Ursol waits in the clearing behind the barrier (the middle of it, estimated).
DELETE FROM `creature` WHERE `guid` = 4000201;
INSERT INTO `creature` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecsmin`, `spawntimesecsmax`, `health_percent`, `mana_percent`, `wander_distance`) VALUES
(4000201, 62947, 819, -7550, -3697, 375.6, 3.75, 604800, 604800, 100, 100, 0);

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
