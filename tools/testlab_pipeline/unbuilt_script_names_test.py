import os
import tempfile
import unittest

import unbuilt_script_names as u


def write(path, text):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "w", encoding="utf-8") as handle:
        handle.write(text)


class UnbuiltScriptNames(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.core = self.tmp.name
        write(os.path.join(self.core, "src", "scripts", "legacy.cpp"), 'x->Name = "boss_legacy"; Foo("npc_core_literal");')
        write(os.path.join(self.core, "modules", "mod-a", "src", "a.cpp"),
              'newscript->Name = "boss_a"; RegisterSpellScript("spell_a", &f); x->Name = "boss_legacy";')
        write(os.path.join(self.core, "modules", "mod-b", "src", "b.cpp"), 'AddScript("npc_b"); Script("npc_core_literal");')

    def tearDown(self):
        self.tmp.cleanup()

    def test_only_names_of_unbuilt_modules_that_nothing_else_registers(self):
        self.assertEqual(u.unbuilt_names(self.core, {"mod-b"}), ["boss_a", "spell_a"])

    def test_built_module_keeps_its_names(self):
        self.assertEqual(u.unbuilt_names(self.core, {"mod-a", "mod-b"}), [])

    def test_legacy_and_core_names_are_never_cleared(self):
        names = u.unbuilt_names(self.core, set())
        self.assertNotIn("boss_legacy", names)
        self.assertNotIn("npc_core_literal", names)
        self.assertEqual(names, ["boss_a", "npc_b", "spell_a"])

    def test_a_name_in_a_comment_is_not_a_registration_and_a_script_constructor_is(self):
        write(os.path.join(self.core, "src", "scripts", "c.cpp"), '/* UPDATE x SET script_name="boss_a" */ // "npc_b"\n')
        write(os.path.join(self.core, "modules", "mod-c", "src", "c.cpp"), 'class X : AreaTriggerScript { X() : AreaTriggerScript("at_c") {} };')
        self.assertEqual(u.unbuilt_names(self.core, {"mod-b"}), ["at_c", "boss_a", "spell_a"])

    def test_sql_guards_every_table_and_is_a_noop_without_names(self):
        sql = u.build_sql(["boss_a"])
        for table in u.TABLES:
            self.assertIn("`%s` SET `script_name` = ''" % table, sql)
        self.assertIn("information_schema.COLUMNS", sql)
        self.assertNotIn("UPDATE", u.build_sql([]))


if __name__ == "__main__":
    unittest.main()
