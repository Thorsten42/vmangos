DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20261227120000');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20261227120000');
-- Add your query below.


-- turtle-dump: on top
-- Timbermaw Hold (map 819), after the trash of a fourth run: Kronn's dream has portals and a world of its own.

-- The object and its look are in the client, only its use was missing. As a goober it can be clicked by everybody.
UPDATE `gameobject_template` SET `type` = 10, `script_name` = 'go_dimensional_portal' WHERE `entry` = 210287;
UPDATE `creature_template` SET `script_name` = 'npc_dreadful_miasma' WHERE `entry` = 57646;
UPDATE `creature_template` SET `script_name` = 'npc_invading_miasma' WHERE `entry` = 57647;

-- The Withermaw Totemic also puts up its totem, after 20 to 32 seconds. The repeat is estimated.
UPDATE `creature_spells` SET `spellId_2` = 52798, `probability_2` = 100, `castTarget_2` = 0, `delayInitialMin_2` = 20, `delayInitialMax_2` = 25, `delayRepeatMin_2` = 30, `delayRepeatMax_2` = 40 WHERE `entry` = 62873;

-- It stays where it was put.
UPDATE `creature_template` SET `static_flags1` = `static_flags1` | 256 WHERE `entry` = 62886;

-- The Withermaw Den Watcher curses everybody near once a fight lasts. Seen once complete, so the time is estimated.
DELETE FROM `creature_spells` WHERE `entry` = 62876;
INSERT INTO `creature_spells` (`entry`, `name`, `spellId_1`, `probability_1`, `castTarget_1`, `targetParam1_1`, `targetParam2_1`, `castFlags_1`, `delayInitialMin_1`, `delayInitialMax_1`, `delayRepeatMin_1`, `delayRepeatMax_1`) VALUES
(62876, 'Timbermaw Hold - Withermaw Den Watcher', 52788, 100, 0, 0, 0, 0, 18, 24, 60, 60);
UPDATE `creature_template` SET `spell_list_id` = `entry` WHERE `entry` = 62876;

-- The Withermaw Shaman shields a friend sooner: after 4 to 14 seconds.
UPDATE `creature_spells` SET `delayInitialMin_1` = 4 WHERE `entry` = 62871;


-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
