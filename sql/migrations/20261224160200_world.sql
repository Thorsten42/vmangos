DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20261224160200');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20261224160200');
-- Add your query below.


-- turtle-dump: on top
-- Corrections of people and creatures that the 1.18.1 patch notes name and the world did not have.

-- Old creatures that were missing, from VMaNGOS: Baron Bloodbane (Eastern Plaguelands), Bookie Herod
-- (one of three places in Stranglethorn) and the Hillsbrad Tailor.
INSERT INTO `creature` (`guid`,`id`,`id2`,`id3`,`id4`,`id5`,`map`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecsmin`,`spawntimesecsmax`,`wander_distance`,`health_percent`,`mana_percent`,`movement_type`,`spawn_flags`,`visibility_mod`,`patch_min`,`patch_max`) VALUES
(16326,2264,0,0,0,0,0,-544.192,-111.727,46.5798,2.26893,300,300,0,100,0,0,0,0,0,10),
(16327,2264,0,0,0,0,0,-548.899,-109.777,46.592,3.88138,300,300,2,100,0,1,0,0,0,10),
(28549,815,0,0,0,0,0,-11528.3,-650.711,31.0616,3.57275,900,900,1.5,100,100,1,0,0,0,10),
(28550,815,0,0,0,0,0,-11504.1,-604.229,36.3149,4.06803,900,900,1.5,100,100,1,0,0,0,10),
(28551,815,0,0,0,0,0,-11660.8,-637.492,30.0412,2.13333,900,900,1.5,100,100,1,0,0,0,10),
(66900,10819,0,0,0,0,0,3104.2,-3711.8,132.547,2.32201,19800,19800,0,100,100,0,0,0,0,0);
INSERT INTO `pool_template` (`entry`,`max_limit`,`description`,`flags`,`instance`,`patch_min`,`patch_max`) VALUES
(9917, 1, 'Stranglethorn Vale - Bookie Herod', 0, 0, 0, 10);
INSERT INTO `pool_creature_template` (`id`,`pool_entry`,`chance`,`description`,`flags`,`patch_min`,`patch_max`) VALUES
(815, 9917, 0, 'Bookie Herod', 0, 0, 10);

-- Nemasra (his heart is the Heart of Rotvine) in Un'Goro Crater and Grammon the Ageless on the Isle of Dread
-- carry two of the three parts of Ancient Furbolg Remedies (41932). Places from the players' quest database,
-- 10 minutes of respawn time from the patch notes.
INSERT INTO `creature` (`guid`,`id`,`map`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecsmin`,`spawntimesecsmax`,`wander_distance`,`health_percent`,`mana_percent`,`movement_type`) VALUES
(2598157, 63014, 1, -6574, -749.1, -272.19, 0, 600, 600, 5, 100, 100, 1),
(2598158, 63015, 1, -6755.8, 3488.7, 11.5, 0, 600, 600, 5, 100, 100, 1);
UPDATE `creature` SET `spawntimesecsmin`=600, `spawntimesecsmax`=600 WHERE `id`=16072; -- Tidelord Rrurgaz
UPDATE `creature` SET `spawntimesecsmin`=300, `spawntimesecsmax`=300 WHERE `id`=61026; -- Warbringer Dar'nakk
-- The elite murlocs of the Vile Reef come back sooner (estimate: 10 instead of 30 minutes).
UPDATE `creature` SET `spawntimesecsmin`=600, `spawntimesecsmax`=600 WHERE `id` IN (871, 873, 875, 877, 879) AND `spawntimesecsmin`=1800;

