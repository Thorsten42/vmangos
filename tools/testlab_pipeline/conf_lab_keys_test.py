import os
import subprocess
import sys
import tempfile
import unittest

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import conf_lab_keys as g


def conf_text(overrides=None, drop=()):
    d = dict(g.LAB_KEYS)
    d.update(overrides or {})
    return "\n".join("%s = %s" % (k, v) for k, v in d.items() if k not in drop) + "\n"


class ConfLabKeys(unittest.TestCase):
    def run_gate(self, text):
        with tempfile.TemporaryDirectory() as td:
            p = os.path.join(td, "mangosd.conf")
            with open(p, "w", newline="") as fh:
                fh.write(text)
            return subprocess.run([sys.executable, os.path.join(HERE, "conf_lab_keys.py"), p],
                                  capture_output=True, text=True)

    def test_pass(self):
        r = self.run_gate(conf_text())
        self.assertEqual(r.returncode, 0, r.stdout)
        self.assertIn("GATE_JSON", r.stdout)

    def test_wrong_value_names_key(self):
        r = self.run_gate(conf_text({"ShowHealthValues": "0"}))
        self.assertEqual(r.returncode, 1)
        self.assertIn("FAIL ShowHealthValues expected 1 actual 0", r.stdout)

    def test_missing_key(self):
        r = self.run_gate(conf_text(drop=("ThreatRadius",)))
        self.assertEqual(r.returncode, 1)
        self.assertIn("ThreatRadius expected 100 actual <absent>", r.stdout)

    def test_numeric_and_comment(self):
        text = "# ThreatRadius = 5\n" + conf_text({"DynamicRespawn.MaxReductionRate": "0.250", "ThreatRadius": "100.0"})
        self.assertEqual(self.run_gate(text.replace("\n", "\r\n")).returncode, 0)

    def test_installers_write_the_same_keys(self):
        for name, fmt in (("Install-Testlab.ps1", '"%s=%s"'), ("setup-testlab.sh", '("%s", "%s")')):
            with open(os.path.join(HERE, name), encoding="utf-8") as fh:
                text = fh.read()
            for key, value in g.LAB_KEYS:
                self.assertIn(fmt % (key, value), text, name + " " + key)

    def test_unreadable(self):
        r = subprocess.run([sys.executable, os.path.join(HERE, "conf_lab_keys.py"), os.path.join(HERE, "nope.conf")],
                           capture_output=True, text=True)
        self.assertEqual(r.returncode, 2)


if __name__ == "__main__":
    unittest.main()
