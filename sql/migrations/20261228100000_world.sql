DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20261228100000');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20261228100000');
-- Add your query below.


-- turtle-dump: on top
-- Tower of Karazhan (map 814): the way in and to Outland as in the original raid, with the key and
-- the Scepter of Medivh, and the hunt for the Gemstone of Zhan that the scepter needs. The original's
-- map has the places of the objects; heights and facings follow the building.

-- The door asks for the Upper Karazhan Tower Key.
DELETE FROM `conditions` WHERE `condition_entry` = 61234;
INSERT INTO `conditions` (`condition_entry`, `type`, `value1`, `value2`, `value3`, `value4`, `flags`) VALUES (61234, 2, 61234, 1, 0, 0, 0);
UPDATE `areatrigger_teleport` SET `required_condition` = 61234, `message` = 'You must be at least level 60 and have the Upper Karazhan Tower Key to enter.' WHERE `id` = 5340;

-- Texts of the orb, the hunt, the Dysfunctional Curator and Pa'dal.
DELETE FROM `broadcast_text` WHERE `entry` BETWEEN 9200007 AND 9200045;
INSERT INTO `broadcast_text` (`entry`, `male_text`, `female_text`) VALUES
(9200007, 'The orb swirls with dark and foul magic. All around the fabric of reality is being broken. It is obvious the power of this artifact has been left to linger far too long.', 'The orb swirls with dark and foul magic. All around the fabric of reality is being broken. It is obvious the power of this artifact has been left to linger far too long.'),
(9200008, 'Place Medivh''s Scepter against the Translocation Orb.', 'Place Medivh''s Scepter against the Translocation Orb.'),
(9200010, 'This wardrobe has hints of vandalism.', 'This wardrobe has hints of vandalism.'),
(9200011, 'Unlock the wardrobe with the rusty key.', 'Unlock the wardrobe with the rusty key.'),
(9200012, 'Perhaps this coat could keep you warm?', 'Perhaps this coat could keep you warm?'),
(9200013, 'How lovely! This coat is masterfully crafted, just look at the fur and almost invisible seams. Thank you very much, really! Do you intend to stay a bit longer at the Master''s tower? Perhaps you''d like to give this book a read here; I''ve found it to be quite entertaining while I tried to warm myself up.', 'How lovely! This coat is masterfully crafted, just look at the fur and almost invisible seams. Thank you very much, really! Do you intend to stay a bit longer at the Master''s tower? Perhaps you''d like to give this book a read here; I''ve found it to be quite entertaining while I tried to warm myself up.'),
(9200014, 'A movable pedestal.', 'A movable pedestal.'),
(9200015, 'Place the heavy book on the pedestal and unlock a secret.', 'Place the heavy book on the pedestal and unlock a secret.'),
(9200016, 'I have this magnifying glass, could it be of use to you?', 'I have this magnifying glass, could it be of use to you?'),
(9200017, 'What an artisanal wonder you bring to me. You are in my debt, good servant. Now I can study Medivh''s extensive library in peace. While you are here, could you dispose of this piece of rock I found between your master''s books? It''d be a tragedy if someone tripped on it.', 'What an artisanal wonder you bring to me. You are in my debt, good servant. Now I can study Medivh''s extensive library in peace. While you are here, could you dispose of this piece of rock I found between your master''s books? It''d be a tragedy if someone tripped on it.'),
(9200018, 'An ordinary fruit bowl, albeit a bit empty.', 'An ordinary fruit bowl, albeit a bit empty.'),
(9200019, 'Rearrange the bowl with the Tel''Abim banana.', 'Rearrange the bowl with the Tel''Abim banana.'),
(9200020, 'The fire isn''t particularly hot.', 'The fire isn''t particularly hot.'),
(9200021, 'Light the firewood just a bit more.', 'Light the firewood just a bit more.'),
(9200022, 'Lady, is this the ring you''re missing?', 'Lady, is this the ring you''re missing?'),
(9200023, 'Oh! Yes, absolutely! I''ve been looking everywhere for it. I''m telling you, you have to watch your step and back here. Just earlier I saw a most dubious character fiddle with the paintings in Medivh''s Chambers! Here, take this knife, caution is life''s closest friend.', 'Oh! Yes, absolutely! I''ve been looking everywhere for it. I''m telling you, you have to watch your step and back here. Just earlier I saw a most dubious character fiddle with the paintings in Medivh''s Chambers! Here, take this knife, caution is life''s closest friend.'),
(9200024, 'An ordinary painting. Its eyes seem to follow you.', 'An ordinary painting. Its eyes seem to follow you.'),
(9200025, 'There is something hidden behind the painting. <Cut away the fabric.>', 'There is something hidden behind the painting. <Cut away the fabric.>'),
(9200026, 'Is this what you''re looking for?', 'Is this what you''re looking for?'),
(9200027, 'The ignition key! Where in all of Azeroth did you find it? I''ve been looking all over for it, thank you so very much! You''ve helped me tremendously, really. While you are here, I''ve found this tiny silver key. Perhaps someone dropped it and is now completely frantic! Could you take it and help them too?', 'The ignition key! Where in all of Azeroth did you find it? I''ve been looking all over for it, thank you so very much! You''ve helped me tremendously, really. While you are here, I''ve found this tiny silver key. Perhaps someone dropped it and is now completely frantic! Could you take it and help them too?'),
(9200028, 'A miniscule lock embellishes the lid.', 'A miniscule lock embellishes the lid.'),
(9200029, 'Unlock the chest with utmost caution.', 'Unlock the chest with utmost caution.'),
(9200030, 'I''ll take you up on that offer!', 'I''ll take you up on that offer!'),
(9200031, 'Ah! What a uniquely sweet taste, Stormwind''s wine is still the best there is. Thank you very much for that excellent toast, have these here as my token of gratitude - a delicacy from my village!', 'Ah! What a uniquely sweet taste, Stormwind''s wine is still the best there is. Thank you very much for that excellent toast, have these here as my token of gratitude - a delicacy from my village!'),
(9200032, 'An imposing statue, almost terrifying.', 'An imposing statue, almost terrifying.'),
(9200033, 'There is a tooth missing in its jaw. <Place the Stone Tooth inside.>', 'There is a tooth missing in its jaw. <Place the Stone Tooth inside.>'),
(9200034, '<He looks distressed.>', '<He looks distressed.>'),
(9200035, 'Feed the foul eggs to the gryphon and make him vomit.', 'Feed the foul eggs to the gryphon and make him vomit.'),
(9200036, '<The defective automaton twitches in an erratic rhythm. Doubtful he''d be useful for anything anymore.>', '<The defective automaton twitches in an erratic rhythm. Doubtful he''d be useful for anything anymore.>'),
(9200040, 'I have defeated Kruul, Highlord of the Burning Legion, and put his terror to an end.', 'I have defeated Kruul, Highlord of the Burning Legion, and put his terror to an end.'),
(9200041, 'I have braved outland, and have defeated the corrupted leader of the Draenei.', 'I have braved outland, and have defeated the corrupted leader of the Draenei.'),
(9200042, 'The drifting echo of Medivh''s spirit has been put to rest.', 'The drifting echo of Medivh''s spirit has been put to rest.'),
(9200043, 'The unstable ley-lines within Karazhan have been eased, for now.', 'The unstable ley-lines within Karazhan have been eased, for now.'),
(9200044, 'I have purged the Blue Dragonflights influence on the tower.', 'I have purged the Blue Dragonflights influence on the tower.'),
(9200045, 'I have defeated the worgen keeper.', 'I have defeated the worgen keeper.');
DELETE FROM `npc_text` WHERE `ID` BETWEEN 9200007 AND 9200045;
INSERT INTO `npc_text` (`ID`, `BroadcastTextID0`, `Probability0`) VALUES
(9200007, 9200007, 1),
(9200010, 9200010, 1),
(9200013, 9200013, 1),
(9200014, 9200014, 1),
(9200017, 9200017, 1),
(9200018, 9200018, 1),
(9200020, 9200020, 1),
(9200023, 9200023, 1),
(9200024, 9200024, 1),
(9200027, 9200027, 1),
(9200028, 9200028, 1),
(9200031, 9200031, 1),
(9200032, 9200032, 1),
(9200034, 9200034, 1),
(9200036, 9200036, 1);

