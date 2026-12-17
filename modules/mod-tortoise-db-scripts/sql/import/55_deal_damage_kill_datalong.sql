-- 55 (2026-12-17): DEAL_DAMAGE (48) rows in kill mode (datalong4 2) carry datalong 0; the core's script loader refuses
-- datalong 0, so the row never runs. The module's kill branch ignores the amount; 100 % of the max health (datalong 100,
-- datalong2 1) passes the loader and, without the module, is still a kill. Same command number in both numberings. Idempotent.
UPDATE `generic_scripts` SET `datalong` = 100, `datalong2` = 1
  WHERE `command` = 48 AND `datalong` = 0 AND `datalong4` = 2;
UPDATE `creature_ai_scripts` SET `datalong` = 100, `datalong2` = 1
  WHERE `command` = 48 AND `datalong` = 0 AND `datalong4` = 2;
