DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20261230224918');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20261230224918');
-- Add your query below.

-- turtle-dump: on top

-- The 1.18.1 client raised or lowered the ground in many places of the old world. These spawns kept the height of
-- the 1.12.1 ground, so they stood inside the new ground or above it. Each moves by the difference of both grounds.

-- 95 objects.
UPDATE `gameobject` SET `position_z` = 401.65 WHERE `guid` = 62006 AND `id` = 106318; -- Battered Chest, map 0, +0.16
UPDATE `gameobject` SET `position_z` = 101.06 WHERE `guid` = 3998153 AND `id` = 176589; -- Black Lotus, map 0, +0.24
UPDATE `gameobject` SET `position_z` = 8.33 WHERE `guid` = 3161 AND `id` = 1622; -- Bruiseweed, map 0, -4.84
UPDATE `gameobject` SET `position_z` = 16.16 WHERE `guid` = 3311 AND `id` = 1622; -- Bruiseweed, map 0, -3.24
UPDATE `gameobject` SET `position_z` = 4.75 WHERE `guid` = 14717 AND `id` = 1622; -- Bruiseweed, map 0, -24.40
UPDATE `gameobject` SET `position_z` = 123.57 WHERE `guid` = 42492 AND `id` = 92458; -- Campfire, map 0, +1.61
UPDATE `gameobject` SET `position_z` = 123.57 WHERE `guid` = 42493 AND `id` = 2061; -- Campfire, map 0, +1.61
UPDATE `gameobject` SET `position_z` = 81.23 WHERE `guid` = 45084 AND `id` = 1731; -- Copper Vein, map 0, +0.19
UPDATE `gameobject` SET `position_z` = 101.78 WHERE `guid` = 45844 AND `id` = 176584; -- Dreamfoil, map 0, -0.60
UPDATE `gameobject` SET `position_z` = 402.82 WHERE `guid` = 9467 AND `id` = 3719; -- Food Crate, map 0, +1.00
UPDATE `gameobject` SET `position_z` = 225.39 WHERE `guid` = 408369 AND `id` = 2020095; -- Gemstone Deposit, map 0, +0.31
UPDATE `gameobject` SET `position_z` = 271.89 WHERE `guid` = 5039947 AND `id` = 1734; -- Gold Vein, map 0, +0.36
UPDATE `gameobject` SET `position_z` = 318.22 WHERE `guid` = 5016137 AND `id` = 1735; -- Iron Deposit, map 0, +0.37
UPDATE `gameobject` SET `position_z` = 42.06 WHERE `guid` = 5016049 AND `id` = 2043; -- Khadgars Whisker, map 0, +0.17
UPDATE `gameobject` SET `position_z` = 243.42 WHERE `guid` = 5016166 AND `id` = 2043; -- Khadgars Whisker, map 0, +0.54
UPDATE `gameobject` SET `position_z` = 20.84 WHERE `guid` = 35533 AND `id` = 1620; -- Mageroyal, map 0, +3.09
UPDATE `gameobject` SET `position_z` = 34.62 WHERE `guid` = 31027 AND `id` = 1618; -- Peacebloom, map 0, +1.52
UPDATE `gameobject` SET `position_z` = 266.79 WHERE `guid` = 4007925 AND `id` = 1618; -- Peacebloom, map 0, -0.61
UPDATE `gameobject` SET `position_z` = 346.67 WHERE `guid` = 5016146 AND `id` = 142140; -- Purple Lotus, map 0, +0.65
UPDATE `gameobject` SET `position_z` = 225.39 WHERE `guid` = 59582 AND `id` = 175404; -- Rich Thorium Vein, map 0, +0.31
UPDATE `gameobject` SET `position_z` = 395.65 WHERE `guid` = 7179 AND `id` = 1617; -- Silverleaf, map 0, +0.29
UPDATE `gameobject` SET `position_z` = 225.39 WHERE `guid` = 5008095 AND `id` = 324; -- Small Thorium Vein, map 0, +0.31
UPDATE `gameobject` SET `position_z` = 123.82 WHERE `guid` = 9278 AND `id` = 2047; -- Truesilver Deposit, map 0, +0.33
UPDATE `gameobject` SET `position_z` = 402.82 WHERE `guid` = 88011 AND `id` = 3658; -- Water Barrel, map 0, +1.00
UPDATE `gameobject` SET `position_z` = 66.71 WHERE `guid` = 4105 AND `id` = 1623; -- Wild Steelbloom, map 0, +2.56
UPDATE `gameobject` SET `position_z` = 124.11 WHERE `guid` = 5025379 AND `id` = 2020226; -- Control Panel Beta, map 1, +0.29
UPDATE `gameobject` SET `position_z` = 32.52 WHERE `guid` = 5157 AND `id` = 1731; -- Copper Vein, map 1, +5.64
UPDATE `gameobject` SET `position_z` = 141.01 WHERE `guid` = 5342 AND `id` = 1731; -- Copper Vein, map 1, +3.49
UPDATE `gameobject` SET `position_z` = 22.79 WHERE `guid` = 12381 AND `id` = 1731; -- Copper Vein, map 1, +1.37
UPDATE `gameobject` SET `position_z` = 116.49 WHERE `guid` = 5011063 AND `id` = 2010930; -- Crop Harvest, map 1, +0.45
UPDATE `gameobject` SET `position_z` = 27.28 WHERE `guid` = 374621 AND `id` = 180699; -- Festive Keg, map 1, -1.70
UPDATE `gameobject` SET `position_z` = 28.34 WHERE `guid` = 374623 AND `id` = 180699; -- Festive Keg, map 1, +0.19
UPDATE `gameobject` SET `position_z` = 2.95 WHERE `guid` = 5007828 AND `id` = 180699; -- Festive Keg, map 1, +2.79
UPDATE `gameobject` SET `position_z` = 3.20 WHERE `guid` = 5007861 AND `id` = 1000002; -- Fishermans Boat, map 1, +3.66
UPDATE `gameobject` SET `position_z` = 5.58 WHERE `guid` = 12502 AND `id` = 3719; -- Food Crate, map 1, +5.61
UPDATE `gameobject` SET `position_z` = 581.52 WHERE `guid` = 407945 AND `id` = 2020095; -- Gemstone Deposit, map 1, -8.81
UPDATE `gameobject` SET `position_z` = 117.88 WHERE `guid` = 408338 AND `id` = 2020095; -- Gemstone Deposit, map 1, +0.94
UPDATE `gameobject` SET `position_z` = 132.41 WHERE `guid` = 408348 AND `id` = 2020095; -- Gemstone Deposit, map 1, +1.34
UPDATE `gameobject` SET `position_z` = 143.64 WHERE `guid` = 408377 AND `id` = 2020095; -- Gemstone Deposit, map 1, +1.41
UPDATE `gameobject` SET `position_z` = 18.68 WHERE `guid` = 12477 AND `id` = 1618; -- Peacebloom, map 1, +0.43
UPDATE `gameobject` SET `position_z` = 137.11 WHERE `guid` = 4007939 AND `id` = 1618; -- Peacebloom, map 1, -1.79
UPDATE `gameobject` SET `position_z` = 117.88 WHERE `guid` = 18557 AND `id` = 175404; -- Rich Thorium Vein, map 1, +0.94
UPDATE `gameobject` SET `position_z` = 581.52 WHERE `guid` = 59329 AND `id` = 175404; -- Rich Thorium Vein, map 1, -8.81
UPDATE `gameobject` SET `position_z` = 143.64 WHERE `guid` = 59596 AND `id` = 175404; -- Rich Thorium Vein, map 1, +1.41
UPDATE `gameobject` SET `position_z` = 132.41 WHERE `guid` = 5012181 AND `id` = 175404; -- Rich Thorium Vein, map 1, +1.34
UPDATE `gameobject` SET `position_z` = 2.10 WHERE `guid` = 5007778 AND `id` = 3000303; -- Sherpa_Bedroll_0, map 1, +1.60
UPDATE `gameobject` SET `position_z` = 1.91 WHERE `guid` = 5007779 AND `id` = 3000304; -- Sherpa_Bedroll_2, map 1, +1.36
UPDATE `gameobject` SET `position_z` = 20.02 WHERE `guid` = 506 AND `id` = 1617; -- Silverleaf, map 1, +0.46
UPDATE `gameobject` SET `position_z` = 5.76 WHERE `guid` = 817 AND `id` = 1617; -- Silverleaf, map 1, +3.82
UPDATE `gameobject` SET `position_z` = 22.50 WHERE `guid` = 1213 AND `id` = 1617; -- Silverleaf, map 1, +2.40
UPDATE `gameobject` SET `position_z` = 11.67 WHERE `guid` = 12367 AND `id` = 1617; -- Silverleaf, map 1, +0.58
UPDATE `gameobject` SET `position_z` = 581.52 WHERE `guid` = 259 AND `id` = 324; -- Small Thorium Vein, map 1, -8.81
UPDATE `gameobject` SET `position_z` = 117.88 WHERE `guid` = 59804 AND `id` = 324; -- Small Thorium Vein, map 1, +0.94
UPDATE `gameobject` SET `position_z` = 132.41 WHERE `guid` = 59814 AND `id` = 324; -- Small Thorium Vein, map 1, +1.34
UPDATE `gameobject` SET `position_z` = 143.64 WHERE `guid` = 5012185 AND `id` = 324; -- Small Thorium Vein, map 1, +1.41
UPDATE `gameobject` SET `position_z` = 69.65 WHERE `guid` = 5011156 AND `id` = 2010945; -- Stolen Crate, map 1, +0.55
UPDATE `gameobject` SET `position_z` = 5.58 WHERE `guid` = 88068 AND `id` = 3658; -- Water Barrel, map 1, +5.61
UPDATE `gameobject` SET `position_z` = 267.77 WHERE `guid` = 4155 AND `id` = 1623; -- Wild Steelbloom, map 1, +3.11
UPDATE `gameobject` SET `position_z` = 3.67 WHERE `guid` = 5007866 AND `id` = 2001533; -- World AZEROTH BOOTYBAY PASSIVEDOODAD DeadFish FishDeadOrange, map 1, +3.55
UPDATE `gameobject` SET `position_z` = 3.87 WHERE `guid` = 5007864 AND `id` = 2001534; -- World AZEROTH BOOTYBAY PASSIVEDOODAD DeadFish FishDeadPurple, map 1, +3.74
UPDATE `gameobject` SET `position_z` = 4.02 WHERE `guid` = 5007865 AND `id` = 2001537; -- World AZEROTH BOOTYBAY PASSIVEDOODAD DeadFish FishRack.mdx, map 1, +3.89
UPDATE `gameobject` SET `position_z` = 3.80 WHERE `guid` = 5007873 AND `id` = 2003148; -- World GENERIC HUMAN PASSIVE DOODADS BUCKETS bucket.mdx, map 1, +3.54
UPDATE `gameobject` SET `position_z` = 4.24 WHERE `guid` = 5007849 AND `id` = 2003199; -- World GENERIC HUMAN PASSIVE DOODADS Bottles GreenBottle01.md, map 1, +3.98
UPDATE `gameobject` SET `position_z` = 4.85 WHERE `guid` = 5007789 AND `id` = 2004247; -- World GENERIC PASSIVEDOODADS LIGHTS GeneralTorch01.mdx, map 1, +4.55
UPDATE `gameobject` SET `position_z` = 4.94 WHERE `guid` = 5007896 AND `id` = 2004247; -- World GENERIC PASSIVEDOODADS LIGHTS GeneralTorch01.mdx, map 1, +4.46
UPDATE `gameobject` SET `position_z` = 60.21 WHERE `guid` = 90362 AND `id` = 178365; -- Alliance Banner, map 30, -0.63
UPDATE `gameobject` SET `position_z` = 60.21 WHERE `guid` = 90363 AND `id` = 180421; -- Alliance Banner Aura, Large, map 30, -0.63
UPDATE `gameobject` SET `position_z` = 67.11 WHERE `guid` = 90159 AND `id` = 177292; -- Brazier, map 30, +9.23
UPDATE `gameobject` SET `position_z` = 65.10 WHERE `guid` = 90160 AND `id` = 177293; -- Brazier, map 30, +7.24
UPDATE `gameobject` SET `position_z` = 67.11 WHERE `guid` = 90130 AND `id` = 2061; -- Campfire, map 30, +9.23
UPDATE `gameobject` SET `position_z` = 65.10 WHERE `guid` = 90131 AND `id` = 2061; -- Campfire, map 30, +7.24
UPDATE `gameobject` SET `position_z` = 60.01 WHERE `guid` = 90390 AND `id` = 179286; -- Contested Banner, map 30, -0.85
UPDATE `gameobject` SET `position_z` = 60.21 WHERE `guid` = 90404 AND `id` = 179287; -- Contested Banner, map 30, -0.63
UPDATE `gameobject` SET `position_z` = 47.71 WHERE `guid` = 112912 AND `id` = 180654; -- Hardpacked Snowdrift, map 30, +0.18
UPDATE `gameobject` SET `position_z` = 32.47 WHERE `guid` = 112918 AND `id` = 180654; -- Hardpacked Snowdrift, map 30, -3.15
UPDATE `gameobject` SET `position_z` = 58.72 WHERE `guid` = 112940 AND `id` = 180654; -- Hardpacked Snowdrift, map 30, +0.42
UPDATE `gameobject` SET `position_z` = 66.82 WHERE `guid` = 112959 AND `id` = 180654; -- Hardpacked Snowdrift, map 30, +1.55
UPDATE `gameobject` SET `position_z` = 45.48 WHERE `guid` = 112970 AND `id` = 180654; -- Hardpacked Snowdrift, map 30, +0.15
UPDATE `gameobject` SET `position_z` = 54.26 WHERE `guid` = 112981 AND `id` = 180654; -- Hardpacked Snowdrift, map 30, -1.29
UPDATE `gameobject` SET `position_z` = 26.13 WHERE `guid` = 112985 AND `id` = 180654; -- Hardpacked Snowdrift, map 30, +1.82
UPDATE `gameobject` SET `position_z` = 60.01 WHERE `guid` = 90376 AND `id` = 178364; -- Horde Banner, map 30, -0.85
UPDATE `gameobject` SET `position_z` = 60.21 WHERE `guid` = 90377 AND `id` = 180422; -- Horde Banner Aura, Large, map 30, -0.63
UPDATE `gameobject` SET `position_z` = 78.50 WHERE `guid` = 3996970 AND `id` = 178729; -- Ichmans Beacon Spell Focus, map 30, -0.78
UPDATE `gameobject` SET `position_z` = 27.20 WHERE `guid` = 3997552 AND `id` = 176640; -- Mountain Silversage, map 30, -2.05
UPDATE `gameobject` SET `position_z` = 67.56 WHERE `guid` = 3997622 AND `id` = 176640; -- Mountain Silversage, map 30, -1.83
UPDATE `gameobject` SET `position_z` = 70.72 WHERE `guid` = 3997644 AND `id` = 176640; -- Mountain Silversage, map 30, -2.98
UPDATE `gameobject` SET `position_z` = 63.10 WHERE `guid` = 3997652 AND `id` = 176640; -- Mountain Silversage, map 30, -3.49
UPDATE `gameobject` SET `position_z` = 61.17 WHERE `guid` = 3997663 AND `id` = 176640; -- Mountain Silversage, map 30, +0.59
UPDATE `gameobject` SET `position_z` = 67.43 WHERE `guid` = 3997664 AND `id` = 176640; -- Mountain Silversage, map 30, +1.03
UPDATE `gameobject` SET `position_z` = 52.03 WHERE `guid` = 3997735 AND `id` = 176640; -- Mountain Silversage, map 30, +7.75
UPDATE `gameobject` SET `position_z` = 65.21 WHERE `guid` = 3997930 AND `id` = 176640; -- Mountain Silversage, map 30, -1.55
UPDATE `gameobject` SET `position_z` = 60.21 WHERE `guid` = 90391 AND `id` = 180423; -- Neutral Banner Aura, Large, map 30, -0.63
UPDATE `gameobject` SET `position_z` = 60.21 WHERE `guid` = 90405 AND `id` = 180423; -- Neutral Banner Aura, Large, map 30, -0.63
UPDATE `gameobject` SET `position_z` = 35.64 WHERE `guid` = 3997681 AND `id` = 176643; -- Small Thorium Vein, map 30, -0.65
UPDATE `gameobject` SET `position_z` = 31.57 WHERE `guid` = 3997705 AND `id` = 176643; -- Small Thorium Vein, map 30, -4.19

