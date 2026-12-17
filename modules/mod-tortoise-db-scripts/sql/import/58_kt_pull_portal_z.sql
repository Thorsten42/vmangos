-- 58: Kel'Thuzad's pull portal (gameobject 181229, script 5335006 step 1) is summoned at the room floor, z 142, not at 132.9.
-- z 132.9 is 8.4 yd under the room floor (WMO 141.29); a summoned object is never snapped to the ground, so the portal was
-- invisible and unusable. mod-naxxramas (boss_kelthuzad.cpp pullPortal) uses the same z. Must run after 20. Idempotent.
-- Generic scripts load at world start: restart a rows world after it.
--
-- UNDO:
--   UPDATE `generic_scripts` SET `z` = 132.9 WHERE `id` = 5335006 AND `command` = 76 AND `datalong` = 181229;
UPDATE `generic_scripts` SET `z` = 142 WHERE `id` = 5335006 AND `command` = 76 AND `datalong` = 181229;
