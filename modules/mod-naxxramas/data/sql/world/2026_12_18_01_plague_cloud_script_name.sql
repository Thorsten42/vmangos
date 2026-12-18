-- The plague cloud runs the module's script; the world binds it by name. Idempotent.
UPDATE `creature_template` SET `script_name` = 'mob_plague_cloud' WHERE `entry` = 533002 AND `script_name` = '';
