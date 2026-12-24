DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20261224134900');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20261224134900');
-- Add your query below.


-- turtle-dump: on top
-- Quests whose goal nothing in TortoiseWoW's data gives credit for: the place, the
-- talk or the opponent is missing. The quests, their goals, objects, creatures
-- and spells are TortoiseWoW's own; how each scene runs follows the quest texts.
-- The lines written for them (ids 8100000 and up, 9100000 and up) are not the
-- original's.

-- Conditions
INSERT INTO `conditions` (`condition_entry`, `type`, `value1`, `value2`, `value3`, `value4`, `flags`) VALUES
(41397, 9, 41397, 1, 0, 0, 0),
(41398, 9, 41398, 1, 0, 0, 0),
(41547, 9, 41547, 1, 0, 0, 0),
(41649, 9, 41649, 1, 0, 0, 0),
(41962, 9, 41962, 1, 0, 0, 0),
(1700001, 2, 41450, 1, 0, 0, 0),
(1700002, -1, 41397, 1700001, 0, 0, 0),
(1700003, 2, 41449, 1, 0, 0, 1),
(1700004, -1, 41397, 1700003, 0, 0, 0),
(1700005, 4, 856, 0, 0, 0, 0),
(1700006, 9, 41398, 0, 0, 0, 0),
(1700007, -1, 1700005, 1700006, 0, 0, 0),
(1700008, -1, 41398, 1700005, 0, 0, 0),
(1700009, 1, 47410, 0, 0, 0, 0),
(1700010, -1, 41962, 1700009, 0, 0, 0),
(1700011, 8, 41861, 0, 0, 0, 0);

