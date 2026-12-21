-- Battlemaster rows that name a module battleground type (id 4 and up) the world does not have (those types come with the battleground modules'
-- SQL; a world built without them keeps the base rows). The core logs each such row at boot and ignores it. Runs after the module SQL, so
-- a world that has the types keeps every row. Idempotent.
DELETE FROM `battlemaster_entry` WHERE `bg_template` >= 4 AND `bg_template` NOT IN (SELECT `id` FROM `battleground_template`);
