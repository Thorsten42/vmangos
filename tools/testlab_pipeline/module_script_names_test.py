import io
import os
import sys
import unittest

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import module_script_names as m

REPO = os.path.abspath(os.path.join(HERE, "..", ".."))
NINE = {
    "mod-molten-core": [(11982, "boss_magmadar")],
    "mod-naxxramas": [(15928, "boss_thaddius"), (15929, "boss_stalagg"), (15930, "boss_feugen"), (533002, "mob_plague_cloud")],
    "mod-temple-of-ahnqiraj": [(15517, "boss_ouro"), (15316, "mob_twins_bug"), (15317, "mob_twins_bug"), (15963, "mob_masters_eye")],
}


class FakeDb:
    """creature_template rows {entry: [script_name, ai_name]} and creature_ai_events counts."""

    def __init__(self, scripts=None):
        self.rows = {e: [n, "EventAI"] for ps in m.load_pairs(REPO).values() for e, n in ps}
        for e, v in (scripts or {}).items():
            self.rows[e][0] = v
        self.executed = []

    def query(self, sql):
        if "FROM creature_template" in sql:
            return [[str(e), v[0], v[1]] for e, v in self.rows.items()]
        return [[str(e), "3"] for e in self.rows]

    def execute(self, sql):
        self.executed.append(sql)
        for line in sql.splitlines():
            g = m._STMT.search(line)
            if g:
                e = int(g.group("one"))
                n = m._NAME.search(g.group("set")).group(1)
                if n == "":
                    pass
            if line.startswith("UPDATE") and "SET `script_name` = ''" in line:
                e = int(line.split("`entry` = ")[1].split()[0])
                n = line.split("`script_name` = '")[2].split("'")[0]
                if self.rows[e][0] == n:
                    self.rows[e][0] = ""
            elif line.startswith("UPDATE"):
                n = line.split("SET `script_name` = '")[1].split("'")[0]
                e = int(line.split("`entry` = ")[1].split()[0])
                if self.rows[e][0] == "":
                    self.rows[e][0] = n


def run(argv, db=None):
    buf = io.StringIO()
    rc = m.main(argv + ["--repo", REPO], executor=db, out=buf)
    return rc, buf.getvalue()


class Parse(unittest.TestCase):
    def test_nine_pairs_on_the_repo(self):
        got = m.load_pairs(REPO)
        self.assertEqual({k: sorted(v) for k, v in got.items() if k in NINE},
                         {k: sorted(v) for k, v in NINE.items()})
        # the race event's module also ships guarded names (3 more pairs)
        self.assertEqual(sorted(got["mod-event-mirage-raceway"]),
                         [(50529, "npc_car_controller"), (50531, "npc_car_controller"), (50537, "npc_landing_site")])
        self.assertEqual(sum(len(v) for v in got.values()), 12)

    def test_names_registered_in_module_sources(self):
        for mod, pairs in NINE.items():
            src = ""
            for root, _d, files in os.walk(os.path.join(REPO, "modules", mod)):
                for f in files:
                    if f.endswith((".cpp", ".h")):
                        with open(os.path.join(root, f), encoding="utf-8", errors="replace") as fh:
                            src += fh.read()
            for _e, name in pairs:
                self.assertIn('"%s"' % name, src, name)

    def test_unparsable_guarded_statement_is_an_error(self):
        with self.assertRaises(ValueError):
            m.parse_sql_text("UPDATE creature_template SET script_name = 'x' WHERE name = 'y' AND script_name = '';", "t")

    def test_unguarded_and_other_tables_ignored(self):
        self.assertEqual(m.parse_sql_text("UPDATE `creature_template` SET `script_name` = 'a' WHERE `entry` = 1;"
                                          "UPDATE `spell_template` SET `script_name` = 'b' WHERE `entry` = 2 AND `script_name` = '';"), [])


class Dry(unittest.TestCase):
    def test_clear_dry_run_golden(self):
        rc, out = run(["clear", "--module", "mod-molten-core", "--dry-run"])
        self.assertEqual(rc, 0)
        self.assertEqual(out.splitlines(), [
            "-- mod-molten-core", "START TRANSACTION;",
            "UPDATE `creature_template` SET `script_name` = '' WHERE `entry` = 11982 AND `script_name` = 'boss_magmadar';",
            "COMMIT;", "-- dry run: nothing executed"])

    def test_set_dry_run_golden(self):
        _rc, out = run(["set", "--module", "mod-molten-core", "--dry-run"])
        self.assertIn("UPDATE `creature_template` SET `script_name` = 'boss_magmadar' WHERE `entry` = 11982 AND `script_name` = '';", out)

    def test_all_is_union_of_modules(self):
        _r, allout = run(["clear", "--all", "--dry-run"])
        parts = "".join(run(["clear", "--module", k, "--dry-run"])[1].replace("-- dry run: nothing executed\n", "") for k in sorted(m.load_pairs(REPO)))
        self.assertEqual(allout.replace("-- dry run: nothing executed\n", ""), parts)


class Live(unittest.TestCase):
    def test_clear_then_clear_is_idempotent(self):
        db = FakeDb()
        rc, out = run(["clear", "--module", "mod-molten-core", "--db", "t_world"], db)
        self.assertEqual(rc, 0)
        self.assertEqual(db.rows[11982][0], "")
        self.assertIn("clear 1 of 1", out)
        self.assertIn("restart mangosd", out)
        n = len(db.executed)
        rc, out = run(["clear", "--module", "mod-molten-core", "--db", "t_world"], db)
        self.assertIn("clear 0 of 1", out)
        self.assertEqual(len(db.executed), n)

    def test_set_then_set(self):
        db = FakeDb({11982: ""})
        run(["set", "--module", "mod-molten-core", "--db", "t_world"], db)
        self.assertEqual(db.rows[11982][0], "boss_magmadar")
        _rc, out = run(["set", "--module", "mod-molten-core", "--db", "t_world"], db)
        self.assertIn("set 0 of 1", out)

    def test_conflict_exit_3_writes_nothing(self):
        db = FakeDb({15928: "something_else"})
        rc, out = run(["clear", "--module", "mod-naxxramas", "--db", "t_world"], db)
        self.assertEqual(rc, 3)
        self.assertEqual(db.executed, [])
        self.assertIn("CONFLICT", out)

    def test_status_output(self):
        db = FakeDb({11982: ""})
        rc, out = run(["status", "--module", "mod-molten-core", "--db", "t_world"], db)
        self.assertEqual(rc, 0)
        self.assertIn("11982     rows      boss_magmadar", out)
        self.assertIn("creature_ai_events=3", out)
        _rc, out = run(["status", "--module", "mod-naxxramas", "--db", "t_world"], FakeDb())
        self.assertIn("15928     cpp       boss_thaddius", out)

    def test_status_warns_when_module_absent(self):
        import tempfile
        with tempfile.TemporaryDirectory() as td:
            _rc, out = run(["status", "--module", "mod-molten-core", "--db", "t_world", "--server-dir", td], FakeDb())
            self.assertIn("ABSENT", out)
            self.assertIn("WARNING", out)
            self.assertIn("clear --module mod-molten-core", out)

    def test_usage_errors(self):
        self.assertEqual(run(["clear", "--db", "x"])[0], 2)
        self.assertEqual(run(["clear", "--module", "mod-nope", "--db", "x"])[0], 2)


if __name__ == "__main__":
    unittest.main()
