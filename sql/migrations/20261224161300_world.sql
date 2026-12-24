DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20261224161300');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20261224161300');
-- Add your query below.


-- turtle-dump: on top
-- Texts of the original game: say or yell, language and gestures as in VMaNGOS.
-- TortoiseWoW's world has 105 texts whose chat type, language or gesture is still
-- that of 2019, was lost, or sits in the second gesture's column, so that the
-- speaker nods twice or not at all: the Zandalar prisoner's scene, Krang
-- Stonehoof's lesson, the Wickerman, Onyxia's yells, the war effort's heralds.
-- Its one deliberate change, the zone yell 9034, stays.

UPDATE `broadcast_text` SET `chat_type` = 1 WHERE `entry` IN (197, 199, 3475, 3743, 4504, 4505, 4506, 4507, 5522, 5523, 8286, 8287, 8461, 8650, 8651, 11268,
    11430, 11527, 11528, 11540, 11541);
UPDATE `broadcast_text` SET `emote_id1` = 1 WHERE `entry` IN (845, 846, 847, 849, 850, 851, 890, 1356, 1357, 1756, 10307, 10308, 10309, 11500);
UPDATE `broadcast_text` SET `emote_id2` = 0 WHERE `entry` IN (534, 535, 536, 537, 538, 539, 10662, 10664);
UPDATE `broadcast_text` SET `language_id` = 14, `emote_id1` = 6 WHERE `entry` IN (10310, 10312, 10313, 10317, 10326, 10328, 10330, 10331);
UPDATE `broadcast_text` SET `emote_id1` = 1, `emote_id2` = 0 WHERE `entry` IN (6005, 6020, 6091, 6100, 10663, 10666);
UPDATE `broadcast_text` SET `chat_type` = 6 WHERE `entry` IN (9425, 10608, 10609, 10610, 11427, 11432);
UPDATE `broadcast_text` SET `language_id` = 14, `emote_id1` = 1 WHERE `entry` IN (10316, 10318, 10319, 10323, 10324, 10325);
UPDATE `broadcast_text` SET `emote_id1` = 5, `emote_id2` = 0 WHERE `entry` IN (5967, 5968, 6025, 10665);
UPDATE `broadcast_text` SET `emote_id1` = 21, `emote_id2` = 0 WHERE `entry` IN (6072, 6073, 6074, 6098);
UPDATE `broadcast_text` SET `language_id` = 14, `emote_id1` = 5 WHERE `entry` IN (10311, 10327, 10334);
UPDATE `broadcast_text` SET `chat_type` = 7 WHERE `entry` IN (11424, 11425, 11426);
UPDATE `broadcast_text` SET `language_id` = 1 WHERE `entry` IN (982, 983);
UPDATE `broadcast_text` SET `emote_id1` = 5 WHERE `entry` IN (1489, 10306);
UPDATE `broadcast_text` SET `chat_type` = 4 WHERE `entry` IN (4717, 4718);
UPDATE `broadcast_text` SET `emote_id1` = 11 WHERE `entry` IN (10315, 10321);
UPDATE `broadcast_text` SET `emote_id1` = 113 WHERE `entry` = 1242;
UPDATE `broadcast_text` SET `chat_type` = 2, `language_id` = 7 WHERE `entry` = 1285;
UPDATE `broadcast_text` SET `emote_id1` = 25 WHERE `entry` = 1483;
UPDATE `broadcast_text` SET `emote_id1` = 3 WHERE `entry` = 3988;
UPDATE `broadcast_text` SET `emote_id1` = 22 WHERE `entry` = 4365;
UPDATE `broadcast_text` SET `emote_id1` = 25, `emote_id2` = 0 WHERE `entry` = 5966;
UPDATE `broadcast_text` SET `emote_id1` = 2, `emote_id2` = 0 WHERE `entry` = 6099;
UPDATE `broadcast_text` SET `chat_type` = 1, `emote_id1` = 254 WHERE `entry` = 8288;
UPDATE `broadcast_text` SET `chat_type` = 1, `emote_id1` = 293 WHERE `entry` = 8290;
UPDATE `broadcast_text` SET `language_id` = 14, `emote_id1` = 15 WHERE `entry` = 10314;
UPDATE `broadcast_text` SET `language_id` = 14 WHERE `entry` = 10320;
UPDATE `broadcast_text` SET `language_id` = 14, `emote_id1` = 25 WHERE `entry` = 10322;
UPDATE `broadcast_text` SET `language_id` = 14, `emote_id1` = 11 WHERE `entry` = 10333;
UPDATE `broadcast_text` SET `emote_id1` = 15, `emote_id2` = 0 WHERE `entry` = 10667;

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