-- Texts
INSERT INTO `broadcast_text` (`entry`, `male_text`, `female_text`, `chat_type`, `sound_id`, `language_id`, `emote_id1`, `emote_id2`, `emote_id3`, `emote_delay1`, `emote_delay2`, `emote_delay3`) VALUES
(8141397, '<A green fire burns in the brazier. It gives off no warmth.>', '<A green fire burns in the brazier. It gives off no warmth.>', 0, 0, 0, 0, 0, 0, 0, 0, 0),
(8141547, '<The bark of the tree is dark red, and deep furrows run through it, as if a huge cat had sharpened its claws here.>', '<The bark of the tree is dark red, and deep furrows run through it, as if a huge cat had sharpened its claws here.>', 0, 0, 0, 0, 0, 0, 0, 0, 0),
(8141649, '<The box hums quietly. There is a red button and a green one, a slider and a big knob.>', '<The box hums quietly. There is a red button and a green one, a slider and a big knob.>', 0, 0, 0, 0, 0, 0, 0, 0, 0),
(8141962, '<The ancient looks out over the sea. Now and then his bark creaks and he rumbles something. Those may be words, but it is a language long forgotten.>', '<The ancient looks out over the sea. Now and then his bark creaks and he rumbles something. Those may be words, but it is a language long forgotten.>', 0, 0, 0, 0, 0, 0, 0, 0, 0),
(8151397, '<The spirit of a green dragon takes shape in the smoke. His eyes stay closed.>$B$BWho calls me out of my sleep? A mortal, wrapped in borrowed dreams. I was fond of your kind once.', '<The spirit of a green dragon takes shape in the smoke. His eyes stay closed.>$B$BWho calls me out of my sleep? A mortal, wrapped in borrowed dreams. I was fond of your kind once.', 0, 0, 0, 0, 0, 0, 0, 0, 0),
(8151649, '<The button clicks into place. Somewhere inside the box something starts to turn.>', '<The button clicks into place. Somewhere inside the box something starts to turn.>', 0, 0, 0, 0, 0, 0, 0, 0, 0),
(8151962, '<The rumble turns into words inside your head.>$B$BA small voice that I can understand... It has been a long time. What do you bring me, little one?', '<The rumble turns into words inside your head.>$B$BA small voice that I can understand... It has been a long time. What do you bring me, little one?', 0, 0, 0, 0, 0, 0, 0, 0, 0),
(8161397, 'Remulos... So the grandson of Malorne still worries about others. Tell him that I am well, and that the Nightmare has no hold on me.$B$BBut do not ask me for kindness, $c. I watched mortals fell the forests, tear the world apart and forget it all within a single life. I have seen enough.$B$BTake this stone, so that he believes you. And now let me sleep.', 'Remulos... So the grandson of Malorne still worries about others. Tell him that I am well, and that the Nightmare has no hold on me.$B$BBut do not ask me for kindness, $c. I watched mortals fell the forests, tear the world apart and forget it all within a single life. I have seen enough.$B$BTake this stone, so that he believes you. And now let me sleep.', 0, 0, 0, 0, 0, 0, 0, 0, 0),
(8161649, '<The hum becomes a loud crackle.>', '<The hum becomes a loud crackle.>', 0, 0, 0, 0, 0, 0, 0, 0, 0),
(8161962, '<The notes of the flute wake the ancient. He bends down and looks at the totem for a long time.>$B$BI know this stench. It is older than the great tree that the elves planted behind me. A demon has done this, one who serves the Lord of the Satyrs, and something else is with him, something that even I can\'t name.$B$BI have seen where he crept away to. Go to the isle of Tyrandas, to the ruined city of Elun\'aran. Under its temple the rock is hollow. Look there, little one, and take care.', '<The notes of the flute wake the ancient. He bends down and looks at the totem for a long time.>$B$BI know this stench. It is older than the great tree that the elves planted behind me. A demon has done this, one who serves the Lord of the Satyrs, and something else is with him, something that even I can\'t name.$B$BI have seen where he crept away to. Go to the isle of Tyrandas, to the ruined city of Elun\'aran. Under its temple the rock is hollow. Look there, little one, and take care.', 0, 0, 0, 0, 0, 0, 0, 0, 0),
(8171649, '<A distorted voice crackles out of the box.>$B$B"...testing, testing... Is this thing on? Listen up, Azeroth! You want to know what Zappo Zapblast really is? A thief and a windbag! Half of his brilliant ideas were never his. Enjoy the silence, Zappo. You earned it!"$B$B<Behind the voice you hear waves crashing on a beach, and now and then a shrill screech. Then there is only static.>', '<A distorted voice crackles out of the box.>$B$B"...testing, testing... Is this thing on? Listen up, Azeroth! You want to know what Zappo Zapblast really is? A thief and a windbag! Half of his brilliant ideas were never his. Enjoy the silence, Zappo. You earned it!"$B$B<Behind the voice you hear waves crashing on a beach, and now and then a shrill screech. Then there is only static.>', 0, 0, 0, 0, 0, 0, 0, 0, 0),
(8181649, '<There is nothing but static. The box clicks and everything jumps back to where it was.>', '<There is nothing but static. The box clicks and everything jumps back to where it was.>', 0, 0, 0, 0, 0, 0, 0, 0, 0),
(8191861, 'Deep in the Dream, eyes are upon you, $c. Tread lightly, and rest while you can.', 'Deep in the Dream, eyes are upon you, $c. Tread lightly, and rest while you can.', 0, 0, 0, 0, 0, 0, 0, 0, 0),
(9100001, '<Press the red button.>', '<Press the red button.>', 0, 0, 0, 0, 0, 0, 0, 0, 0),
(9100002, '<Press the green button.>', '<Press the green button.>', 0, 0, 0, 0, 0, 0, 0, 0, 0),
(9100003, '<Push the slider up.>', '<Push the slider up.>', 0, 0, 0, 0, 0, 0, 0, 0, 0),
(9100004, '<Pull the slider down.>', '<Pull the slider down.>', 0, 0, 0, 0, 0, 0, 0, 0, 0),
(9100005, '<Turn the knob to the left, all the way.>', '<Turn the knob to the left, all the way.>', 0, 0, 0, 0, 0, 0, 0, 0, 0),
(9100006, '<Turn the knob to the right, all the way.>', '<Turn the knob to the right, all the way.>', 0, 0, 0, 0, 0, 0, 0, 0, 0),
(9100007, '<Pay your respects to Eskhandar.>', '<Pay your respects to Eskhandar.>', 0, 0, 0, 0, 0, 0, 0, 0, 0),
(9100008, '<Throw the incense into the fire.>', '<Throw the incense into the fire.>', 0, 0, 0, 0, 0, 0, 0, 0, 0),
(9100009, 'Keeper Remulos sent me, Vithekus. He fears for you.', 'Keeper Remulos sent me, Vithekus. He fears for you.', 0, 0, 0, 0, 0, 0, 0, 0, 0),
(9100010, 'I would like to face your challenge once more, Rethevus.', 'I would like to face your challenge once more, Rethevus.', 0, 0, 0, 0, 0, 0, 0, 0, 0),
(9100011, '<Play the Flute of Spirits and show Fangorn the sealed totem.>', '<Play the Flute of Spirits and show Fangorn the sealed totem.>', 0, 0, 0, 0, 0, 0, 0, 0, 0),
(9100101, 'Elune, light of the night sky, hear my call! Wash the shadow from this scythe, and let it shine as it did on the day you gave it to us!', 'Elune, light of the night sky, hear my call! Wash the shadow from this scythe, and let it shine as it did on the day you gave it to us!', 0, 0, 0, 0, 0, 0, 0, 0, 0);
INSERT INTO `npc_text` (`ID`, `BroadcastTextID0`, `Probability0`) VALUES
(8141397, 8141397, 1),
(8141547, 8141547, 1),
(8141649, 8141649, 1),
(8141962, 8141962, 1),
(8151397, 8151397, 1),
(8151649, 8151649, 1),
(8151962, 8151962, 1),
(8161397, 8161397, 1),
(8161649, 8161649, 1),
(8161962, 8161962, 1),
(8171649, 8171649, 1),
(8181649, 8181649, 1),
(8191861, 8191861, 1);

