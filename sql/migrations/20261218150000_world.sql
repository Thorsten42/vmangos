INSERT INTO `migrations` VALUES ('20261218150000');

-- creature_template.flags_extra: the reference core's EVENTAI_AT_CONTROL (0x100) moves to 0x80000000 on the rows the Tortoise source
-- carries it on (by entry); a row that has 0x100 on any other entry is a GIGANTIC_AOI row and stays.
-- The source holds no such row: nothing to move.
SELECT 1;
