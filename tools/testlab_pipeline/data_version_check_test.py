"""Small fixture test of data_version_check.py (old and new headers) and of its place in both installers."""
import os
import struct
import subprocess
import sys
import tempfile
import unittest

HERE = os.path.dirname(os.path.abspath(__file__))
SCRIPT = os.path.join(HERE, "data_version_check.py")


def build(root, map_tag=b"z1.4", vmap=b"VMAP_7.0", mmap_version=6, n=5):
    for kind in ("maps", "vmaps", "mmaps"):
        os.makedirs(os.path.join(root, kind), exist_ok=True)
    for i in range(n):
        with open(os.path.join(root, "maps", "%07d.map" % i), "wb") as f:
            f.write(b"MAPS" + map_tag + b"\0" * 8)
        for ext in (".vmtree", ".vmtile", ".vmo"):
            with open(os.path.join(root, "vmaps", "%03d%s" % (i, ext)), "wb") as f:
                f.write(vmap + b"\0" * 8)
        with open(os.path.join(root, "mmaps", "%07d.mmtile" % i), "wb") as f:
            f.write(struct.pack("<IIIII", 0x4D4D4150, 16, mmap_version, 0, 0))


def run(root, *extra):
    p = subprocess.run([sys.executable, "-I", SCRIPT, root] + list(extra), capture_output=True, text=True)
    return p.returncode, p.stdout


class DataVersion(unittest.TestCase):
    def test_new_data_passes(self):
        with tempfile.TemporaryDirectory() as d:
            build(d)
            code, out = run(d)
            self.assertEqual(code, 0, out)
            self.assertIn("data version 7.0", out)

    def test_old_vmap_fails_and_names_the_file(self):
        with tempfile.TemporaryDirectory() as d:
            build(d, vmap=b"VMAP_6.0")
            code, out = run(d)
            self.assertEqual(code, 1)
            self.assertIn("VMAP_6.0", out)
            self.assertRegex(out, r"vmaps.\d+\.vm")
            self.assertIn("Regenerate the client data", out)
            self.assertIn("this core's extractors", out)

    def test_old_map_tag_fails(self):
        with tempfile.TemporaryDirectory() as d:
            build(d, map_tag=b"z1.5")
            code, out = run(d)
            self.assertEqual(code, 1)
            self.assertRegex(out, r"maps.\d+\.map")

    def test_old_mmap_generator_fails(self):
        with tempfile.TemporaryDirectory() as d:
            build(d, mmap_version=5)
            code, out = run(d)
            self.assertEqual(code, 1)
            self.assertIn("generator v5, expected v6", out)

    def test_one_bad_file_among_many_is_found_when_it_is_in_the_sample(self):
        with tempfile.TemporaryDirectory() as d:
            build(d, n=200)
            with open(os.path.join(d, "mmaps", "%07d.mmtile" % 199), "r+b") as f:  # the last file is always sampled
                f.seek(8)
                f.write(struct.pack("<I", 4))
            code, out = run(d)
            self.assertEqual(code, 1)
            self.assertIn("0000199.mmtile", out)

    def test_missing_folder_and_empty_kind(self):
        with tempfile.TemporaryDirectory() as d:
            self.assertEqual(run(d)[0], 2)
            build(d)
            for name in os.listdir(os.path.join(d, "mmaps")):
                os.remove(os.path.join(d, "mmaps", name))
            self.assertEqual(run(d)[0], 1)


class InBothInstallers(unittest.TestCase):
    def read(self, name):
        with open(os.path.join(HERE, name), encoding="utf-8") as f:
            return f.read()

    def test_both_call_the_gate_at_the_same_places(self):
        ps1, sh = self.read("Install-Testlab.ps1"), self.read("setup-testlab.sh")
        self.assertIn("data_version_check.py", ps1)
        self.assertIn("data_version_check.py", sh)
        # data_source (preflight + copy step), extraction output, existing data layout (disabled / no-extract)
        self.assertGreaterEqual(ps1.count("Assert-ClientDataVersion -Context"), 5)
        self.assertGreaterEqual(sh.count("assert_client_data_version \""), 5)

    def test_docs_do_not_say_counts_only(self):
        root = os.path.abspath(os.path.join(HERE, "..", ".."))
        for rel in ("AGENTS.md", "docs/INSTALLER-V2.md", "README.md"):
            with open(os.path.join(root, rel), encoding="utf-8") as f:
                self.assertNotIn("counts only", f.read(), rel)
                


if __name__ == "__main__":
    unittest.main()
