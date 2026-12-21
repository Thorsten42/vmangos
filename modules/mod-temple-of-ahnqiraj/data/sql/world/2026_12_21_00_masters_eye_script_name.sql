-- The Master's Eye runs the module's script; the rows package clears the name for a world without the module, the module gives it back. Idempotent.
UPDATE `creature_template` SET `script_name` = 'mob_masters_eye' WHERE `entry` = 15963 AND `script_name` = '';
