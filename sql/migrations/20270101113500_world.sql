DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20270101113500');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20270101113500');
-- Add your query below.

-- turtle-dump: on top
-- Creatures with one level and two mana values: TortoiseWoW's server takes the lower one (level and name: mana before -> after).
UPDATE `creature_template` SET `mana_multiplier`=0.7699451 WHERE `entry`=50612; -- Lesser Doomguard, level 59: 1874 -> 1824
UPDATE `creature_template` SET `mana_multiplier`=0.9404273 WHERE `entry`=50673; -- Scarlet Recruit, level 60: 2369 -> 2289
UPDATE `creature_template` SET `mana_multiplier`=0.9404273 WHERE `entry`=50674; -- Vladeus Springriver, level 60: 2369 -> 2289
UPDATE `creature_template` SET `mana_multiplier`=0.9404273 WHERE `entry`=50676; -- Vladeus Springriver, level 60: 2369 -> 2289
UPDATE `creature_template` SET `mana_multiplier`=1.535744 WHERE `entry`=50677; -- Mavel Brightwood, level 60: 4738 -> 3738
UPDATE `creature_template` SET `mana_multiplier`=0.9404273 WHERE `entry`=50680; -- Scarlet Magician, level 60: 2369 -> 2289
UPDATE `creature_template` SET `mana_multiplier`=0.9404273 WHERE `entry`=50681; -- Scarlet Guard, level 60: 2369 -> 2289
UPDATE `creature_template` SET `mana_multiplier`=0.9404273 WHERE `entry`=50682; -- Scarlet Alchemist, level 60: 2369 -> 2289
UPDATE `creature_template` SET `mana_multiplier`=12.06758 WHERE `entry`=60601; -- Grellkin Sorcerer, level 61: 40000 -> 30000
UPDATE `creature_template` SET `mana_multiplier`=12.06758 WHERE `entry`=60602; -- Grellkin Scorcher, level 61: 40000 -> 30000
UPDATE `creature_template` SET `mana_multiplier`=12.06758 WHERE `entry`=60603; -- Manacrazed Grell, level 61: 40000 -> 30000
UPDATE `creature_template` SET `mana_multiplier`=0.8406716 WHERE `entry`=61502; -- Witch Doctor Tan'zo, level 35: 2362 -> 2253
UPDATE `creature_template` SET `mana_multiplier`=0.9075805 WHERE `entry`=62174; -- Overseer Bragordi, level 33: 920 -> 874
UPDATE `creature_template` SET `mana_multiplier`=0.8282026 WHERE `entry`=62265; -- Stormreaver Tracker, level 34: 878 -> 834
UPDATE `creature_template` SET `mana_multiplier`=0.9117342 WHERE `entry`=62317; -- Lady Harelyss, level 33: 902 -> 878
UPDATE `creature_template` SET `mana_multiplier`=0.8718967 WHERE `entry`=62507; -- Songstress Asha, level 34: 902 -> 878
UPDATE `creature_template` SET `mana_multiplier`=0.9117342 WHERE `entry`=62751; -- Gro'tul Deathrattle, level 33: 902 -> 878
UPDATE `creature_template` SET `mana_multiplier`=1.021865 WHERE `entry`=63064; -- Landis Stargazer, level 57: 2377 -> 2290
UPDATE `creature_template` SET `mana_multiplier`=0.1140236 WHERE `entry`=73101; -- The Artificer, level 58: 319 -> 261
UPDATE `creature_template` SET `mana_multiplier`=0.1140236 WHERE `entry`=73102; -- Thegren, level 58: 319 -> 261
UPDATE `creature_template` SET `mana_multiplier`=3.89318 WHERE `entry`=80506; -- Arcane Guardian, level 60: 9736 -> 9476
UPDATE `creature_template` SET `mana_multiplier`=4.34707 WHERE `entry`=81041; -- Kheyna Spinpistol, level 60: 35000 -> 25000
UPDATE `creature_template` SET `mana_multiplier`=1.090686 WHERE `entry`=91283; -- Lieutenant Azsalus, level 54: 5461 -> 5340
UPDATE `creature_template` SET `mana_multiplier`=1.085977 WHERE `entry`=91293; -- Archivist Landas, level 30: 2457 -> 2362
UPDATE `creature_template` SET `mana_multiplier`=19.68333 WHERE `entry`=91294; -- Quest 55030 Custom Objective Trigger, level 1: 2457 -> 2362
UPDATE `creature_template` SET `mana_multiplier`=19.68333 WHERE `entry`=91296; -- Quest 55048 Custom Objective Trigger, level 1: 2457 -> 2362
UPDATE `creature_template` SET `mana_multiplier`=19.68333 WHERE `entry`=91301; -- Quest 55211 Custom Objective Trigger, level 1: 2457 -> 2362
UPDATE `creature_template` SET `mana_multiplier`=19.68333 WHERE `entry`=91320; -- Quest 80800 Custom Objective Trigger, level 1: 2457 -> 2362
UPDATE `creature_template` SET `mana_multiplier`=1.264056 WHERE `entry`=91350; -- Magus Bromley, level 50: 5680 -> 5553
UPDATE `creature_template` SET `mana_multiplier`=1.605392 WHERE `entry`=91717; -- Belgar, level 18: 693 -> 655
UPDATE `creature_template` SET `mana_multiplier`=2.5 WHERE `entry`=91719; -- Magister Salorn, level 20: 1275 -> 1225
UPDATE `creature_template` SET `mana_multiplier`=0.9641001 WHERE `entry`=91794; -- Mmrmglul, level 55: 2117 -> 2041
UPDATE `creature_template` SET `mana_multiplier`=14.10641 WHERE `entry`=91799; -- Moo, level 60: 36510 -> 34335
UPDATE `creature_template` SET `mana_multiplier`=3.0 WHERE `entry`=91818; -- Chieftain Woh'zo, level 55: 6489 -> 6351
UPDATE `creature_template` SET `mana_multiplier`=1.0 WHERE `entry`=91863; -- Wallowtalker, level 53: 5013 -> 4765
UPDATE `creature_template` SET `mana_multiplier`=6.784795 WHERE `entry`=91911; -- Forgotten Soul, level 61: 17302 -> 16867
UPDATE `creature_template` SET `mana_multiplier`=9.65366 WHERE `entry`=91913; -- Forlorn Shrieker, level 61: 24567 -> 23999
UPDATE `creature_template` SET `mana_multiplier`=2.476267 WHERE `entry`=91914; -- Undead Frenzy, level 61: 7156 -> 6156
UPDATE `creature_template` SET `mana_multiplier`=1.30531 WHERE `entry`=91922; -- Crypt Fearfeaster, level 61: 4567 -> 3245
UPDATE `creature_template` SET `mana_multiplier`=0.9529364 WHERE `entry`=91924; -- Skeletal Remains, level 61: 2486 -> 2369
UPDATE `creature_template` SET `mana_multiplier`=0.9529364 WHERE `entry`=91925; -- Risen Crypt Guard, level 61: 2486 -> 2369
UPDATE `creature_template` SET `mana_multiplier`=19.63941 WHERE `entry`=91928; -- Alarus, level 62: 503433 -> 50434
UPDATE `creature_template` SET `mana_multiplier`=1.751058 WHERE `entry`=92105; -- Elder 'One Eye, level 32: 4350 -> 4136
UPDATE `creature_template` SET `mana_multiplier`=5.189305 WHERE `entry`=92106; -- Elder Blackmaw, level 32: 4878 -> 4852
UPDATE `creature_template` SET `mana_multiplier`=7.402999 WHERE `entry`=92109; -- Keeper Ranathos, level 35: 8888 -> 7899
UPDATE `creature_template` SET `mana_multiplier`=5.793103 WHERE `entry`=92110; -- Master Raxxieth, level 38: 8999 -> 6888
UPDATE `creature_template` SET `mana_multiplier`=1.090761 WHERE `entry`=92114; -- Wandering Faerie Dragon, level 33: 2763 -> 2680
UPDATE `creature_template` SET `mana_multiplier`=5.518276 WHERE `entry`=92125; -- Blacktalon Flamecaller, level 35: 6000 -> 5888
UPDATE `creature_template` SET `mana_multiplier`=5.518276 WHERE `entry`=92126; -- Blacktalon Corruptor, level 35: 6000 -> 5888
UPDATE `creature_template` SET `mana_multiplier`=1.839738 WHERE `entry`=92128; -- Warden Liferoot, level 35: 2007 -> 1963
UPDATE `creature_template` SET `mana_multiplier`=1.839738 WHERE `entry`=92129; -- Warden Treeshade, level 35: 2007 -> 1963
UPDATE `creature_template` SET `mana_multiplier`=2.273461 WHERE `entry`=92157; -- Seer Jang'zo, level 53: 4650 -> 4506

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
