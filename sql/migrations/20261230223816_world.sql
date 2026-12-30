DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20261230223816');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20261230223816');
-- Add your query below.

-- turtle-dump: on top

-- Objects that stood twice on the very same spot (same entry, within 0.05 yards, same game events), where VMaNGOS
-- has one or none there today. One of each stays. 216 rows: mailboxes VMaNGOS cleaned up after 2019, fireworks and
-- festival decoration, Un'Goro and Desolace fissures, and doubles of the 1.18.1 world's own objects.
-- Firecrackers (72)
DELETE FROM `gameobject` WHERE `guid` IN (29133, 29134, 29135, 29140, 29141, 29143, 29144, 29145, 29146, 29160, 29163, 29164, 29165, 29169);
DELETE FROM `gameobject` WHERE `guid` IN (29170, 29177, 29179, 29182, 29183, 29371, 29373, 29374, 29377, 29378, 29380, 29381, 29383, 29385);
DELETE FROM `gameobject` WHERE `guid` IN (29386, 29388, 29389, 29390, 29395, 29397, 29399, 29400, 29401, 29402, 29404, 29405, 29406, 29407);
DELETE FROM `gameobject` WHERE `guid` IN (29408, 29409, 29411, 29412, 29413, 29414, 29415, 29416, 29417, 29418, 29419, 29420, 29421, 29422);
DELETE FROM `gameobject` WHERE `guid` IN (29423, 31229, 31230, 31248, 31249, 43482, 43484, 43486, 43487, 43518, 43519, 43520, 43521, 43522);
DELETE FROM `gameobject` WHERE `guid` IN (43524, 43525);
-- Bubbly Fissure (13)
DELETE FROM `gameobject` WHERE `guid` IN (31684, 31896, 31897, 31899, 31900, 31901, 31902, 31903, 31905, 31906, 31907, 49216, 49217);
-- HangingSkullLight01 (12)
DELETE FROM `gameobject` WHERE `guid` IN (39149, 39278, 39279, 39280, 39281, 39282, 39283, 39284, 39285, 39286, 39287, 39288);
-- Horde Mailbox (10)
DELETE FROM `gameobject` WHERE `guid` IN (15866, 16510, 16541, 17022, 24846, 27594, 29365, 33370, 44775, 50044);
-- Alliance Mailbox (9)
DELETE FROM `gameobject` WHERE `guid` IN (12634, 13770, 14131, 17424, 25478, 26784, 32101, 42497, 72611);
-- HangingSkullLight02 (9)
DELETE FROM `gameobject` WHERE `guid` IN (39690, 39691, 39692, 39693, 39694, 39695, 39696, 39697, 39698);
-- Quest 40486 Custom Trigger (9)
DELETE FROM `gameobject` WHERE `guid` IN (5008159, 5008222, 5008223, 5008224, 5008225, 5008226, 5008227, 5008301, 5008358);
-- Apple Bob (6)
DELETE FROM `gameobject` WHERE `guid` IN (43045, 43046, 43053, 43054, 43078, 43079);
-- Ornamental Mailbox (6)
DELETE FROM `gameobject` WHERE `guid` IN (32540, 47829, 48629, 49429, 49532, 49947);
-- Dwarven Mailbox (4)
DELETE FROM `gameobject` WHERE `guid` IN (7197, 7999, 11824, 46048);
-- G_Pumpkin_01 (4)
DELETE FROM `gameobject` WHERE `guid` IN (58153, 58307, 58308, 58309);
-- G_Pumpkin_02 (4)
DELETE FROM `gameobject` WHERE `guid` IN (58733, 58734, 58735, 58736);
-- G_Pumpkin_03 (4)
DELETE FROM `gameobject` WHERE `guid` IN (58913, 59154, 59155, 59156);
-- G_Ghost_01 (3)
DELETE FROM `gameobject` WHERE `guid` IN (37612, 37613, 37614);
-- Gloom Weed (3): Gordo picks the other one of each pair, which is not in the pool
DELETE FROM `gameobject` WHERE `guid` IN (45241, 45275, 45284);
DELETE FROM `pool_gameobject` WHERE `guid` IN (45241, 45275, 45284);
-- Harvest Fruit (3)
DELETE FROM `gameobject` WHERE `guid` IN (31393, 31969, 35788);
-- Mechanical Mailbox (3)
DELETE FROM `gameobject` WHERE `guid` IN (7848, 21841, 48996);
-- World AZEROTH ELWYNN PASSIVEDOODADS DETAIL ElwynnGrass01.mdx (3)
DELETE FROM `gameobject` WHERE `guid` IN (5000376, 5000380, 5000396);
-- Carved Mailbox (2)
DELETE FROM `gameobject` WHERE `guid` IN (22201, 33339);
-- Harvest Fish (2)
DELETE FROM `gameobject` WHERE `guid` IN (31965, 35779);
-- World GENERIC HUMAN PASSIVE DOODADS CargoBoxes DeadMineCargoBoxes.mdx (2)
DELETE FROM `gameobject` WHERE `guid` IN (4012374, 4012526);
-- World GENERIC HUMAN PASSIVE DOODADS WEAPONS&ARMOR orcArrow.mdx (2)
DELETE FROM `gameobject` WHERE `guid` IN (4012384, 4012536);
-- World GENERIC ORC PASSIVE DOODADS JARS JarOrc02.mdx (2)
DELETE FROM `gameobject` WHERE `guid` IN (5000847, 5000903);
-- World GENERIC ORC PASSIVE DOODADS JARS JarOrc03.mdx (2)
DELETE FROM `gameobject` WHERE `guid` IN (5000845, 5000901);
-- World GENERIC ORC PASSIVE DOODADS JARS JarOrc05.mdx (2)
DELETE FROM `gameobject` WHERE `guid` IN (5000849, 5000907);
-- World GENERIC PASSIVEDOODADS WEAPONS SkullClub01.mdx (2)
DELETE FROM `gameobject` WHERE `guid` IN (5000837, 5000839);
-- Brannol's Sewing Kit (1)
DELETE FROM `gameobject` WHERE `guid` IN (4004054);
-- G_CandyBucket_01 (1)
DELETE FROM `gameobject` WHERE `guid` IN (37711);
-- G_HangingSkeleton_01 (1)
DELETE FROM `gameobject` WHERE `guid` IN (37476);
-- Gardening Zone Check (1)
DELETE FROM `gameobject` WHERE `guid` IN (4003209);
-- Ghost Gate (1)
DELETE FROM `gameobject` WHERE `guid` IN (5021141);
-- Harvest Boar (1)
DELETE FROM `gameobject` WHERE `guid` IN (31391);
-- Little Bush 2 (1)
DELETE FROM `gameobject` WHERE `guid` IN (4002522);
-- Oily Blackmouth School (1)
DELETE FROM `gameobject` WHERE `guid` IN (5012886);
-- Pile of Wood (1)
DELETE FROM `gameobject` WHERE `guid` IN (3998765);
-- Solutions To Arcane Resonance (1)
DELETE FROM `gameobject` WHERE `guid` IN (5039025);
-- World AZEROTH KARAZAHN PASSIVEDOODADS KarazahnWebs KarazahnWeb02.mdx (1)
DELETE FROM `gameobject` WHERE `guid` IN (4013127);
-- World GENERIC HUMAN PASSIVE DOODADS GunShop GunShopMortarShell.mdx (1)
DELETE FROM `gameobject` WHERE `guid` IN (5014739);
-- World GENERIC ORC PASSIVE DOODADS BARRELSANDCRATES OrcBarrel04.mdx (1)
DELETE FROM `gameobject` WHERE `guid` IN (5000913);
-- World GENERIC ORC PASSIVE DOODADS BARRELSANDCRATES OrcCrateBroken01.mdx (1)
DELETE FROM `gameobject` WHERE `guid` IN (5000927);
-- World GENERIC ORC PASSIVE DOODADS Blankets MarketBlanket01.mdx (1)
DELETE FROM `gameobject` WHERE `guid` IN (5000897);
-- World GENERIC ORC PASSIVE DOODADS Bongs HookahBong01.mdx (1)
DELETE FROM `gameobject` WHERE `guid` IN (5000899);
-- World GENERIC ORC PASSIVE DOODADS JARS JarOrc04.mdx (1)
DELETE FROM `gameobject` WHERE `guid` IN (5000905);
-- World GENERIC ORC PASSIVE DOODADS JARS JarOrc06.mdx (1)
DELETE FROM `gameobject` WHERE `guid` IN (5000909);
-- World GENERIC ORC PASSIVE DOODADS Tables OrcTable01.mdx (1)
DELETE FROM `gameobject` WHERE `guid` IN (5000923);
-- World GENERIC ORC PASSIVE DOODADS Tailoring Spools OrcSpoolOrange.mdx (1)
DELETE FROM `gameobject` WHERE `guid` IN (5000881);
-- World GENERIC ORC PASSIVE DOODADS VOODOOSTUFF VoodooDrum01.mdx (1)
DELETE FROM `gameobject` WHERE `guid` IN (5000851);
-- World GENERIC ORC PASSIVE DOODADS VOODOOSTUFF VoodooDrum03.mdx (1)
DELETE FROM `gameobject` WHERE `guid` IN (5000857);
-- World GENERIC PASSIVEDOODADS LIGHTS GeneralTorch01.mdx (1)
DELETE FROM `gameobject` WHERE `guid` IN (5000975);

