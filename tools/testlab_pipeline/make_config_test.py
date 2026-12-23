#!/usr/bin/env python3
"""Tests for make_config.py: the written file has exactly the keys and types of the example config."""
import json
import os
import re
import subprocess
import sys
import shutil
import tempfile
import unittest

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import make_config  # noqa: E402

SECRET = "s3cret-value-for-test"
BASE = ["--root", "D:/lab", "--client-dir", "D:/client", "--db-user", "root"]


def read(name):
    with open(os.path.join(HERE, name), "r", encoding="utf-8") as fh:
        return fh.read()


def shape(node):
    """Key set (dotted paths) and the JSON type of every leaf."""
    out = {}
    if isinstance(node, dict):
        for k, v in node.items():
            if isinstance(v, dict):
                for kk, vv in shape(v).items():
                    out[k + "." + kk] = vv
                out[k] = "object"
            else:
                out[k] = type(v).__name__
    return out


class MakeConfigTest(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.mkdtemp()
        self.out = os.path.join(self.tmp, "c.json")
        self.example = json.loads(read("testlab.config.example.json"))

    def tearDown(self):
        shutil.rmtree(self.tmp, ignore_errors=True)

    def run_tool(self, *extra, env=None, out=None):
        e = dict(os.environ)
        e.update(env or {})
        return subprocess.run([sys.executable, os.path.join(HERE, "make_config.py"), "--out", out or self.out,
                               *extra], capture_output=True, text=True, env=e)

    def load(self):
        with open(self.out, "r", encoding="utf-8") as fh:
            return json.load(fh)

    def check_shape(self, cfg):
        want = shape(self.example)
        got = shape(cfg)
        self.assertEqual(sorted(want), sorted(got), "key set differs from the example")
        for k, t in want.items():
            if t in ("str", "bool", "int", "list", "object"):
                self.assertEqual(t, got[k], "type of " + k)
        raw = open(self.out, "rb").read()
        self.assertNotIn(b"\r", raw)
        self.assertNotIn(SECRET.encode(), raw)
        self.assertEqual("", cfg["database"]["password"])

    def test_windows_all(self):
        r = self.run_tool("--os", "windows", "--vcpkg-dir", "D:/vcpkg", *BASE,
                          env={"MCM_DB_PASSWORD": SECRET})
        self.assertEqual(0, r.returncode, r.stderr)
        self.assertNotIn(SECRET, r.stdout + r.stderr)
        cfg = self.load()
        self.check_shape(cfg)
        self.assertEqual("all", cfg["selection"])
        self.assertEqual("D:/vcpkg", cfg["vcpkg_dir"])
        self.assertEqual("D:/lab/core", cfg["source"]["dir"])
        self.assertIn(os.path.abspath(self.out), r.stdout)

    def test_windows_cpp_style(self):
        r = self.run_tool("--os", "windows", *BASE, "--modules-off", "mod-tortoise-db-scripts", "--world-source", "stock")
        self.assertEqual(0, r.returncode, r.stderr)
        cfg = self.load()
        self.check_shape(cfg)
        self.assertEqual("all", cfg["selection"])
        self.assertEqual(["mod-tortoise-db-scripts"], cfg["modules"]["off"])

    def test_refuses_rows_world_without_rows_module(self):
        for extra in (["--selection", "mcm", "--world-source", "repo"], ["--selection", "cpp", "--world-source", "dump", "--world-dump", "w.sql"],
                      ["--modules-off", "mod-tortoise-db-scripts", "--world-source", "dump", "--world-dump", "w.sql"],
                      ["--selection", "cpp", "--world-source", "repo"]):
            r = self.run_tool("--os", "windows", *BASE, *extra)
            self.assertEqual(2, r.returncode, extra)
            self.assertIn("The rows package needs mod-tortoise-db-scripts", r.stderr, extra)
            self.assertFalse(os.path.exists(self.out), extra)
        for extra in (["--selection", "both"], ["--selection", "rows"], ["--selection", "cpp", "--world-source", "stock"]):
            r = self.run_tool("--os", "windows", *BASE, *extra)
            self.assertEqual(0, r.returncode, (extra, r.stderr))
            os.remove(self.out)

    def test_refuses_the_removed_pipeline_source(self):
        r = self.run_tool("--os", "windows", *BASE, "--world-source", "pipeline")
        self.assertEqual(2, r.returncode, r.stderr)
        self.assertFalse(os.path.exists(self.out))

    def test_rows(self):
        r = self.run_tool("--os", "windows", *BASE, "--selection", "rows", "--data-source", "D:/data")
        self.assertEqual(0, r.returncode, r.stderr)
        cfg = self.load()
        self.check_shape(cfg)
        self.assertEqual("rows", cfg["selection"])
        self.assertEqual("D:/data", cfg["data_source"])

    def test_linux(self):
        r = self.run_tool("--os", "linux", "--root", "/opt/lab", "--data-source", "/opt/data",
                          "--data-source-mode", "link", "--bots", "static", "--bots-dir", "/opt/bots")
        self.assertEqual(0, r.returncode, r.stderr)
        cfg = self.load()
        self.check_shape(cfg)
        self.assertEqual("/opt/lab/server", cfg["server_dir"])
        self.assertEqual("link", cfg["data_source_mode"])
        self.assertEqual(("static", "/opt/bots"), (cfg["bots"], cfg["bots_dir"]))
        self.assertEqual("", cfg["vcpkg_dir"])

    def test_refuses_overwrite_and_force(self):
        self.assertEqual(0, self.run_tool("--os", "linux", *BASE).returncode)
        first = open(self.out).read()
        r = self.run_tool("--os", "linux", *BASE, "--realm-name", "other")
        self.assertEqual(2, r.returncode)
        self.assertEqual(first, open(self.out).read())
        self.assertEqual(0, self.run_tool("--os", "linux", *BASE, "--realm-name", "other", "--force").returncode)
        self.assertEqual("other", self.load()["realm_name"])

    def test_bad_input(self):
        for extra in (["--selection", "everything"], ["--bots", "maybe"], ["--selection", "rows", "--modules-off", "a"],
                      ["--bots", "static"], ["--db-prefix", "bad prefix!"], ["--world-dump-url", "https://example.invalid/w.sql.gz"], ["--world-source", "dump"], ["--world-dump", "w.sql"],
                      ["--db-password-env", "X"]):
            r = self.run_tool("--os", "linux", *BASE, *extra)
            self.assertEqual(2, r.returncode, extra)
            self.assertFalse(os.path.exists(self.out), extra)
        r = self.run_tool("--os", "linux", "--root", "/x")  # neither client nor data source
        self.assertEqual(2, r.returncode)

    def test_enums_match_installer_source(self):
        ps1 = read("Install-Testlab.ps1")
        m = re.search(r'\$allowedSelections\s*=\s*@\(([^)]*)\)', ps1)
        self.assertIsNotNone(m)
        self.assertEqual(sorted(re.findall(r'"([^"]+)"', m.group(1))), sorted(make_config.SELECTIONS))
        self.assertIn("Expected off, static, or dynamic", ps1)
        self.assertIn("must be repo (default), stock or dump", ps1)
        self.assertIn("must be 'copy' or 'link'", ps1)
        self.assertIn("database.prefix must match ^[A-Za-z0-9_]+$", ps1)

    def test_installer_reads_every_key(self):
        """Every top-level key the tool writes is one the installer's reader asks for."""
        ps1 = read("Install-Testlab.ps1")
        for key in self.example:
            self.assertRegex(ps1, r'"%s"' % re.escape(key), key)


if __name__ == "__main__":
    unittest.main()
