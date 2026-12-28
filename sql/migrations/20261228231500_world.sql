DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20261228231500');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20261228231500');
-- Add your query below.


-- turtle-dump: on top
-- Beer garden at -1768 -4230 in the Eastern Kingdoms: the client has no model for the festival crate, so the
-- three crates were placeholders. The Stormwind crate has the height the mugs on top of them need.
UPDATE `gameobject` SET `id` = 2003230 WHERE `id` = 2000453 AND `guid` IN (4010376, 4010377, 4010378);
-- Dry Salt Lick and Kodo Horn Fragment: the client has no such icon. The icons of 1.12.
UPDATE `item_template` SET `display_id` = 4718 WHERE `entry` = 5364 AND `display_id` = 69079;
UPDATE `item_template` SET `display_id` = 4714 WHERE `entry` = 4780 AND `display_id` = 6664;
-- Purple Dress Gloves: the client does not know the display. The plum ones'.
UPDATE `item_template` SET `display_id` = 68591 WHERE `entry` = 42023 AND `display_id` = 68590;


-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
