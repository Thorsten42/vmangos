-- 48: creature_template flags the vmangos row carries and the TW row leaves out, where the core's own script needs them.
-- Tesla Coil 16218 (Thaddius): FLOATING (0x20000000, Creature.cpp: MOVEFLAG_DISABLE_GRAVITY on spawn) so the lightning beam aims at it.
UPDATE `creature_template` SET `static_flags1` = `static_flags1` | 536870912 WHERE `entry` = 16218;
