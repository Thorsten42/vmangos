-- The race event's creatures run the module's scripts; the world binds them by name. Idempotent.
UPDATE `creature_template` SET `script_name` = 'npc_car_controller' WHERE `entry` IN (50529, 50531) AND `script_name` = '';
UPDATE `creature_template` SET `script_name` = 'npc_landing_site' WHERE `entry` = 50537 AND `script_name` = '';
