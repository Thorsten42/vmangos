DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20261225052500');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20261225052500');
-- Add your query below.


-- turtle-dump: on top
-- Six texts of the original game whose number TortoiseWoW gave to a line of one
-- of its own people, so the original speaker said that line too: the Disciple of
-- Naralex, the hunter trainers Jen'shan and Xor'juul, Alanna Raveneye, Rhiannon
-- Davis, the Lore Keeper of Norgannon and the elders who send you to Elder Snowcrown.
-- TortoiseWoW's lines get numbers of their own, the original ones come back.

INSERT INTO `broadcast_text` (`entry`, `male_text`, `female_text`, `chat_type`, `sound_id`, `language_id`, `emote_id1`, `emote_id2`, `emote_id3`, `emote_delay1`, `emote_delay2`, `emote_delay3`) SELECT 9200001, `male_text`, `female_text`, `chat_type`, `sound_id`, `language_id`, `emote_id1`, `emote_id2`, `emote_id3`, `emote_delay1`, `emote_delay2`, `emote_delay3` FROM `broadcast_text` WHERE `entry` = 1255;
INSERT INTO `broadcast_text` (`entry`, `male_text`, `female_text`, `chat_type`, `sound_id`, `language_id`, `emote_id1`, `emote_id2`, `emote_id3`, `emote_delay1`, `emote_delay2`, `emote_delay3`) SELECT 9200002, `male_text`, `female_text`, `chat_type`, `sound_id`, `language_id`, `emote_id1`, `emote_id2`, `emote_id3`, `emote_delay1`, `emote_delay2`, `emote_delay3` FROM `broadcast_text` WHERE `entry` = 3191;
INSERT INTO `broadcast_text` (`entry`, `male_text`, `female_text`, `chat_type`, `sound_id`, `language_id`, `emote_id1`, `emote_id2`, `emote_id3`, `emote_delay1`, `emote_delay2`, `emote_delay3`) SELECT 9200003, `male_text`, `female_text`, `chat_type`, `sound_id`, `language_id`, `emote_id1`, `emote_id2`, `emote_id3`, `emote_delay1`, `emote_delay2`, `emote_delay3` FROM `broadcast_text` WHERE `entry` = 7656;
INSERT INTO `broadcast_text` (`entry`, `male_text`, `female_text`, `chat_type`, `sound_id`, `language_id`, `emote_id1`, `emote_id2`, `emote_id3`, `emote_delay1`, `emote_delay2`, `emote_delay3`) SELECT 9200004, `male_text`, `female_text`, `chat_type`, `sound_id`, `language_id`, `emote_id1`, `emote_id2`, `emote_id3`, `emote_delay1`, `emote_delay2`, `emote_delay3` FROM `broadcast_text` WHERE `entry` = 7878;
INSERT INTO `broadcast_text` (`entry`, `male_text`, `female_text`, `chat_type`, `sound_id`, `language_id`, `emote_id1`, `emote_id2`, `emote_id3`, `emote_delay1`, `emote_delay2`, `emote_delay3`) SELECT 9200005, `male_text`, `female_text`, `chat_type`, `sound_id`, `language_id`, `emote_id1`, `emote_id2`, `emote_id3`, `emote_delay1`, `emote_delay2`, `emote_delay3` FROM `broadcast_text` WHERE `entry` = 8176;
INSERT INTO `broadcast_text` (`entry`, `male_text`, `female_text`, `chat_type`, `sound_id`, `language_id`, `emote_id1`, `emote_id2`, `emote_id3`, `emote_delay1`, `emote_delay2`, `emote_delay3`) SELECT 9200006, `male_text`, `female_text`, `chat_type`, `sound_id`, `language_id`, `emote_id1`, `emote_id2`, `emote_id3`, `emote_delay1`, `emote_delay2`, `emote_delay3` FROM `broadcast_text` WHERE `entry` = 11500;

