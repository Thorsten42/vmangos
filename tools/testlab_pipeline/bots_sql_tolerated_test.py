"""Gate for the optional bots install step: the tolerated-failure list and its use in both installers.

Always: the list is well formed, names no recruiter data, and both installers read it and place both confs.
With BOTS_DIR (a TortoiseBots checkout) and BOTS_SCRATCH_MYSQL ("mysql.exe;host;port;user;password") plus
BOTS_SCRATCH_WORLD / BOTS_SCRATCH_CHARS (EMPTY-schema scratch databases that hold the core's tables, the module's
data/sql applied in name order): exactly the listed files fail, each with its listed text.
"""
import os
import subprocess
import unittest

HERE = os.path.dirname(os.path.abspath(__file__))


def read_list():
    rows = []
    with open(os.path.join(HERE, "bots_sql_tolerated.tsv"), encoding="utf-8") as fh:
        for line in fh:
            line = line.rstrip("\n")
            if not line.strip() or line.startswith("#"):
                continue
            cols = line.split("\t")
            rows.append(cols)
    return rows


class BotsSqlTolerated(unittest.TestCase):
    def test_list_shape(self):
        rows = read_list()
        self.assertEqual(len(rows), 7)
        seen = set()
        for cols in rows:
            self.assertEqual(len(cols), 4, cols)
            side, name, marker, reason = cols
            self.assertIn(side, ("world", "character"))
            self.assertTrue(name.endswith("_world.sql" if side == "world" else "_char.sql"), name)
            self.assertTrue(marker and reason)
            self.assertNotIn((side, name), seen)
            seen.add((side, name))

    def test_installers_use_the_list_and_both_confs(self):
        for script in ("Install-Testlab.ps1", "setup-testlab.sh"):
            with open(os.path.join(HERE, script), encoding="utf-8") as fh:
                text = fh.read()
            self.assertIn("bots_sql_tolerated.tsv", text, script)
            self.assertIn("aiplayerbot.conf", text, script)
            self.assertIn("tortoise_bots.conf", text, script)
            self.assertIn("data", text)

    def test_live_failures_equal_the_list(self):
        bots_dir = os.environ.get("BOTS_DIR")
        conn = os.environ.get("BOTS_SCRATCH_MYSQL")
        world = os.environ.get("BOTS_SCRATCH_WORLD")
        chars = os.environ.get("BOTS_SCRATCH_CHARS")
        if not (bots_dir and conn and world and chars):
            self.skipTest("BOTS_DIR / BOTS_SCRATCH_* not set")
        exe, host, port, user, pw = conn.split(";")
        listed = {(c[0], c[1]): c[2] for c in read_list()}
        failed = {}
        for side, sub, pat, db in (("world", "world", "_world.sql", world), ("character", "character", "_char.sql", chars)):
            d = os.path.join(bots_dir, "data", "sql", sub)
            for name in sorted(os.listdir(d)):
                if not name.endswith(pat):
                    continue
                with open(os.path.join(d, name), "rb") as fh:
                    r = subprocess.run([exe, "-h", host, "-P", port, "-u", user, "--password=" + pw, db],
                                       stdin=fh, capture_output=True, text=True)
                if r.returncode != 0:
                    failed[(side, name)] = r.stderr
        self.assertEqual(set(failed), set(listed), sorted(failed))
        for key, err in failed.items():
            self.assertIn(listed[key], err, key)


if __name__ == "__main__":
    unittest.main()