-- 42 creatures.
UPDATE `creature` SET `position_z` = 268.04 WHERE `guid` = 2560886 AND `id` = 40004; -- Fox, map 0, -0.60
UPDATE `creature` SET `position_z` = 12.99 WHERE `guid` = 11155 AND `id` = 1007; -- Mosshide Gnoll, map 0, -0.37
UPDATE `creature` SET `position_z` = 101.33 WHERE `guid` = 84783 AND `id` = 9451; -- Scarlet Archmage, map 0, -0.65
UPDATE `creature` SET `position_z` = 101.28 WHERE `guid` = 90955 AND `id` = 9451; -- Scarlet Archmage, map 0, -0.59
UPDATE `creature` SET `position_z` = 63.08 WHERE `guid` = 33700 AND `id` = 1537; -- Scarlet Zealot, map 0, +1.55
UPDATE `creature` SET `position_z` = 72.59 WHERE `guid` = 41932 AND `id` = 1554; -- Vampiric Duskbat, map 0, +0.51
UPDATE `creature` SET `position_z` = 30.56 WHERE `guid` = 41851 AND `id` = 1545; -- Vile Fin Muckdweller, map 0, +7.64
UPDATE `creature` SET `position_z` = 6.43 WHERE `guid` = 2558437 AND `id` = 7386; -- White Kitten, map 0, +0.16
UPDATE `creature` SET `position_z` = 2.90 WHERE `guid` = 2571481 AND `id` = 50515; -- Apprentice Training Dummy, map 1, +1.04
UPDATE `creature` SET `position_z` = 2.37 WHERE `guid` = 2571697 AND `id` = 93115; -- Baltocris, map 1, +0.74
UPDATE `creature` SET `position_z` = 1.91 WHERE `guid` = 8019 AND `id` = 12919; -- Nat Pagle, map 1, -0.85
UPDATE `creature` SET `position_z` = 27.77 WHERE `guid` = 212881 AND `id` = 15908; -- Orgrimmar Reveler, map 1, -0.80
UPDATE `creature` SET `position_z` = 28.66 WHERE `guid` = 212943 AND `id` = 15908; -- Orgrimmar Reveler, map 1, +0.57
UPDATE `creature` SET `position_z` = 2.40 WHERE `guid` = 2571529 AND `id` = 60861; -- Recluta, map 1, +1.94
UPDATE `creature` SET `position_z` = 2.71 WHERE `guid` = 2571530 AND `id` = 60861; -- Recluta, map 1, +2.14
UPDATE `creature` SET `position_z` = 3.00 WHERE `guid` = 2571531 AND `id` = 60861; -- Recluta, map 1, +2.43
UPDATE `creature` SET `position_z` = 2.31 WHERE `guid` = 2571532 AND `id` = 60861; -- Recluta, map 1, +1.06
UPDATE `creature` SET `position_z` = 4.64 WHERE `guid` = 2571533 AND `id` = 60861; -- Recluta, map 1, +4.19
UPDATE `creature` SET `position_z` = 2.66 WHERE `guid` = 2571534 AND `id` = 60861; -- Recluta, map 1, +2.09
UPDATE `creature` SET `position_z` = 4.91 WHERE `guid` = 2571535 AND `id` = 60861; -- Recluta, map 1, +4.64
UPDATE `creature` SET `position_z` = 3.09 WHERE `guid` = 2571610 AND `id` = 51569; -- Riding Gryphon, map 1, +1.25
UPDATE `creature` SET `position_z` = -58.15 WHERE `guid` = 2593776 AND `id` = 62845; -- Ruhit Windhorn, map 1, -0.52
UPDATE `creature` SET `position_z` = 122.35 WHERE `guid` = 35249 AND `id` = 6187; -- Timbermaw Den Watcher, map 1, +3.89
UPDATE `creature` SET `position_z` = 121.88 WHERE `guid` = 35257 AND `id` = 6187; -- Timbermaw Den Watcher, map 1, +4.44
UPDATE `creature` SET `position_z` = 136.32 WHERE `guid` = 35201 AND `id` = 6184; -- Timbermaw Pathfinder, map 1, +1.63
UPDATE `creature` SET `position_z` = 122.97 WHERE `guid` = 35277 AND `id` = 6188; -- Timbermaw Shaman, map 1, +3.85
UPDATE `creature` SET `position_z` = 122.85 WHERE `guid` = 35287 AND `id` = 6188; -- Timbermaw Shaman, map 1, +2.43
UPDATE `creature` SET `position_z` = 123.79 WHERE `guid` = 35313 AND `id` = 6188; -- Timbermaw Shaman, map 1, +1.04
UPDATE `creature` SET `position_z` = 5.39 WHERE `guid` = 2590652 AND `id` = 62617; -- Venture Co. Plunderer, map 1, -0.26
UPDATE `creature` SET `position_z` = 2.52 WHERE `guid` = 2571526 AND `id` = 60860; -- Xoro III, map 1, +1.95
UPDATE `creature` SET `position_z` = 57.84 WHERE `guid` = 1246943 AND `id` = 13425; -- Champion Legionnaire, map 30, +2.13
UPDATE `creature` SET `position_z` = 53.93 WHERE `guid` = 53113 AND `id` = 13152; -- Commander Malgor, map 30, -0.71
UPDATE `creature` SET `position_z` = 57.84 WHERE `guid` = 1246809 AND `id` = 12051; -- Frostwolf Legionnaire, map 30, +2.13
UPDATE `creature` SET `position_z` = 60.61 WHERE `guid` = 53107 AND `id` = 13143; -- Lieutenant Stronghoof, map 30, +0.33
UPDATE `creature` SET `position_z` = 57.84 WHERE `guid` = 1246891 AND `id` = 13329; -- Seasoned Legionnaire, map 30, +2.13
UPDATE `creature` SET `position_z` = 57.84 WHERE `guid` = 1246917 AND `id` = 13334; -- Veteran Legionnaire, map 30, +2.13
UPDATE `creature` SET `position_z` = 84.45 WHERE `guid` = 116006 AND `id` = 12157; -- Winterax Shadow Hunter, map 30, +0.42
UPDATE `creature` SET `position_z` = 9.67 WHERE `guid` = 81592 AND `id` = 7246; -- Sandfury Shadowhunter, map 209, -0.81
UPDATE `creature` SET `position_z` = 9.86 WHERE `guid` = 81595 AND `id` = 7246; -- Sandfury Shadowhunter, map 209, -0.70
UPDATE `creature` SET `position_z` = 10.39 WHERE `guid` = 81624 AND `id` = 7246; -- Sandfury Shadowhunter, map 209, +1.43
UPDATE `creature` SET `position_z` = 10.83 WHERE `guid` = 81618 AND `id` = 5650; -- Sandfury Witch Doctor, map 209, +1.87
UPDATE `creature` SET `position_z` = 10.73 WHERE `guid` = 81619 AND `id` = 5650; -- Sandfury Witch Doctor, map 209, +1.77

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