-- Their game event rows.
DELETE FROM `game_event_gameobject` WHERE `guid` IN (7197, 7848, 7999, 11824, 12634, 13770, 14131, 15866, 16510, 16541, 17022, 17424, 21841, 22201);
DELETE FROM `game_event_gameobject` WHERE `guid` IN (24846, 25478, 26784, 27594, 29133, 29134, 29135, 29140, 29141, 29143, 29144);
DELETE FROM `game_event_gameobject` WHERE `guid` IN (29145, 29146, 29160, 29163, 29164, 29165, 29169, 29170, 29177, 29179, 29182, 29183, 29365, 29371);
DELETE FROM `game_event_gameobject` WHERE `guid` IN (29373, 29374, 29377, 29378, 29380, 29381, 29383, 29385, 29386, 29388, 29389, 29390, 29395, 29397);
DELETE FROM `game_event_gameobject` WHERE `guid` IN (29399, 29400, 29401, 29402, 29404, 29405, 29406, 29407, 29408, 29409, 29411, 29412, 29413, 29414);
DELETE FROM `game_event_gameobject` WHERE `guid` IN (29415, 29416, 29417, 29418, 29419, 29420, 29421, 29422, 29423, 31229, 31230, 31248, 31249, 31391);
DELETE FROM `game_event_gameobject` WHERE `guid` IN (31393, 31684, 31896, 31897, 31899, 31900, 31901, 31902, 31903, 31905, 31906, 31907, 31965, 31969);
DELETE FROM `game_event_gameobject` WHERE `guid` IN (32101, 32540, 33339, 33370, 35779, 35788, 37476, 37612, 37613, 37614, 37711, 39149, 39278, 39279);
DELETE FROM `game_event_gameobject` WHERE `guid` IN (39280, 39281, 39282, 39283, 39284, 39285, 39286, 39287, 39288, 39690, 39691, 39692, 39693, 39694);
DELETE FROM `game_event_gameobject` WHERE `guid` IN (39695, 39696, 39697, 39698, 42497, 43045, 43046, 43053, 43054, 43078, 43079, 43482, 43484, 43486);
DELETE FROM `game_event_gameobject` WHERE `guid` IN (43487, 43518, 43519, 43520, 43521, 43522, 43524, 43525, 44775, 46048, 47829, 48629, 48996, 49216);
DELETE FROM `game_event_gameobject` WHERE `guid` IN (49217, 49429, 49532, 49947, 50044, 58153, 58307, 58308, 58309, 58733, 58734, 58735, 58736, 58913);
DELETE FROM `game_event_gameobject` WHERE `guid` IN (59154, 59155, 59156, 72611, 3998765, 4002522, 4003209, 4004054, 4012374, 4012384, 4012526, 4012536, 4013127, 5000376);
DELETE FROM `game_event_gameobject` WHERE `guid` IN (5000380, 5000396, 5000837, 5000839, 5000845, 5000847, 5000849, 5000851, 5000857, 5000881, 5000897, 5000899, 5000901, 5000903);
DELETE FROM `game_event_gameobject` WHERE `guid` IN (5000905, 5000907, 5000909, 5000913, 5000923, 5000927, 5000975, 5008159, 5008222, 5008223, 5008224, 5008225, 5008226, 5008227);
DELETE FROM `game_event_gameobject` WHERE `guid` IN (5008301, 5008358, 5012886, 5014739, 5021141, 5039025);

-- Tower of Karazhan: the Royal Seal Letter and the plaque of Arc'Tiras' study were placed again on 2026-12-28
-- (4002010, 4002011) without removing the first, higher ones.
DELETE FROM `gameobject` WHERE `guid` IN (4001953, 4001954) AND `id` IN (2020194, 2020195);

-- Sunken Temple: each statue has three traps in one place. Two followed VMaNGOS's corrected place, the third did not.
UPDATE `gameobject` a JOIN `gameobject` b ON b.`guid` = a.`guid` + 1 AND b.`id` = 177484
  SET a.`position_x` = b.`position_x`, a.`position_y` = b.`position_y`, a.`position_z` = b.`position_z`
  WHERE a.`guid` IN (315020, 315023, 315026, 315029, 315032, 315035) AND a.`id` = 148837;

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
