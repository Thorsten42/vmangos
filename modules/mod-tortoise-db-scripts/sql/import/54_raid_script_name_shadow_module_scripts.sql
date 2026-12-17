-- 54 (2026-12-17): raid creatures that 49-52 give ai_name EventAI but whose script_name is served only by a raid C++ module
-- (mod-molten-core boss_magmadar, mod-temple-of-ahnqiraj mob_masters_eye). On worlds built from the current Turtle source the
-- names are set again, so with that module loaded beside the rows the C++ shadows the rows (53 covers the core built-in names).
-- Apply after 49-52 and 53 on a rows world only. Idempotent.
UPDATE `creature_template` SET `script_name` = '' WHERE `ai_name` = 'EventAI' AND `entry` IN (11982, 15963)
  AND `script_name` IN ('boss_magmadar', 'mob_masters_eye');
