-- 55: DEAL_DAMAGE (48) rows in kill mode (datalong4 2) keep datalong 0, datalong2 0: the core's script loader accepts that
-- form and kills with the target's own kill call. Earlier worlds carried a stopgap (datalong 100, datalong2 1) that the loader
-- now refuses; this puts those rows back. Idempotent; on a fresh world it changes nothing.
UPDATE `generic_scripts` SET `datalong` = 0, `datalong2` = 0
  WHERE `command` = 48 AND `datalong` = 100 AND `datalong2` = 1 AND `datalong4` = 2;
UPDATE `creature_ai_scripts` SET `datalong` = 0, `datalong2` = 0
  WHERE `command` = 48 AND `datalong` = 100 AND `datalong2` = 1 AND `datalong4` = 2;