-- Golemagg's Core Ragers run 25% slower.
UPDATE `creature_template` SET `speed_run`=1.71428 WHERE `entry`=11672 AND `speed_run`>2.28;
-- Ancient Threshadons stay in the Fetid Lake.
UPDATE `creature_template` SET `inhabit_type`=2 WHERE `entry`=62655;
-- A tamed Sewer Beast can leave the water, as in VMaNGOS.
UPDATE `creature_template` SET `inhabit_type`=3 WHERE `entry`=3581;
-- Searing Infernals do not bleed.
UPDATE `creature_template` SET `mechanic_immune_mask`=`mechanic_immune_mask`|16384 WHERE `entry`=6073;
-- Krampus and Xandivious cannot be enslaved.
UPDATE `creature_template` SET `mechanic_immune_mask`=`mechanic_immune_mask`|1 WHERE `entry` IN (61163, 15623);
-- Qiraji Gladiators see through stealth and invisibility.
UPDATE `creature_template` SET `auras`='18950' WHERE `entry`=15324;
-- Tyrande Whisperwind is a leader of her people.
UPDATE `creature_template` SET `racial_leader`=1 WHERE `entry`=7999;
-- Guards: Moro'gai Defenders step in when players fight each other, Thalassian Sentinels do not.
UPDATE `creature_template` SET `flags_extra`=`flags_extra`|1024 WHERE `entry`=62855;
UPDATE `creature_template` SET `flags_extra`=`flags_extra`&~1024 WHERE `entry`=61770;
-- Bulrug and Temma of the Wells are as tall as other tauren.
UPDATE `creature_template` SET `display_scale1`=1.35 WHERE `entry`=10054;
UPDATE `creature_template` SET `display_scale1`=1.25 WHERE `entry`=16008;
-- Hillsbrad Sentries notice players as late as their neighbours (they had 40 yards).
UPDATE `creature_template` SET `detection_range`=18 WHERE `entry`=2270;
-- The battlemasters of Thorn Gorge.
UPDATE `creature_template` SET `name`='Thorn Gorge Emissary' WHERE `entry`=20123;
-- Cairne Bloodhoof has a gossip window.
UPDATE `creature_template` SET `npc_flags`=`npc_flags`|1 WHERE `entry`=3057;
-- Attacking these people does not switch on PvP: Stonard Scout, Lord Gregor Lescovar, Dashel Stonefist,
-- Private Hendel, Bartleby, Calvin Montague, Remorseful Highborne.
UPDATE `creature_template` SET `static_flags1`=`static_flags1`&~0x00400000 WHERE `entry` IN (861, 1754, 4961, 4966, 6090, 6784, 10684);

-- The four kinds of Deadwind ogres share their places.
UPDATE `creature` SET `id2`=7371, `id3`=7372, `id4`=7379, `mana_percent`=100 WHERE `id`=7369 AND `id2`=0;
UPDATE `creature` SET `id2`=7369, `id3`=7372, `id4`=7379, `mana_percent`=100 WHERE `id`=7371 AND `id2`=0;
UPDATE `creature` SET `id2`=7369, `id3`=7371, `id4`=7379, `mana_percent`=100 WHERE `id`=7372 AND `id2`=0;
UPDATE `creature` SET `id2`=7369, `id3`=7371, `id4`=7372, `mana_percent`=100 WHERE `id`=7379 AND `id2`=0;

-- The Dark Rider of Scythe of the Goddess (41065) leaves when the fight ends without a winner.
INSERT INTO `creature_ai_scripts` (`id`,`command`,`comments`) VALUES (6160801, 18, 'Dark Rider - Despawn');
INSERT INTO `creature_ai_events` (`id`,`creature_id`,`event_type`,`event_chance`,`action1_script`,`comment`) VALUES (6160801, 61608, 7, 100, 6160801, 'Dark Rider - Despawn on Evade');

-- Only one Razormane Pathfinder at a time comes for the quest item.
UPDATE `event_scripts` SET `datalong3`=1, `datalong4`=100, `dataint`=8 WHERE `id`=2048 AND `command`=10 AND `datalong`=3456;
-- Sha'ni Proudtusk's spirit stays longer (estimate: 5 minutes instead of one).
UPDATE `gossip_scripts` SET `datalong2`=300000 WHERE `id`=2211 AND `command`=10 AND `datalong`=9136;

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
