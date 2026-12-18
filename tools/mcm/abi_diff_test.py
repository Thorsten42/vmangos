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


if __name__ == '__main__':
    unittest.main()
