-- The Temple of Ahn'Qiraj spell scripts of this module are bound to their spells by name. Idempotent.
UPDATE `spell_template` SET `script_name` = 'spell_huhuran_poison_bolt_volley' WHERE `entry` = 26052 AND `script_name` = '';
UPDATE `spell_template` SET `script_name` = 'spell_aq40_drain_mana' WHERE `entry` IN (26457, 26559) AND `script_name` = '';