UPDATE `broadcast_text` SET `male_text` = 'I must make the necessary preparations before the awakening ritual can begin. You must protect me!', `female_text` = '', `chat_type` = 0, `sound_id` = 0, `language_id` = 0, `emote_id1` = 0, `emote_id2` = 0, `emote_id3` = 0, `emote_delay1` = 0, `emote_delay2` = 0, `emote_delay3` = 0 WHERE `entry` = 1255;
UPDATE `broadcast_text` SET `male_text` = 'What is a "resilient foundation of construction"?', `female_text` = 'What is a "resilient foundation of construction"?', `chat_type` = 0, `sound_id` = 0, `language_id` = 0, `emote_id1` = 0, `emote_id2` = 0, `emote_id3` = 0, `emote_delay1` = 0, `emote_delay2` = 0, `emote_delay3` = 0 WHERE `entry` = 3191;
UPDATE `broadcast_text` SET `male_text` = 'Hey mon, you be needin'' to head on over to da $c trainer.', `female_text` = 'Hey mon, you be needin'' to head on over to da $c trainer.', `chat_type` = 0, `sound_id` = 0, `language_id` = 0, `emote_id1` = 0, `emote_id2` = 0, `emote_id3` = 0, `emote_delay1` = 0, `emote_delay2` = 0, `emote_delay3` = 0 WHERE `entry` = 7656;
UPDATE `broadcast_text` SET `male_text` = '', `female_text` = 'You have truly excelled in your knowledge of enchanting. There is much more to learn, if you are willing. Speak to Taladan, in the Craftsmen''s Terrace in Darnassus.', `chat_type` = 0, `sound_id` = 0, `language_id` = 0, `emote_id1` = 0, `emote_id2` = 0, `emote_id3` = 0, `emote_delay1` = 0, `emote_delay2` = 0, `emote_delay3` = 0 WHERE `entry` = 7878;
UPDATE `broadcast_text` SET `male_text` = '', `female_text` = 'Tailoring can come in very handy. I once had to sew my arm back on.', `chat_type` = 0, `sound_id` = 0, `language_id` = 0, `emote_id1` = 0, `emote_id2` = 0, `emote_id3` = 0, `emote_delay1` = 0, `emote_delay2` = 0, `emote_delay3` = 0 WHERE `entry` = 8176;
UPDATE `broadcast_text` SET `male_text` = 'Elder Snowcrown can be found in Light''s Hope Chapel in the Eastern Plaguelands.', `female_text` = 'Elder Snowcrown can be found in Light''s Hope Chapel in the Eastern Plaguelands.', `chat_type` = 0, `sound_id` = 0, `language_id` = 0, `emote_id1` = 1, `emote_id2` = 0, `emote_id3` = 0, `emote_delay1` = 0, `emote_delay2` = 0, `emote_delay3` = 0 WHERE `entry` = 11500;

UPDATE `npc_text` SET `BroadcastTextID0` = 9200001 WHERE `ID` = 1255 AND `BroadcastTextID0` = 1255;
UPDATE `npc_text` SET `BroadcastTextID0` = 9200002 WHERE `ID` = 3191 AND `BroadcastTextID0` = 3191;
UPDATE `npc_text` SET `BroadcastTextID0` = 9200004 WHERE `ID` = 7878 AND `BroadcastTextID0` = 7878;
UPDATE `npc_text` SET `BroadcastTextID0` = 9200005 WHERE `ID` = 8176 AND `BroadcastTextID0` = 8176;
UPDATE `npc_text` SET `BroadcastTextID0` = 9200006 WHERE `ID` = 11500 AND `BroadcastTextID0` = 11500;

-- Menu 4013 belongs to TortoiseWoW's goblin trainers too and keeps their line.
INSERT INTO `npc_text` (`ID`, `BroadcastTextID0`, `Probability0`) VALUES (8191862, 9200003, 1);
UPDATE `gossip_menu` SET `text_id` = 8191862 WHERE `entry` = 4013 AND `text_id` = 5004;
-- Xor'juul greets hunters and others differently, like Jen'shan.
DELETE FROM `gossip_menu` WHERE `entry` = 4506;
INSERT INTO `gossip_menu` (`entry`, `text_id`, `script_id`, `condition_id`) VALUES
(4506, 4987, 0, 96),
(4506, 5004, 0, 97);

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