-- Gossip windows and their options
INSERT INTO `gossip_menu` (`entry`, `text_id`, `script_id`, `condition_id`) VALUES
(8141397, 8141397, 0, 0),
(8141547, 8141547, 0, 0),
(8141649, 8141649, 0, 0),
(8141962, 8141962, 0, 0),
(8141962, 8151962, 0, 1700009),
(8151397, 8151397, 0, 0),
(8151649, 8151649, 0, 0),
(8161397, 8161397, 0, 0),
(8161649, 8161649, 0, 0),
(8161962, 8161962, 0, 0),
(8171649, 8171649, 0, 0),
(8181649, 8181649, 0, 0),
(8191861, 8191861, 0, 0);
INSERT INTO `gossip_menu_option` (`menu_id`, `id`, `option_icon`, `option_text`, `option_broadcast_text`, `option_id`, `npc_option_npcflag`, `action_menu_id`, `action_poi_id`, `action_script_id`, `box_coded`, `box_money`, `box_text`, `box_broadcast_text`, `condition_id`) VALUES
(8141397, 0, 0, '<Throw the incense into the fire.>', 9100008, 1, 1, -1, 0, 8141397, 0, 0, '', 0, 1700002),
(8141547, 0, 0, '<Pay your respects to Eskhandar.>', 9100007, 1, 1, -1, 0, 8141547, 0, 0, '', 0, 41547),
(8141649, 0, 0, '<Press the red button.>', 9100001, 1, 1, 8181649, 0, 0, 0, 0, '', 0, 41649),
(8141649, 1, 0, '<Press the green button.>', 9100002, 1, 1, 8151649, 0, 0, 0, 0, '', 0, 41649),
(8141962, 0, 0, '<Play the Flute of Spirits and show Fangorn the sealed totem.>', 9100011, 1, 1, 8161962, 0, 8161962, 0, 0, '', 0, 1700010),
(8151397, 0, 0, 'Keeper Remulos sent me, Vithekus. He fears for you.', 9100009, 1, 1, 8161397, 0, 8161397, 0, 0, '', 0, 1700004),
(8151649, 0, 0, '<Push the slider up.>', 9100003, 1, 1, 8181649, 0, 0, 0, 0, '', 0, 41649),
(8151649, 1, 0, '<Pull the slider down.>', 9100004, 1, 1, 8161649, 0, 0, 0, 0, '', 0, 41649),
(8161649, 0, 0, '<Turn the knob to the left, all the way.>', 9100005, 1, 1, 8171649, 0, 8171649, 0, 0, '', 0, 41649),
(8161649, 1, 0, '<Turn the knob to the right, all the way.>', 9100006, 1, 1, 8181649, 0, 0, 0, 0, '', 0, 41649),
(8191861, 0, 0, 'I would like to face your challenge once more, Rethevus.', 9100010, 1, 1, -1, 0, 8191861, 0, 0, '', 0, 1700011);
UPDATE `gameobject_template` SET `data3`=8141649 WHERE `entry`=2020166;
UPDATE `gameobject_template` SET `data3`=8141547 WHERE `entry`=2020133;
UPDATE `gameobject_template` SET `data3`=8141397 WHERE `entry`=2020130;
UPDATE `creature_template` SET `gossip_menu_id`=8151397 WHERE `entry`=62103;
UPDATE `creature_template` SET `gossip_menu_id`=8141962 WHERE `entry`=63102;

