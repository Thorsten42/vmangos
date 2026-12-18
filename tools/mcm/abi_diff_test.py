#!/usr/bin/env python3
"""Unit tests of the abi_diff padding-fill rule: python tools/mcm/abi_diff_test.py"""
import os, sys, unittest
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import abi_diff as D

BASE = "S size 16 strict\n  at 0 a\n  at 4 b\n  at 12 c\n"


class PaddingFill(unittest.TestCase):
    def ok(self, new): return D.padding_fill(D.parse_layout(BASE)['S'], D.parse_layout(new)['S'])

    def test_new_member_same_size_is_minor(self):
        self.assertTrue(self.ok("S size 16 strict\n  at 0 a\n  at 4 b\n  at 8 t\n  at 12 c\n"))

    def test_size_growth_is_major(self):
        self.assertFalse(self.ok("S size 24 strict\n  at 0 a\n  at 4 b\n  at 12 c\n  at 16 t\n"))

    def test_moved_member_is_major(self):
        self.assertFalse(self.ok("S size 16 strict\n  at 0 a\n  at 8 b\n  at 12 c\n  at 4 t\n"))

    def test_removed_member_is_major(self):
        self.assertFalse(self.ok("S size 16 strict\n  at 0 a\n  at 8 t\n  at 12 c\n"))

    def test_unchanged_is_not_a_fill(self):
        self.assertFalse(self.ok(BASE))


class PreFreeze(unittest.TestCase):
    E = D.parse_corrections("# c\nA 70 why one\nB 70 other  # tail\n")
    def maj(self, *names): return [D.layout_finding(n, '%s: size 1 -> 2' % n) for n in names]

    def test_parse(self):
        self.assertEqual(self.E, [('A', 70, 'why one'), ('B', 70, 'other')])

    def test_downgrade_listed_class_and_minor(self):
        left, used = D.apply_corrections(self.maj('A', 'B'), self.E, 70)
        self.assertEqual(left, []); self.assertEqual([c for c, _ in used], ['A', 'B'])

    def test_wrong_class_stays_major(self):
        left, used = D.apply_corrections(self.maj('A', 'Z'), self.E, 70)
        self.assertEqual([str(f) for f in left], ['Z: size 1 -> 2']); self.assertEqual([c for c, _ in used], ['A'])

    def test_wrong_minor_stays_major(self):
        left, used = D.apply_corrections(self.maj('A'), self.E, 71)
        self.assertEqual(len(left), 1); self.assertEqual(used, [])

    def test_non_layout_finding_never_downgraded(self):
        left, _ = D.apply_corrections(['A: X removed'], self.E, 70)
        self.assertEqual(len(left), 1)

    def test_refused_after_tag_or_frozen_marker(self):
        import tempfile, subprocess
        with tempfile.TemporaryDirectory() as d:
            subprocess.run(['git', '-C', d, 'init', '-q'], check=True)
            subprocess.run(['git', '-C', d, '-c', 'user.name=t', '-c', 'user.email=t@t', 'commit', '-q', '--allow-empty', '-m', 'x'], check=True)
            self.assertIsNone(D.corrections_refused(d, self.E))
            self.assertIsNone(D.corrections_refused(d, []))
            os.makedirs(os.path.join(d, 'abi')); open(os.path.join(d, D.FROZEN), 'w').close()
            self.assertIn('FROZEN', D.corrections_refused(d, self.E))
            os.remove(os.path.join(d, D.FROZEN))
            subprocess.run(['git', '-C', d, 'tag', 'mcm-api-1.0'], check=True)
            self.assertIn('mcm-api-1.0', D.corrections_refused(d, self.E))
            self.assertIsNone(D.corrections_refused(d, []))


if __name__ == '__main__':
    unittest.main()
