-- Warsong Gulch (2) and Arathi Basin (3) are open from level 1, as on TortoiseWoW (battleground_template min_level 0).
-- With min level 0 the core's brackets are 1, 2-9, 10-19, 20-29, 30-39, 40-49, 50-59 and 60.
-- The rows of the patches where the battleground is closed (min_level 61) stay as they are.
UPDATE `battleground_template` SET `min_level` = 0 WHERE `id` IN (2, 3) AND `min_level` BETWEEN 1 AND 60;
