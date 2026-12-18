-- The Temple of Ahn'Qiraj creature scripts of this module are bound to their creatures by name. Idempotent.
UPDATE `creature_template` SET `ai_name` = 'EventAI', `script_name` = 'boss_ouro' WHERE `entry` = 15517 AND `script_name` = '';
UPDATE `creature_template` SET `ai_name` = 'EventAI', `script_name` = 'mob_twins_bug' WHERE `entry` IN (15316, 15317) AND `script_name` = '';