-- Scripts: gossip_scripts
INSERT INTO `gossip_scripts` (`id`, `delay`, `priority`, `command`, `datalong`, `datalong2`, `datalong3`, `datalong4`, `target_param1`, `target_param2`, `target_type`, `data_flags`, `dataint`, `dataint2`, `dataint3`, `dataint4`, `x`, `y`, `z`, `o`, `condition_id`, `comments`) VALUES
(8141397, 2, 0, 10, 62103, 180000, 1, 60, 0, 0, 0, 0, 4, 0, -1, 3, 1204, -4271, 229.9, 3.14, 0, 'The Eternal Sleeper - Summon Vithekus'),
(8141547, 1, 0, 10, 62112, 300000, 1, 100, 0, 0, 0, 0, 5, 0, 8, 4, -3331, 2398, 42.85, 0.04, 0, 'Legend of Eskhandar - Summon Spirit of Eskhandar'),
(8161397, 0, 0, 17, 41449, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'The Eternal Sleeper - Vithekus gives the Flickering Emerald Stone'),
(8161962, 0, 0, 8, 60088, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Fangorn, Lord of Eternity - Heard the Truth from Fangorn'),
(8171649, 0, 0, 8, 60069, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'The Everlook Broadcast Hijacking - Listened to the Recording'),
(8191861, 0, 0, 4, 147, 3, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'The Dreamer\'s Challenge again: Rethevus - Remove Quest Giver Flag'),
(8191861, 0, 0, 22, 168, 5, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'The Dreamer\'s Challenge again: Rethevus - Set Faction to Enemy'),
(8191861, 0, 0, 61, 41861, 600, 0, 0, 0, 0, 0, 0, 0, 0, 249, 8201861, 0, 0, 0, 0, 0, 'The Dreamer\'s Challenge again - Start Scripted Map Event'),
(8191861, 0, 0, 52, 5, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'The Dreamer\'s Challenge again: Rethevus - Make Unkillable'),
(8191861, 0, 0, 44, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'The Dreamer\'s Challenge again: Rethevus - Set Phase to 1'),
(8191861, 0, 5, 26, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'The Dreamer\'s Challenge again: Rethevus - Start Attack');

-- Scripts: generic_scripts
INSERT INTO `generic_scripts` (`id`, `delay`, `priority`, `command`, `datalong`, `datalong2`, `datalong3`, `datalong4`, `target_param1`, `target_param2`, `target_type`, `data_flags`, `dataint`, `dataint2`, `dataint3`, `dataint4`, `x`, `y`, `z`, `o`, `condition_id`, `comments`) VALUES
(8141398, 0, 0, 22, 495, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Under The Vibrant Moonlight - Malorne - Monsters can attack him'),
(8141861, 0, 0, 44, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'The Dreamer\'s Challenge Failed: Rethevus - Set Phase to 0'),
(8141861, 0, 0, 33, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'The Dreamer\'s Challenge Failed: Rethevus - Enter Evade Mode'),
(8141861, 0, 0, 22, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'The Dreamer\'s Challenge Failed: Rethevus - Restore Faction'),
(8141861, 0, 0, 4, 147, 3, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'The Dreamer\'s Challenge Failed: Rethevus - Add Quest Giver Flag'),
(8141861, 0, 0, 70, 41861, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'The Dreamer\'s Challenge Failed: Fail Quest'),
(8151398, 1, 0, 26, 0, 0, 0, 0, 62105, 150, 10, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Under The Vibrant Moonlight - Nightmare Pursuer - Attack Malorne'),
(8151861, 0, 0, 7, 41861, 60, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'The Dreamer\'s Challenge Completed: Complete Quest'),
(8161861, 1, 0, 28, 8, 0, 0, 0, 0, 0, 0, 4, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'The Dreamer\'s Challenge Completed: Rethevus - Kneel'),
(8161861, 3, 0, 62, 41861, 1, 0, 0, 0, 0, 0, 4, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'The Dreamer\'s Challenge Completed: Complete Map Event'),
(8161861, 8, 0, 28, 0, 0, 0, 0, 0, 0, 0, 4, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'The Dreamer\'s Challenge Completed: Rethevus - Stand Up'),
(8161861, 8, 0, 4, 46, 768, 2, 0, 0, 0, 0, 4, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'The Dreamer\'s Challenge Completed: Rethevus - Remove Passive Unit Flag'),
(8161861, 8, 0, 4, 147, 3, 1, 0, 0, 0, 0, 4, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'The Dreamer\'s Challenge Completed: Rethevus - Add Quest Giver Flag'),
(8161861, 8, 0, 44, 0, 0, 0, 0, 0, 0, 0, 4, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'The Dreamer\'s Challenge Completed: Rethevus - Set Phase to 0'),
(8201861, 0, 0, 44, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'The Dreamer\'s Challenge again Failed: Rethevus - Set Phase to 0'),
(8201861, 0, 0, 33, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'The Dreamer\'s Challenge again Failed: Rethevus - Enter Evade Mode'),
(8201861, 0, 0, 22, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'The Dreamer\'s Challenge again Failed: Rethevus - Restore Faction'),
(8201861, 0, 0, 4, 147, 3, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'The Dreamer\'s Challenge again Failed: Rethevus - Add Quest Giver Flag');

-- Scripts: quest_start_scripts
INSERT INTO `quest_start_scripts` (`id`, `delay`, `priority`, `command`, `datalong`, `datalong2`, `datalong3`, `datalong4`, `target_param1`, `target_param2`, `target_type`, `data_flags`, `dataint`, `dataint2`, `dataint3`, `dataint4`, `x`, `y`, `z`, `o`, `condition_id`, `comments`) VALUES
(41861, 0, 0, 4, 147, 3, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'The Dreamer\'s Challenge: Rethevus - Remove Quest Giver Flag'),
(41861, 0, 0, 22, 168, 5, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'The Dreamer\'s Challenge: Rethevus - Set Faction to Enemy'),
(41861, 0, 0, 61, 41861, 600, 0, 0, 0, 0, 0, 0, 0, 8151861, 249, 8141861, 0, 0, 0, 0, 0, 'The Dreamer\'s Challenge - Start Scripted Map Event'),
(41861, 0, 0, 52, 5, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'The Dreamer\'s Challenge: Rethevus - Make Unkillable'),
(41861, 0, 0, 44, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'The Dreamer\'s Challenge: Rethevus - Set Phase to 1'),
(41861, 0, 5, 26, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'The Dreamer\'s Challenge: Rethevus - Start Attack'),
(4174501, 0, 1, 15, 13236, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'The Power of the Goddess - Arch Druid Dreamwind - Cast Nature Channeling'),
(4174501, 0, 2, 4, 147, 3, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'The Power of the Goddess - Arch Druid Dreamwind - Remove NPC Flags'),
(4174501, 3, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 9100101, 0, 0, 0, 0, 0, 0, 0, 0, 'The Power of the Goddess - Arch Druid Dreamwind - Say Prayer'),
(4174501, 14, 0, 5, 0, 13236, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'The Power of the Goddess - Arch Druid Dreamwind - Stop Nature Channeling'),
(4174501, 14, 1, 15, 24171, 2, 0, 0, 0, 0, 0, 4, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'The Power of the Goddess - Arch Druid Dreamwind - Cast Resurrection Impact Visual'),
(4174501, 15, 0, 1, 4, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'The Power of the Goddess - Arch Druid Dreamwind - Emote Cheer'),
(4174501, 15, 1, 8, 60080, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'The Power of the Goddess - The Scythe of Elune cleansed'),
(4174501, 16, 0, 4, 147, 3, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'The Power of the Goddess - Arch Druid Dreamwind - Add NPC Flags');

-- Scripts: quest_end_scripts
INSERT INTO `quest_end_scripts` (`id`, `delay`, `priority`, `command`, `datalong`, `datalong2`, `datalong3`, `datalong4`, `target_param1`, `target_param2`, `target_type`, `data_flags`, `dataint`, `dataint2`, `dataint3`, `dataint4`, `x`, `y`, `z`, `o`, `condition_id`, `comments`) VALUES
(41963, 1, 0, 15, 47410, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Wisdom of Ten Thousand Years - Rabine Saturna - Cast Wisdom of Ten Thousand Years');

-- Scripts: spell_scripts
INSERT INTO `spell_scripts` (`id`, `delay`, `priority`, `command`, `datalong`, `datalong2`, `datalong3`, `datalong4`, `target_param1`, `target_param2`, `target_type`, `data_flags`, `dataint`, `dataint2`, `dataint3`, `dataint4`, `x`, `y`, `z`, `o`, `condition_id`, `comments`) VALUES
(51588, 1, 0, 10, 62105, 300000, 1, 150, 0, 0, 0, 0, 4, 8141398, -1, 3, -10361.5, -421.8, 64.65, 3.14, 1700007, 'Under The Vibrant Moonlight - Summon Malorne'),
(51588, 10, 0, 10, 62106, 240000, 1, 150, 0, 0, 0, 0, 5, 8151398, -1, 3, -10374.7, -433.8, 64.1, 0.74, 1700008, 'Under The Vibrant Moonlight - Summon Nightmare Pursuer');

-- Scripts: creature_ai_scripts
INSERT INTO `creature_ai_scripts` (`id`, `delay`, `priority`, `command`, `datalong`, `datalong2`, `datalong3`, `datalong4`, `target_param1`, `target_param2`, `target_type`, `data_flags`, `dataint`, `dataint2`, `dataint3`, `dataint4`, `x`, `y`, `z`, `o`, `condition_id`, `comments`) VALUES
(6210601, 0, 0, 8, 62106, 1, 0, 0, 100, 0, 25, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Nightmare Pursuer - Credit for Under The Vibrant Moonlight'),
(6274101, 0, 0, 4, 46, 768, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Rethevus - Add Passive Unit Flag'),
(6274101, 0, 0, 33, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Rethevus - Enter Evade Mode'),
(6274101, 0, 0, 69, 41861, 0, 0, 0, 0, 0, 0, 0, 0, -1, 0, 0, 0, 0, 0, 0, 0, 'Rethevus - Remove Fail Condition from Map Event for The Dreamer\'s Challenge'),
(6274102, 0, 0, 39, 8161861, 0, 0, 0, 0, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 0, 'Rethevus - Start Script');

-- Creature events
INSERT INTO `creature_ai_events` (`id`, `creature_id`, `condition_id`, `event_type`, `event_inverse_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `action1_script`, `action2_script`, `action3_script`, `comment`) VALUES
(6210601, 62106, 0, 6, 0, 100, 0, 0, 0, 0, 0, 6210601, 0, 0, 'Nightmare Pursuer - Credit for Under The Vibrant Moonlight on Death'),
(6274101, 62741, 0, 2, 1, 100, 0, 20, 1, 0, 0, 6274101, 0, 0, 'Rethevus - Complete The Dreamer\'s Challenge at 20% HP (Phase 1)'),
(6274102, 62741, 0, 21, 1, 100, 0, 0, 0, 0, 0, 6274102, 0, 0, 'Rethevus - End of The Dreamer\'s Challenge on Reached Home (Phase 1)');
UPDATE `creature_template` SET `ai_name`='EventAI' WHERE `entry` IN (62106, 62741);
UPDATE `creature_template` SET `gossip_menu_id`=8191861 WHERE `entry`=62741;

-- The Dreamer's Challenge is completed by its script, like A Rogue's Deal (590).
UPDATE `quest_template` SET `SpecialFlags`=`SpecialFlags` | 2, `StartScript`=41861, `EndText`='Mastered Rethevus\' Challenge', `ObjectiveText1`='' WHERE `entry`=41861;

-- Free Merchandise (41815): Grexx at Stormbreaker Point gives the quest and ends it.
INSERT INTO `creature_questrelation` (`id`, `quest`, `patch_min`, `patch_max`) VALUES (62571, 41815, 0, 10);
INSERT INTO `creature_involvedrelation` (`id`, `quest`, `patch_min`, `patch_max`) VALUES (62571, 41815, 0, 10);

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