-- The hunt.
UPDATE `creature_template` SET `script_name` = 'npc_gemstone_of_zhan' WHERE `entry` IN (61997, 61999, 62001, 62002, 62003, 62079);
UPDATE `gameobject_template` SET `script_name` = 'go_gemstone_of_zhan' WHERE `entry` IN (2020117, 2020118, 2020119, 2020120, 2020121, 2020122, 2020123);
-- Its model is a floor plate of Ahn'Qiraj, 40 yards wide (size estimated).
UPDATE `gameobject_template` SET `size` = 0.1 WHERE `entry` = 2020121;
UPDATE `gameobject` SET `orientation` = -0.9076, `rotation2` = -0.438371, `rotation3` = 0.898794 WHERE `guid` = 4001952;
DELETE FROM `gameobject` WHERE `guid` BETWEEN 4002001 AND 4002011;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecsmin`, `spawntimesecsmax`, `animprogress`, `state`) VALUES
(4002001, 2020117, 814, -11044.6, -1968.1, 250.92, 0.0000, 0, 0, 0.000000, 1.000000, 180, 180, 100, 1), -- Half-empty Fruitbowl, on the table in Medivh's Chambers
(4002002, 2020118, 814, -11057.45, -1944, 234.7, -2.4784, 0, 0, -0.945519, 0.325568, 180, 180, 100, 1), -- Ordinary Painting
(4002003, 2020119, 814, -11059.9, -1952.5, 293.6, 3.8048, 0, 0, 0.945519, -0.325568, 180, 180, 100, 1), -- Marble Lion Statue, at the top of the tower
(4002004, 2020121, 814, -11161.15, -1787.8, 136.05, -0.8901, 0, 0, -0.430511, 0.902585, 180, 180, 100, 1), -- Inconspicuous Pedestal
(4002005, 2020122, 814, -11284.46, -1764.59, 179.75, -1.0821, 0, 0, -0.515038, 0.857167, 180, 180, 100, 1), -- Tiny Chest
(4002006, 2020123, 814, -11072.6, -1943.4, 250.3, 0.0000, 0, 0, 0.000000, 1.000000, 180, 180, 100, 1), -- Cold Campfire
(4002007, 2020124, 814, -10982.23, -1897.24, 125.05, -0.9076, 0, 0, -0.438371, 0.898794, 180, 180, 100, 1), -- Abandoned Locker
(4002008, 2020125, 814, -11014.57, -1870.69, 165.95, -1.0647, 0, 0, -0.507538, 0.861629, 180, 180, 100, 1), -- Pedestal Plaque
(4002009, 2020187, 814, -11237.3, -1821.6, 223.95, 0.0000, 0, 0, 0.000000, 1.000000, 180, 180, 100, 1), -- Solutions To Arcane Resonance
(4002010, 2020194, 814, -11164.8, -1571.4, 279.62, 0.0000, 0, 0, 0.000000, 1.000000, 180, 180, 100, 1), -- Royal Seal Letter
(4002011, 2020195, 814, -11107.1, -1675.9, 278.25, 0.0000, 0, 0, 0.000000, 1.000000, 180, 180, 100, 1); -- Arc'Tiras - Study

-- Pa'dal and the Dysfunctional Curator.
UPDATE `creature_template` SET `script_name` = 'npc_padal' WHERE `entry` = 62030;
DELETE FROM `gossip_menu` WHERE `entry` = 62597;
INSERT INTO `gossip_menu` (`entry`, `text_id`) VALUES (62597, 9200036);
UPDATE `creature_template` SET `gossip_menu_id` = 62597 WHERE `entry` = 62597;

-- Manascale Suppressor: Summon Resonating Crystal, cast once in three logs (times estimated). While
-- the crystal stands, friends nearby are immune to all but arcane damage.
UPDATE `creature_spells` SET `spellId_3` = 52385, `probability_3` = 100, `castTarget_3` = 0, `delayInitialMin_3` = 20, `delayInitialMax_3` = 35, `delayRepeatMin_3` = 30, `delayRepeatMax_3` = 60 WHERE `entry` = 619430;
UPDATE `creature_template` SET `script_name` = 'npc_manascale_crystal' WHERE `entry` = 60061;
-- Its aura reaches a raid group, which creatures do not have: all friends instead.
DELETE FROM `spell_effect_mod` WHERE `Id` = 52384;
INSERT INTO `spell_effect_mod` (`Id`, `EffectIndex`, `Effect`, `Comment`) VALUES (52384, 0, 128, 'Resonation Immunity - Reach all friends');

-- Creatures that floated or stood in the floor.
UPDATE `creature` SET `position_z` = 17.65 WHERE `guid` = 2583698;
UPDATE `creature` SET `position_z` = 8.95 WHERE `guid` = 2583729;
UPDATE `creature` SET `position_z` = 9.9 WHERE `guid` = 2583732;
UPDATE `creature` SET `position_z` = 10.85 WHERE `guid` = 2583755;
UPDATE `creature` SET `position_z` = 8.95 WHERE `guid` = 2583767;
UPDATE `creature` SET `position_z` = 11.6 WHERE `guid` = 2583830;
UPDATE `creature` SET `position_z` = 13.25 WHERE `guid` = 2583831;
UPDATE `creature` SET `position_z` = 8.95 WHERE `guid` = 4001068;
UPDATE `creature` SET `position_z` = 10.85 WHERE `guid` = 4001071;
UPDATE `creature` SET `position_z` = 8.95 WHERE `guid` = 4001108;
UPDATE `creature` SET `position_z` = 167.6 WHERE `guid` = 4001135;
UPDATE `creature` SET `position_z` = 293.65 WHERE `guid` = 4001139;
UPDATE `creature` SET `position_z` = 201.35 WHERE `guid` = 4001145;
UPDATE `creature` SET `position_z` = 138.05 WHERE `guid` = 4001163;


-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
