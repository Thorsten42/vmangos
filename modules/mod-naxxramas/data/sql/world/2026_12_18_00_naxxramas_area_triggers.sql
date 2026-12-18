-- The Naxxramas area triggers run the module's at_naxxramas script (Kel'Thuzad's room 4112 starts his encounter through it).
-- Binding by the world database: a world without this binding never calls the C++ trigger. Idempotent.
UPDATE `areatrigger_template` SET `script_name` = 'at_naxxramas' WHERE `id` IN (4112, 4113, 4115, 4117, 4156) AND `script_name` = '';
