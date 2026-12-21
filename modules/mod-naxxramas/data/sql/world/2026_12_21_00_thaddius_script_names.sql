-- Thaddius, Stalagg and Feugen run the module's scripts; the rows package clears these names for a world without the module, the module gives them back. Idempotent.
UPDATE `creature_template` SET `script_name` = 'boss_thaddius' WHERE `entry` = 15928 AND `script_name` = '';
UPDATE `creature_template` SET `script_name` = 'boss_stalagg' WHERE `entry` = 15929 AND `script_name` = '';
UPDATE `creature_template` SET `script_name` = 'boss_feugen' WHERE `entry` = 15930 AND `script_name` = '';
