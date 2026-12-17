-- 59: Kel'Thuzad's rows pull (area trigger 4112, generic_scripts 5330369) stops at step 0 only while a Kel'Thuzad with a loaded C++
-- script stands within 300 yd, not whenever the map's instance data is a C++ script. Step 0 read condition 429055 (INSTANCE_SCRIPTED):
-- this core always registers instance_naxxramas for map 533, so the guard held on every world and no rows pull ever began, while the
-- C++ trigger (instance_naxxramas OnKTAreaTrigger) starts only a C++ Kel'Thuzad AI and does nothing for the EventAI one.
-- New conditions: Kel'Thuzad 15990 as the target (SOURCE_ENTRY with swapped targets), AND the target's script loaded (1062, the existing
-- content of 5500619), and a creature within 300 yd passing that (UNITS_PASSING_CONDITION 1080, creatures, at least one).
-- The ids sit above 5500619, as an AND and a UNITS_PASSING_CONDITION name only lower ids. Each id is inserted when its content is new; @c<id> = the id that holds the content (the unique content key may keep an older one).
-- Must run after 10 and 20. Idempotent. Generic scripts load at world start: restart a rows world after it.
--
-- UNDO:
--   UPDATE `generic_scripts` SET `datalong` = 429055 WHERE `id` = 5330369 AND `priority` = 0 AND `command` = 32;
--   DELETE FROM `conditions` WHERE `condition_entry` IN (5599996, 5599995, 5599994);
INSERT IGNORE INTO `conditions` (`condition_entry`,`type`,`value1`,`value2`,`value3`,`value4`,`flags`) VALUES (5599994,16,15990,0,0,0,2);
SET @c5599994 = (SELECT `condition_entry` FROM `conditions` WHERE `type` = 16 AND `value1` = 15990 AND `value2` = 0 AND `value3` = 0 AND `value4` = 0 AND `flags` = 2 ORDER BY `condition_entry` = 5599994 DESC, `condition_entry` LIMIT 1);
SET @cLoaded = (SELECT `condition_entry` FROM `conditions` WHERE `type` = 1062 AND `value1` = 0 AND `value2` = 0 AND `value3` = 0 AND `value4` = 0 AND `flags` = 0 ORDER BY `condition_entry` = 5500619 DESC, `condition_entry` LIMIT 1);
INSERT IGNORE INTO `conditions` (`condition_entry`,`type`,`value1`,`value2`,`value3`,`value4`,`flags`) SELECT 5599995,-1,@c5599994,@cLoaded,0,0,0 FROM DUAL WHERE @c5599994 IS NOT NULL AND @cLoaded IS NOT NULL;
SET @c5599995 = (SELECT `condition_entry` FROM `conditions` WHERE `type` = -1 AND `value1` = @c5599994 AND `value2` = @cLoaded AND `value3` = 0 AND `value4` = 0 AND `flags` = 0 ORDER BY `condition_entry` = 5599995 DESC, `condition_entry` LIMIT 1);
INSERT IGNORE INTO `conditions` (`condition_entry`,`type`,`value1`,`value2`,`value3`,`value4`,`flags`) SELECT 5599996,1080,@c5599995,300,2,1,0 FROM DUAL WHERE @c5599995 IS NOT NULL AND @c5599995 < 5599996;
SET @c5599996 = (SELECT `condition_entry` FROM `conditions` WHERE `type` = 1080 AND `value1` = @c5599995 AND `value2` = 300 AND `value3` = 2 AND `value4` = 1 AND `flags` = 0 ORDER BY `condition_entry` = 5599996 DESC, `condition_entry` LIMIT 1);
UPDATE `generic_scripts` SET `datalong` = @c5599996, `comments` = 'Area trigger 4112 - a Kel\'Thuzad run by the C++ owns the pull: no rows pull'
  WHERE `id` = 5330369 AND `priority` = 0 AND `command` = 32 AND `datalong` = 429055 AND @c5599996 IS NOT NULL;
