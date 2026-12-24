DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20261224160400');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20261224160400');
-- Add your query below.


-- turtle-dump: on top
-- City guards and the guards of the starting areas show the way to the survival trainer.
INSERT INTO `points_of_interest` (`entry`,`x`,`y`,`icon`,`flags`,`data`,`icon_name`) VALUES
(2005, -9075.9, 338.2, 6, 99, 0, 'Krennan Wildberry'),
(2006, -4908.5, -1181.6, 6, 99, 0, 'Eissinn Cragbelly'),
(2007, -5651.8, -495.2, 6, 99, 0, 'Dyrohrinn Boulderhorn'),
(2008, 1506.5, 49.5, 6, 99, 0, 'Cynthessa Grimblood'),
(2009, 2287.0, 301.0, 6, 99, 0, 'Karolina Cloven'),
(2010, 2015.0, -4636.8, 6, 99, 0, 'Brakan'),
(2011, 315.4, -4669.4, 6, 99, 0, 'Thonk'),
(2012, -2284.6, -254.2, 6, 99, 0, 'Nasnan Hillcreek'),
(2013, 10060.1, 2399.1, 6, 99, 0, 'Nallaeth'),
(2014, 9795.2, 960.9, 6, 99, 0, 'Filadon Shieldarrow'),
(2015, 4418.4, -3001.8, 6, 99, 0, 'Hellador Swiftluck');
INSERT INTO `gossip_menu_option` (`menu_id`,`id`,`option_icon`,`option_text`,`option_broadcast_text`,`option_id`,`npc_option_npcflag`,`action_menu_id`,`action_poi_id`,`action_script_id`,`box_coded`,`box_money`,`box_text`,`box_broadcast_text`,`condition_id`) VALUES
(421, 14, 0, 'Survival', 3007, 1, 1, -1, 2005, 0, 0, 0, NULL, 0, 0),
(3532, 13, 0, 'Survival', 3007, 1, 1, -1, 2005, 0, 0, 0, NULL, 0, 0),
(2168, 14, 0, 'Survival', 3007, 1, 1, -1, 2006, 0, 0, 0, NULL, 0, 0),
(3558, 13, 0, 'Survival', 3007, 1, 1, -1, 2007, 0, 0, 0, NULL, 0, 0),
(2847, 14, 0, 'Survival', 3007, 1, 1, -1, 2008, 0, 0, 0, NULL, 0, 0),
(3355, 13, 0, 'Survival', 3007, 1, 1, -1, 2009, 0, 0, 0, NULL, 0, 0),
(1942, 14, 0, 'Survival', 3007, 1, 1, -1, 2010, 0, 0, 0, NULL, 0, 0),
(3284, 13, 0, 'Survival', 3007, 1, 1, -1, 2011, 0, 0, 0, NULL, 0, 0),
(3330, 12, 0, 'Survival', 3007, 1, 1, -1, 2012, 0, 0, 0, NULL, 0, 0),
(2351, 10, 0, 'Survival', 3007, 1, 1, -1, 2013, 0, 0, 0, NULL, 0, 0),
(3572, 10, 0, 'Survival', 3007, 1, 1, -1, 2014, 0, 0, 0, NULL, 0, 0),
(61772, 11, 0, 'Survival', 3007, 1, 1, -1, 2015, 0, 0, 0, NULL, 0, 0);

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
