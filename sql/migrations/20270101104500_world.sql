DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20270101104500');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20270101104500');
-- Add your query below.

-- turtle-dump: on top
-- Creatures with one level and two health values: TortoiseWoW's server takes the lower one (level and name: health before -> after).
UPDATE `creature_template` SET `health_multiplier`=3.608924 WHERE `entry`=50070; -- Rufus Hardwick, level 40: 6600 -> 5500
UPDATE `creature_template` SET `health_multiplier`=18020.97 WHERE `entry`=50516; -- Expert Training Dummy, level 60: 109999874 -> 55000000
UPDATE `creature_template` SET `health_multiplier`=0.9251935 WHERE `entry`=50555; -- Hamlet, level 34: 1086 -> 1076
UPDATE `creature_template` SET `health_multiplier`=0.9251935 WHERE `entry`=50556; -- Ferryman Ike, level 34: 1086 -> 1076
UPDATE `creature_template` SET `health_multiplier`=0.9251935 WHERE `entry`=50557; -- Alice, level 34: 1086 -> 1076
UPDATE `creature_template` SET `health_multiplier`=0.9251935 WHERE `entry`=50559; -- Felicia Draug, level 34: 1086 -> 1076
UPDATE `creature_template` SET `health_multiplier`=0.9251935 WHERE `entry`=50560; -- Isabela Mondragon, level 34: 1086 -> 1076
UPDATE `creature_template` SET `health_multiplier`=1.636624 WHERE `entry`=50604; -- Ol' Reinald Osworth, level 25: 1804 -> 1144
UPDATE `creature_template` SET `health_multiplier`=1.636624 WHERE `entry`=50605; -- Julie Osworth, level 25: 1804 -> 1144
UPDATE `creature_template` SET `health_multiplier`=1.649641 WHERE `entry`=50612; -- Lesser Doomguard, level 59: 4029 -> 3908
UPDATE `creature_template` SET `health_multiplier`=0.7239967 WHERE `entry`=50673; -- Scarlet Recruit, level 60: 1824 -> 1768
UPDATE `creature_template` SET `health_multiplier`=1.174447 WHERE `entry`=50674; -- Vladeus Springriver, level 60: 2924 -> 2868
UPDATE `creature_template` SET `health_multiplier`=1.174447 WHERE `entry`=50676; -- Vladeus Springriver, level 60: 2924 -> 2868
UPDATE `creature_template` SET `health_multiplier`=2.383292 WHERE `entry`=50677; -- Mavel Brightwood, level 60: 8020 -> 5820
UPDATE `creature_template` SET `health_multiplier`=0.7239967 WHERE `entry`=50680; -- Scarlet Magician, level 60: 1824 -> 1768
UPDATE `creature_template` SET `health_multiplier`=0.7239967 WHERE `entry`=50681; -- Scarlet Guard, level 60: 1824 -> 1768
UPDATE `creature_template` SET `health_multiplier`=2.976249 WHERE `entry`=50682; -- Scarlet Alchemist, level 60: 8424 -> 7268
UPDATE `creature_template` SET `health_multiplier`=2.083397 WHERE `entry`=51234; -- Private Security, level 55: 6085 -> 5446
UPDATE `creature_template` SET `health_multiplier`=1.636624 WHERE `entry`=51261; -- Gina Weller, level 25: 1804 -> 1144
UPDATE `creature_template` SET `health_multiplier`=1.488095 WHERE `entry`=51266; -- Reas, level 45: 4180 -> 2750
UPDATE `creature_template` SET `health_multiplier`=0.2619048 WHERE `entry`=51299; -- DUMMY_SPEAK_TO_PLAYER, level 1: 33 -> 11
UPDATE `creature_template` SET `health_multiplier`=0.2619048 WHERE `entry`=51301; -- DUMMY_STORMWIND_FOUNTAIN, level 1: 33 -> 11
UPDATE `creature_template` SET `health_multiplier`=1.636624 WHERE `entry`=51302; -- Teresa Palin, level 25: 1804 -> 1144
UPDATE `creature_template` SET `health_multiplier`=1.636624 WHERE `entry`=51530; -- Mortimer Stansfield, level 25: 1804 -> 1144
UPDATE `creature_template` SET `health_multiplier`=1.636624 WHERE `entry`=51531; -- Betty, level 25: 1804 -> 1144
UPDATE `creature_template` SET `health_multiplier`=1.771102 WHERE `entry`=51532; -- Kern Mosshoof, level 25: 1951 -> 1238
UPDATE `creature_template` SET `health_multiplier`=1.771102 WHERE `entry`=51533; -- Yrta Younghoof, level 25: 1951 -> 1238
UPDATE `creature_template` SET `health_multiplier`=1.771102 WHERE `entry`=51536; -- Mal'adaris, level 25: 1951 -> 1238
UPDATE `creature_template` SET `health_multiplier`=1.771102 WHERE `entry`=51537; -- Gorlag, level 25: 1951 -> 1238
UPDATE `creature_template` SET `health_multiplier`=1.771102 WHERE `entry`=51538; -- Charlie Riley, level 25: 1951 -> 1238
UPDATE `creature_template` SET `health_multiplier`=1.207405 WHERE `entry`=51582; -- Trapped in the Nightmare Trigger, level 60: 5104 -> 3685
UPDATE `creature_template` SET `health_multiplier`=1.636624 WHERE `entry`=52121; -- Very Sad Investor, level 25: 1804 -> 1144
UPDATE `creature_template` SET `health_multiplier`=4.63392 WHERE `entry`=52146; -- Small Incendic Egg, level 62: 16000 -> 15000
UPDATE `creature_template` SET `health_multiplier`=10.81248 WHERE `entry`=52147; -- Large Incendic Egg, level 62: 36000 -> 35000
UPDATE `creature_template` SET `health_multiplier`=13.59283 WHERE `entry`=52148; -- Spawn of Incindis, level 62: 45000 -> 44000
UPDATE `creature_template` SET `health_multiplier`=18.53568 WHERE `entry`=52149; -- Flameskin Incendosaur, level 62: 62500 -> 60000
UPDATE `creature_template` SET `health_multiplier`=0.2619048 WHERE `entry`=60000; -- Snowball Hit Trigger: GetClass, level 1: 33 -> 11
UPDATE `creature_template` SET `health_multiplier`=0.2619048 WHERE `entry`=60001; -- Snowball Hit Trigger: GetClass, level 1: 33 -> 11
UPDATE `creature_template` SET `health_multiplier`=0.2619048 WHERE `entry`=60002; -- Snowball Hit Trigger: GetClass, level 1: 33 -> 11
UPDATE `creature_template` SET `health_multiplier`=0.2619048 WHERE `entry`=60003; -- Snowball Hit Trigger: GetClass, level 1: 33 -> 11
UPDATE `creature_template` SET `health_multiplier`=0.2619048 WHERE `entry`=60004; -- Snowball Hit Trigger: GetClass, level 1: 33 -> 11
UPDATE `creature_template` SET `health_multiplier`=0.2619048 WHERE `entry`=60005; -- Snowball Hit Trigger: GetClass, level 1: 33 -> 11
UPDATE `creature_template` SET `health_multiplier`=0.2619048 WHERE `entry`=60006; -- Snowball Hit Trigger: GetClass, level 1: 33 -> 11
UPDATE `creature_template` SET `health_multiplier`=0.2619048 WHERE `entry`=60007; -- Snowball Hit Trigger: GetClass, level 1: 33 -> 11
UPDATE `creature_template` SET `health_multiplier`=0.2619048 WHERE `entry`=60053; -- quest_41240_dummy_triger, level 1: 33 -> 11
UPDATE `creature_template` SET `health_multiplier`=1.332526 WHERE `entry`=60150; -- Gizbert Eggwell, level 42: 3300 -> 2200
UPDATE `creature_template` SET `health_multiplier`=0.1720183 WHERE `entry`=60369; -- Pack Ally, level 60: 562 -> 525
UPDATE `creature_template` SET `health_multiplier`=1.440695 WHERE `entry`=60401; -- Bannor, level 60: 4532 -> 4397
UPDATE `creature_template` SET `health_multiplier`=1.440695 WHERE `entry`=60404; -- Dietmar Onlooker, level 60: 4532 -> 4397
UPDATE `creature_template` SET `health_multiplier`=1.440695 WHERE `entry`=60405; -- Zokk Flamefist, level 60: 4532 -> 4397
UPDATE `creature_template` SET `health_multiplier`=1.440695 WHERE `entry`=60406; -- Wahjez'fon, level 60: 4532 -> 4397
UPDATE `creature_template` SET `health_multiplier`=1.440695 WHERE `entry`=60407; -- Jovany Staunch, level 60: 4532 -> 4397
UPDATE `creature_template` SET `health_multiplier`=1.440695 WHERE `entry`=60409; -- Naxiar, level 60: 4532 -> 4397
UPDATE `creature_template` SET `health_multiplier`=1.606196 WHERE `entry`=60501; -- Glasseye, level 53: 4069 -> 3940
UPDATE `creature_template` SET `health_multiplier`=3.926527 WHERE `entry`=60597; -- Maddened Vault Guard, level 61: 12719 -> 12345
UPDATE `creature_template` SET `health_multiplier`=4.171438 WHERE `entry`=60598; -- Black Blood of the Demented, level 61: 13159 -> 13115
UPDATE `creature_template` SET `health_multiplier`=4.24841 WHERE `entry`=60599; -- Soulless Husk, level 61: 13428 -> 13357
UPDATE `creature_template` SET `health_multiplier`=5.507356 WHERE `entry`=60604; -- Wicked Skitterer, level 61: 13893 -> 13851
UPDATE `creature_template` SET `health_multiplier`=2.879423 WHERE `entry`=60634; -- Custodian A-01, level 60: 9898 -> 8788
UPDATE `creature_template` SET `health_multiplier`=2.879423 WHERE `entry`=60635; -- Earthshaper Thoron, level 60: 9898 -> 8788
UPDATE `creature_template` SET `health_multiplier`=1.426667 WHERE `entry`=60700; -- Nantai Truthwind, level 14: 502 -> 428
UPDATE `creature_template` SET `health_multiplier`=1.573677 WHERE `entry`=60701; -- Gress, level 25: 1125 -> 1100
UPDATE `creature_template` SET `health_multiplier`=1.417004 WHERE `entry`=60702; -- Sarn Strongrog, level 12: 374 -> 350
UPDATE `creature_template` SET `health_multiplier`=1.847561 WHERE `entry`=60703; -- Vean'za, level 15: 668 -> 606
UPDATE `creature_template` SET `health_multiplier`=1.109027 WHERE `entry`=60705; -- Zibs Smallcoil, level 28: 1023 -> 946
UPDATE `creature_template` SET `health_multiplier`=0.987701 WHERE `entry`=60706; -- Taranarion, level 32: 1415 -> 1044
UPDATE `creature_template` SET `health_multiplier`=0.987701 WHERE `entry`=60707; -- Darren Jones, level 32: 1415 -> 1044
UPDATE `creature_template` SET `health_multiplier`=1.068117 WHERE `entry`=60885; -- Gavlan Complainfist, level 32: 1529 -> 1129
UPDATE `creature_template` SET `health_multiplier`=0.987701 WHERE `entry`=60890; -- Zoltan Kork, level 32: 1415 -> 1044
UPDATE `creature_template` SET `health_multiplier`=1.428171 WHERE `entry`=60905; -- Shadowforge Wyrm Hunter, level 44: 2617 -> 2545
UPDATE `creature_template` SET `health_multiplier`=1.440695 WHERE `entry`=61053; -- Chen Stormstout, level 60: 4532 -> 4397
UPDATE `creature_template` SET `health_multiplier`=1.271044 WHERE `entry`=61065; -- Magus Palon, level 44: 2329 -> 2265
UPDATE `creature_template` SET `health_multiplier`=1.440695 WHERE `entry`=61293; -- Basutei, level 60: 4532 -> 4397
UPDATE `creature_template` SET `health_multiplier`=1.76003 WHERE `entry`=61392; -- Foulhide Shaman, level 42: 2449 -> 2325
UPDATE `creature_template` SET `health_multiplier`=1.408237 WHERE `entry`=61398; -- Cannoneer Rileson, level 42: 2449 -> 2325
UPDATE `creature_template` SET `health_multiplier`=1.274892 WHERE `entry`=61598; -- Marat Grimtotem, level 45: 2450 -> 2356
UPDATE `creature_template` SET `health_multiplier`=0.8591549 WHERE `entry`=61686; -- Ashfeather Scavenger, level 3: 78 -> 61
UPDATE `creature_template` SET `health_multiplier`=1.104651 WHERE `entry`=61786; -- Blood Elf Spy, level 4: 112 -> 95
UPDATE `creature_template` SET `health_multiplier`=0.8941966 WHERE `entry`=61986; -- Akh Z'ador, level 54: 2138 -> 2265
UPDATE `creature_template` SET `health_multiplier`=0.8941966 WHERE `entry`=61987; -- Akh Z'ador, level 54: 2138 -> 2265
UPDATE `creature_template` SET `health_multiplier`=3.378593 WHERE `entry`=62188; -- Friar Montero, level 35: 3592 -> 3409
UPDATE `creature_template` SET `health_multiplier`=2.11092 WHERE `entry`=62189; -- Grimmen Thresher, level 34: 2748 -> 2455
UPDATE `creature_template` SET `health_multiplier`=2.11092 WHERE `entry`=62190; -- Bruno, level 34: 2748 -> 2455
UPDATE `creature_template` SET `health_multiplier`=2.11092 WHERE `entry`=62191; -- Goldtusk, level 34: 2748 -> 2455
UPDATE `creature_template` SET `health_multiplier`=2.297297 WHERE `entry`=62192; -- Lieutenant Grimefang, level 33: 2856 -> 2550
UPDATE `creature_template` SET `health_multiplier`=2.747845 WHERE `entry`=62193; -- Quistis the Malign, level 33: 2856 -> 2550
UPDATE `creature_template` SET `health_multiplier`=1.659772 WHERE `entry`=62265; -- Stormreaver Tracker, level 34: 1680 -> 1605
UPDATE `creature_template` SET `health_multiplier`=1.717111 WHERE `entry`=62298; -- Cutpurse Warren, level 34: 2148 -> 1997
UPDATE `creature_template` SET `health_multiplier`=1.717111 WHERE `entry`=62312; -- Christine Crawford, level 34: 2148 -> 1997
UPDATE `creature_template` SET `health_multiplier`=2.167568 WHERE `entry`=62506; -- Swiftbreeze, level 33: 2694 -> 2406
UPDATE `creature_template` SET `health_multiplier`=2.441572 WHERE `entry`=62507; -- Songstress Asha, level 34: 2642 -> 2361
UPDATE `creature_template` SET `health_multiplier`=4.62212 WHERE `entry`=62757; -- Blackwind Brute, level 24: 3238 -> 3009
UPDATE `creature_template` SET `health_multiplier`=3.608924 WHERE `entry`=62950; -- Nallaeth, level 40: 6600 -> 5500
UPDATE `creature_template` SET `health_multiplier`=3.983892 WHERE `entry`=63030; -- Krybee, level 58: 9448 -> 9151
UPDATE `creature_template` SET `health_multiplier`=5.645151 WHERE `entry`=65001; -- Bronze Defender, level 60: 19463 -> 17229
UPDATE `creature_template` SET `health_multiplier`=2.508108 WHERE `entry`=65016; -- Bronze Time Weaver, level 62: 9496 -> 6496
UPDATE `creature_template` SET `health_multiplier`=2.812172 WHERE `entry`=65104; -- Infinite Timeripper, level 62: 9374 -> 9103
UPDATE `creature_template` SET `health_multiplier`=2.645674 WHERE `entry`=65110; -- Darkwater Python, level 61: 8676 -> 8318
UPDATE `creature_template` SET `health_multiplier`=2.645674 WHERE `entry`=65111; -- Murkwater Crocolisk, level 61: 8676 -> 8318
UPDATE `creature_template` SET `health_multiplier`=2.645674 WHERE `entry`=65112; -- Blackfang Tarantula, level 61: 8676 -> 8318
UPDATE `creature_template` SET `health_multiplier`=5.645151 WHERE `entry`=65126; -- Bronze Defender, level 60: 21409 -> 17229
UPDATE `creature_template` SET `health_multiplier`=5.645151 WHERE `entry`=65128; -- Injured Bronze Defender, level 60: 21409 -> 17229
UPDATE `creature_template` SET `health_multiplier`=1.044349 WHERE `entry`=66000; -- Junior Foreman Silverhand, level 25: 783 -> 730
UPDATE `creature_template` SET `health_multiplier`=1.146465 WHERE `entry`=66004; -- Ancient Wolf Spirit, level 44: 2255 -> 2043
UPDATE `creature_template` SET `health_multiplier`=1.478346 WHERE `entry`=66005; -- Margok Hatewind, level 40: 2571 -> 2253
UPDATE `creature_template` SET `health_multiplier`=1.332526 WHERE `entry`=68000; -- testing buff guy, level 42: 3300 -> 2200
UPDATE `creature_template` SET `health_multiplier`=0.2619048 WHERE `entry`=70000; -- Snowball Hit Trigger: GetGUID, level 1: 33 -> 11
UPDATE `creature_template` SET `health_multiplier`=0.2619048 WHERE `entry`=70001; -- Snowball Hit Trigger: GetGUID, level 1: 33 -> 11
UPDATE `creature_template` SET `health_multiplier`=0.2619048 WHERE `entry`=70002; -- Snowball Hit Trigger: GetGUID, level 1: 33 -> 11
UPDATE `creature_template` SET `health_multiplier`=0.2619048 WHERE `entry`=70003; -- Snowball Hit Trigger: GetGUID, level 1: 33 -> 11
UPDATE `creature_template` SET `health_multiplier`=0.2619048 WHERE `entry`=70004; -- DUMMY_PLAYER_JOHN, level 1: 33 -> 11
UPDATE `creature_template` SET `health_multiplier`=0.2619048 WHERE `entry`=70005; -- DUMMY_PLAYER_ER, level 1: 33 -> 11
UPDATE `creature_template` SET `health_multiplier`=0.2619048 WHERE `entry`=70006; -- DUMMY_PLAYER_AURRIUS, level 1: 33 -> 11
UPDATE `creature_template` SET `health_multiplier`=0.2619048 WHERE `entry`=70007; -- DUMMY_PLAYER_MOMO, level 1: 33 -> 11
UPDATE `creature_template` SET `health_multiplier`=0.2619048 WHERE `entry`=70008; -- DUMMY_PLAYER_CHLOTHAR, level 1: 33 -> 11
UPDATE `creature_template` SET `health_multiplier`=0.2619048 WHERE `entry`=70009; -- DUMMY_PLAYER_NOXUL, level 1: 33 -> 11
UPDATE `creature_template` SET `health_multiplier`=0.2619048 WHERE `entry`=70010; -- DUMMY_PLAYER_YOURSELF, level 1: 33 -> 11
UPDATE `creature_template` SET `health_multiplier`=0.2619048 WHERE `entry`=70011; -- DUMMY_PLAYER_DANCE, level 1: 33 -> 11
UPDATE `creature_template` SET `health_multiplier`=0.2619048 WHERE `entry`=70012; -- DUMMY_PLAYER_YOURSELF, level 1: 33 -> 11
UPDATE `creature_template` SET `health_multiplier`=0.2619048 WHERE `entry`=70013; -- DUMMY_PLAYER_YOURSELF, level 1: 33 -> 11
UPDATE `creature_template` SET `health_multiplier`=0.2619048 WHERE `entry`=70014; -- DUMMY_PLAYER_AZTEQ, level 1: 33 -> 11
UPDATE `creature_template` SET `health_multiplier`=0.2619048 WHERE `entry`=70015; -- DUMMY_PLAYER_ARISTOXENUS, level 1: 33 -> 11
UPDATE `creature_template` SET `health_multiplier`=0.9072464 WHERE `entry`=70025; -- Ashenvale Stalker, level 27: 901 -> 626
UPDATE `creature_template` SET `health_multiplier`=1.93089 WHERE `entry`=70891; -- Blood of Shalla'Aran, level 30: 2025 -> 1844
UPDATE `creature_template` SET `health_multiplier`=0.2498912 WHERE `entry`=73101; -- The Artificer, level 58: 702 -> 574
UPDATE `creature_template` SET `health_multiplier`=0.2498912 WHERE `entry`=73102; -- Thegren, level 58: 702 -> 574
UPDATE `creature_template` SET `health_multiplier`=0.9295775 WHERE `entry`=80114; -- Stonetalon Environmentalist, level 3: 77 -> 66
UPDATE `creature_template` SET `health_multiplier`=0.6567164 WHERE `entry`=80115; -- Highpeak Lasher, level 3: 50 -> 44
UPDATE `creature_template` SET `health_multiplier`=1.023256 WHERE `entry`=80116; -- Risen Oilblaze, level 4: 110 -> 88
UPDATE `creature_template` SET `health_multiplier`=1.078431 WHERE `entry`=80118; -- Animated Shredder, level 5: 143 -> 110
UPDATE `creature_template` SET `health_multiplier`=1.27907 WHERE `entry`=80119; -- Muttering Vulture, level 4: 132 -> 110
UPDATE `creature_template` SET `health_multiplier`=1.1 WHERE `entry`=80120; -- Tomb Shadow, level 6: 176 -> 132
UPDATE `creature_template` SET `health_multiplier`=1.721973 WHERE `entry`=80260; -- Spirit Fox, level 53: 4527 -> 4224
UPDATE `creature_template` SET `health_multiplier`=7.651515 WHERE `entry`=80506; -- Arcane Guardian, level 60: 18971 -> 18685
UPDATE `creature_template` SET `health_multiplier`=22.87317 WHERE `entry`=80830; -- Nazorna, level 63: 61030 -> 60957
UPDATE `creature_template` SET `health_multiplier`=1.621887 WHERE `entry`=80937; -- Forlorn Spirit, level 60: 8580 -> 4950
UPDATE `creature_template` SET `health_multiplier`=9.796438 WHERE `entry`=80938; -- Gate Construct, level 61: 38060 -> 30800
UPDATE `creature_template` SET `health_multiplier`=23.53082 WHERE `entry`=80939; -- Defense Sentry, level 61: 93060 -> 59180
UPDATE `creature_template` SET `health_multiplier`=1.332526 WHERE `entry`=90150; -- Saxekle Boltbite, level 42: 3300 -> 2200
UPDATE `creature_template` SET `health_multiplier`=26.37196 WHERE `entry`=91020; -- Kamdan Blackbrand, level 63: 99381 -> 87845
UPDATE `creature_template` SET `health_multiplier`=26.37196 WHERE `entry`=91021; -- Akogg Tuskblood, level 63: 99381 -> 87845
UPDATE `creature_template` SET `health_multiplier`=26.37196 WHERE `entry`=91024; -- Gazol Madaxe, level 63: 99381 -> 87845
UPDATE `creature_template` SET `health_multiplier`=26.37196 WHERE `entry`=91025; -- Valdis Blackwood, level 63: 99381 -> 87845
UPDATE `creature_template` SET `health_multiplier`=2.362745 WHERE `entry`=91210; -- Meek Fusemix, level 5: 319 -> 241
UPDATE `creature_template` SET `health_multiplier`=2.362745 WHERE `entry`=91211; -- Sazzy Gearlight, level 5: 319 -> 241
UPDATE `creature_template` SET `health_multiplier`=2.362745 WHERE `entry`=91212; -- Rixxle Copperdrive, level 5: 319 -> 241
UPDATE `creature_template` SET `health_multiplier`=2.362745 WHERE `entry`=91213; -- Oil Manager Tizzleflux, level 5: 319 -> 241
UPDATE `creature_template` SET `health_multiplier`=1.284314 WHERE `entry`=91214; -- Technician Spuzzle, level 5: 319 -> 131
UPDATE `creature_template` SET `health_multiplier`=1.286377 WHERE `entry`=91237; -- Tradesman Laz, level 52: 2568 -> 3050
UPDATE `creature_template` SET `health_multiplier`=1.331461 WHERE `entry`=91238; -- Lena Zapscrew, level 16: 698 -> 474
UPDATE `creature_template` SET `health_multiplier`=3.348485 WHERE `entry`=91260; -- Shak 'The Hack, level 10: 868 -> 663
UPDATE `creature_template` SET `health_multiplier`=3.922166 WHERE `entry`=91283; -- Lieutenant Azsalus, level 54: 7172 -> 6954
UPDATE `creature_template` SET `health_multiplier`=1.840368 WHERE `entry`=91284; -- Captain Salt Tooth, level 45: 3471 -> 3401
UPDATE `creature_template` SET `health_multiplier`=3.403433 WHERE `entry`=91285; -- Grol the Exile, level 25: 3570 -> 2379
UPDATE `creature_template` SET `health_multiplier`=2.062415 WHERE `entry`=91293; -- Archivist Landas, level 30: 1670 -> 1520
UPDATE `creature_template` SET `health_multiplier`=1.189448 WHERE `entry`=91298; -- Shazknock, level 18: 535 -> 496
UPDATE `creature_template` SET `health_multiplier`=2.094133 WHERE `entry`=91350; -- Magus Bromley, level 50: 3291 -> 3248
UPDATE `creature_template` SET `health_multiplier`=1.251295 WHERE `entry`=91714; -- Foreman Bill, level 17: 545 -> 483
UPDATE `creature_template` SET `health_multiplier`=2.726619 WHERE `entry`=91715; -- Pack Leader Sharn, level 18: 1173 -> 1137
UPDATE `creature_template` SET `health_multiplier`=2.02122 WHERE `entry`=91717; -- Belgar, level 18: 812 -> 762
UPDATE `creature_template` SET `health_multiplier`=1.817372 WHERE `entry`=91718; -- Storn, level 19: 829 -> 816
UPDATE `creature_template` SET `health_multiplier`=3.300231 WHERE `entry`=91719; -- Magister Salorn, level 20: 1531 -> 1429
UPDATE `creature_template` SET `health_multiplier`=1.71223 WHERE `entry`=91758; -- Wretched Bodyguard, level 18: 747 -> 714
UPDATE `creature_template` SET `health_multiplier`=1.721074 WHERE `entry`=91759; -- Necromancer Reginald, level 20: 936 -> 833
UPDATE `creature_template` SET `health_multiplier`=1.431485 WHERE `entry`=91766; -- Captain Barlgruf, level 40: 1841 -> 1755
UPDATE `creature_template` SET `health_multiplier`=0.9288447 WHERE `entry`=91777; -- Myrmidon Sasz, level 55: 2661 -> 2428
UPDATE `creature_template` SET `health_multiplier`=0.9983693 WHERE `entry`=91779; -- Hashaz, level 53: 2472 -> 2449
UPDATE `creature_template` SET `health_multiplier`=1.027923 WHERE `entry`=91780; -- Skrak, level 51: 2379 -> 2356
UPDATE `creature_template` SET `health_multiplier`=1.225649 WHERE `entry`=91781; -- Sanv K'la, level 45: 2138 -> 2265
UPDATE `creature_template` SET `health_multiplier`=8.941571 WHERE `entry`=91782; -- Akh Z'ador, level 54: 21380 -> 22649
UPDATE `creature_template` SET `health_multiplier`=0.9804946 WHERE `entry`=91783; -- Keeper Kaena, level 58: 2902 -> 2815
UPDATE `creature_template` SET `health_multiplier`=1.266249 WHERE `entry`=91790; -- Speaker Gan'to, level 36: 1736 -> 1617
UPDATE `creature_template` SET `health_multiplier`=1.47087 WHERE `entry`=91791; -- Heketh, level 39: 2352 -> 2146
UPDATE `creature_template` SET `health_multiplier`=1.469154 WHERE `entry`=91794; -- Mmrmglul, level 55: 3172 -> 3072
UPDATE `creature_template` SET `health_multiplier`=1.333131 WHERE `entry`=91796; -- Har Na'lan, level 42: 1881 -> 2201
UPDATE `creature_template` SET `health_multiplier`=37.6769 WHERE `entry`=91799; -- Moo, level 60: 86398 -> 92007
UPDATE `creature_template` SET `health_multiplier`=1.184293 WHERE `entry`=91807; -- Black Blood of Shalla'Aran, level 30: 1192 -> 1131
UPDATE `creature_template` SET `health_multiplier`=1.246073 WHERE `entry`=91808; -- Highborne Wraith, level 30: 1311 -> 1190
UPDATE `creature_template` SET `health_multiplier`=8.150809 WHERE `entry`=91817; -- Champion Raggazi, level 54: 20931 -> 20646
UPDATE `creature_template` SET `health_multiplier`=11.31373 WHERE `entry`=91818; -- Chieftain Woh'zo, level 55: 23894 -> 23657
UPDATE `creature_template` SET `health_multiplier`=1.515124 WHERE `entry`=91819; -- Hazzuri Tiger, level 50: 4569 -> 3356
UPDATE `creature_template` SET `health_multiplier`=1.962495 WHERE `entry`=91846; -- Water Rat' Jorgy, level 54: 5090 -> 4971
UPDATE `creature_template` SET `health_multiplier`=1.099847 WHERE `entry`=91854; -- Seer Bol'ukk, level 55: 2969 -> 2875
UPDATE `creature_template` SET `health_multiplier`=1.362716 WHERE `entry`=91855; -- Ambassador Krok, level 52: 3336 -> 3231
UPDATE `creature_template` SET `health_multiplier`=1.583576 WHERE `entry`=91863; -- Wallowtalker, level 53: 6785 -> 2719
UPDATE `creature_template` SET `health_multiplier`=1.915656 WHERE `entry`=91866; -- Primalist Liganni, level 52: 4074 -> 3634
UPDATE `creature_template` SET `health_multiplier`=1.852192 WHERE `entry`=91867; -- Primalist Jongi, level 53: 4184 -> 3634
UPDATE `creature_template` SET `health_multiplier`=1.981461 WHERE `entry`=91868; -- Primalist Gojo, level 51: 4184 -> 3634
UPDATE `creature_template` SET `health_multiplier`=1.981461 WHERE `entry`=91869; -- Primalist Palaz, level 51: 4184 -> 3634
UPDATE `creature_template` SET `health_multiplier`=1.915656 WHERE `entry`=91870; -- Primalist Yango, level 52: 4184 -> 3634
UPDATE `creature_template` SET `health_multiplier`=4.508391 WHERE `entry`=91871; -- Head-Primalist Manaz'ago, level 54: 9684 -> 9134
UPDATE `creature_template` SET `health_multiplier`=0.8840857 WHERE `entry`=91891; -- Tarsokk, level 55: 4995 -> 2311
UPDATE `creature_template` SET `health_multiplier`=2.294741 WHERE `entry`=91906; -- Deepwater Hydra, level 53: 6113 -> 5629
UPDATE `creature_template` SET `health_multiplier`=5.764612 WHERE `entry`=91910; -- Ravenous Strigoi, level 61: 15598 -> 14498
UPDATE `creature_template` SET `health_multiplier`=5.332008 WHERE `entry`=91911; -- Forgotten Soul, level 61: 15759 -> 13410
UPDATE `creature_template` SET `health_multiplier`=4.321565 WHERE `entry`=91912; -- Possessed Axe, level 61: 14150 -> 13587
UPDATE `creature_template` SET `health_multiplier`=5.529622 WHERE `entry`=91913; -- Forlorn Shrieker, level 61: 15263 -> 13907
UPDATE `creature_template` SET `health_multiplier`=2.692644 WHERE `entry`=91914; -- Undead Frenzy, level 61: 7872 -> 6772
UPDATE `creature_template` SET `health_multiplier`=5.477137 WHERE `entry`=91915; -- Cursed Blades, level 61: 14875 -> 13775
UPDATE `creature_template` SET `health_multiplier`=6.600795 WHERE `entry`=91918; -- Shadowblade Spectre, level 61: 16647 -> 16601
UPDATE `creature_template` SET `health_multiplier`=4.246918 WHERE `entry`=91924; -- Skeletal Remains, level 61: 10729 -> 10681
UPDATE `creature_template` SET `health_multiplier`=3.990458 WHERE `entry`=91926; -- Rotten Zombie, level 61: 13266 -> 12546
UPDATE `creature_template` SET `health_multiplier`=11.92864 WHERE `entry`=91929; -- Hivaxxis, level 62: 39156 -> 38613
UPDATE `creature_template` SET `health_multiplier`=4.391221 WHERE `entry`=91930; -- Tomb Creeper, level 61: 13952 -> 13806
UPDATE `creature_template` SET `health_multiplier`=1.24918 WHERE `entry`=91950; -- Chef Jenkel, level 35: 2281 -> 1524
UPDATE `creature_template` SET `health_multiplier`=2.467016 WHERE `entry`=91951; -- Cook Lopperson, level 30: 2281 -> 2356
UPDATE `creature_template` SET `health_multiplier`=1.274892 WHERE `entry`=91952; -- Devon Harkwave, level 45: 2281 -> 2356
UPDATE `creature_template` SET `health_multiplier`=0.8883277 WHERE `entry`=91953; -- Father Benofar, level 44: 2281 -> 1583
UPDATE `creature_template` SET `health_multiplier`=1.399767 WHERE `entry`=91954; -- Fisherman Delavey, level 43: 2281 -> 2402
UPDATE `creature_template` SET `health_multiplier`=1.084424 WHERE `entry`=91955; -- Milroy Haveshine, level 50: 2981 -> 2402
UPDATE `creature_template` SET `health_multiplier`=1.207035 WHERE `entry`=91956; -- Denia Hale, level 47: 2281 -> 2402
UPDATE `creature_template` SET `health_multiplier`=1.084424 WHERE `entry`=91957; -- Sailor Kark, level 50: 2981 -> 2402
UPDATE `creature_template` SET `health_multiplier`=1.28322 WHERE `entry`=91959; -- Sailor 'Deepmug, level 48: 2981 -> 2646
UPDATE `creature_template` SET `health_multiplier`=3.023237 WHERE `entry`=91968; -- Lykourgos the Reaver, level 53: 9888 -> 7416
UPDATE `creature_template` SET `health_multiplier`=3.516529 WHERE `entry`=91974; -- Captain Silas, level 20: 1817 -> 1702
UPDATE `creature_template` SET `health_multiplier`=1.635492 WHERE `entry`=91990; -- Graypaw Alpha, level 18: 801 -> 682
UPDATE `creature_template` SET `health_multiplier`=1.516393 WHERE `entry`=92000; -- Hydromancer Vanessa, level 55: 2979 -> 2775
UPDATE `creature_template` SET `health_multiplier`=1.531498 WHERE `entry`=92001; -- Hydromancer Flakereef, level 56: 2979 -> 2893
UPDATE `creature_template` SET `health_multiplier`=1.580874 WHERE `entry`=92004; -- Marine Clifftower, level 55: 2979 -> 2893
UPDATE `creature_template` SET `health_multiplier`=1.580874 WHERE `entry`=92005; -- Sergeant Blackwell, level 55: 2979 -> 2893
UPDATE `creature_template` SET `health_multiplier`=1.580874 WHERE `entry`=92006; -- Marine Dagby, level 55: 2979 -> 2893
UPDATE `creature_template` SET `health_multiplier`=1.580874 WHERE `entry`=92007; -- Marine Logan, level 55: 2979 -> 2893
UPDATE `creature_template` SET `health_multiplier`=1.622892 WHERE `entry`=92009; -- Sailor Patterson, level 52: 2979 -> 2694
UPDATE `creature_template` SET `health_multiplier`=1.622892 WHERE `entry`=92010; -- Sailor Larson, level 52: 2979 -> 2694
UPDATE `creature_template` SET `health_multiplier`=3.424242 WHERE `entry`=92011; -- Valdarion Smite, level 50: 4979 -> 5311
UPDATE `creature_template` SET `health_multiplier`=1.434416 WHERE `entry`=92012; -- Watch Sergeant Arthur, level 52: 3621 -> 3401
UPDATE `creature_template` SET `health_multiplier`=1.434416 WHERE `entry`=92013; -- Watchman Banal, level 52: 3621 -> 3401
UPDATE `creature_template` SET `health_multiplier`=1.53544 WHERE `entry`=92014; -- Watchman Damion, level 50: 3621 -> 3401
UPDATE `creature_template` SET `health_multiplier`=1.53544 WHERE `entry`=92015; -- Watchman Hanson, level 50: 3621 -> 3401
UPDATE `creature_template` SET `health_multiplier`=1.53544 WHERE `entry`=92016; -- Watchman Tyrial, level 50: 3621 -> 3401
UPDATE `creature_template` SET `health_multiplier`=0.9483607 WHERE `entry`=92020; -- Howard Gray, level 35: 1377 -> 1157
UPDATE `creature_template` SET `health_multiplier`=2.231627 WHERE `entry`=92023; -- Quartermaster Davin, level 40: 3621 -> 3401
UPDATE `creature_template` SET `health_multiplier`=1.703417 WHERE `entry`=92025; -- Sailor Percy, level 50: 2979 -> 2642
UPDATE `creature_template` SET `health_multiplier`=4.61596 WHERE `entry`=92105; -- Elder 'One Eye, level 32: 3820 -> 3702
UPDATE `creature_template` SET `health_multiplier`=4.599099 WHERE `entry`=92106; -- Elder Blackmaw, level 32: 4224 -> 4084
UPDATE `creature_template` SET `health_multiplier`=1.609234 WHERE `entry`=92113; -- Grove Sprite Corruptor, level 32: 1438 -> 1429
UPDATE `creature_template` SET `health_multiplier`=7.45509 WHERE `entry`=92114; -- Wandering Faerie Dragon, level 33: 6273 -> 6225
UPDATE `creature_template` SET `health_multiplier`=2.423423 WHERE `entry`=92115; -- Enraged Sharpclaw, level 33: 2770 -> 2690
UPDATE `creature_template` SET `health_multiplier`=4.019397 WHERE `entry`=92118; -- Disturbed Spirit, level 33: 4116 -> 3730
UPDATE `creature_template` SET `health_multiplier`=4.620416 WHERE `entry`=92119; -- Wallowing Spirit, level 35: 5389 -> 4662
UPDATE `creature_template` SET `health_multiplier`=4.212091 WHERE `entry`=92125; -- Blacktalon Flamecaller, level 35: 4964 -> 4250
UPDATE `creature_template` SET `health_multiplier`=4.212091 WHERE `entry`=92126; -- Blacktalon Corruptor, level 35: 4964 -> 4250
UPDATE `creature_template` SET `health_multiplier`=3.540139 WHERE `entry`=92127; -- Twisted Ancient, level 35: 4286 -> 3572
UPDATE `creature_template` SET `health_multiplier`=6.029279 WHERE `entry`=92130; -- Speaker Gnarr, level 32: 6544 -> 5354
UPDATE `creature_template` SET `health_multiplier`=6.029279 WHERE `entry`=92131; -- Speaker Ragnaf, level 32: 6544 -> 5354
UPDATE `creature_template` SET `health_multiplier`=1.27991 WHERE `entry`=92137; -- Moonshine' Marty, level 50: 3275 -> 2835
UPDATE `creature_template` SET `health_multiplier`=1.962495 WHERE `entry`=92142; -- Captain Ironhoof, level 54: 5093 -> 4971
UPDATE `creature_template` SET `health_multiplier`=1.962495 WHERE `entry`=92143; -- Captain Blackeye, level 54: 5093 -> 4971
UPDATE `creature_template` SET `health_multiplier`=1.326096 WHERE `entry`=92144; -- Captain Saltbeard, level 54: 3476 -> 3359
UPDATE `creature_template` SET `health_multiplier`=1.374879 WHERE `entry`=92145; -- Smallgill, level 48: 3275 -> 2835
UPDATE `creature_template` SET `health_multiplier`=1.446901 WHERE `entry`=92152; -- Razzari Guardian, level 54: 3916 -> 3665
UPDATE `creature_template` SET `health_multiplier`=1.28618 WHERE `entry`=92155; -- Speaker Ujuwa, level 53: 3270 -> 3155
UPDATE `creature_template` SET `health_multiplier`=1.28618 WHERE `entry`=92156; -- Chief Imaz'ul, level 53: 3270 -> 3155
UPDATE `creature_template` SET `health_multiplier`=1.641692 WHERE `entry`=92157; -- Seer Jang'zo, level 53: 3334 -> 3221
UPDATE `creature_template` SET `health_multiplier`=3.637587 WHERE `entry`=92204; -- Tanglemoss, level 53: 9508 -> 8923
UPDATE `creature_template` SET `health_multiplier`=6.380915 WHERE `entry`=93105; -- Shadow Creeper, level 61: 16298 -> 16048
UPDATE `creature_template` SET `health_multiplier`=1.440695 WHERE `entry`=990000; -- Pandaren, level 60: 4532 -> 4397
-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
