-- mod-dire-maul: Cho'Rush the Observer's weapon by his class variant (trt B112).
--
-- boss_gordok_king.cpp has Cho'Rush (14324) LoadEquipment 12070 (priest), 12071 (shaman) or
-- 12072 (mage), by the variant he rolled. No database carried those three rows, and LoadEquipment
-- does nothing when GetEquipmentInfo finds none, so he held his template's mage staff (14618)
-- whatever he cast.
--
-- The items, from the vmangos world DB (release db_latest, db-4641790, read as reference only):
-- vmangos gives 14324 two staves by probability, 14618 "Jeweled Red Staff Low Red Flame"
-- (display 25197) and 2176 "Ornate Priest Staff" (display 1926); its migration 20180709164623
-- removed equip 12071 beside Amberseal Keeper 17113 (display 29703), the shaman's. Here each
-- variant gets its own: the priest the priest staff, the shaman Amberseal Keeper, the mage the
-- red staff he holds today.
--
-- Written in the vmangos shape of creature_equip_template (entry, probability, item1..3, patch_min,
-- patch_max); the rows are also in the migrated repo data, this keeps them on a base without them.
--
-- Idempotent: each row is set by its entry, and set again on a re-run.

REPLACE INTO `creature_equip_template` (`entry`, `probability`, `item1`, `item2`, `item3`, `patch_min`, `patch_max`) VALUES
(12070, 1, 2176, 0, 0, 0, 10),   -- priest: Monster - Staff, Ornate Priest Staff
(12071, 1, 17113, 0, 0, 0, 10),  -- shaman: Amberseal Keeper
(12072, 1, 14618, 0, 0, 0, 10);  -- mage: Monster - Staff, Jeweled Red Staff Low Red Flame
