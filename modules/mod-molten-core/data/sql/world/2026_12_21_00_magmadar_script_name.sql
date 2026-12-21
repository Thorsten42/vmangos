-- Magmadar runs the module's script; the rows package clears the name for a world without the module, the module gives it back. Idempotent.
UPDATE `creature_template` SET `script_name` = 'boss_magmadar' WHERE `entry` = 11982 AND `script_name` = '';
