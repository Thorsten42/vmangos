#!/usr/bin/env python3
"""Tests of the enum comparison gate: python tools/mcm/enum_compare_test.py"""
import os, sys, unittest
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import enum_compare as E

SRC = """
// c
enum Flags
{
    F_NONE = 0x000,
    F_A = 0x001, // a
    F_B = 0x002,
    F_C = F_A | F_B,
    F_NEXT,
    F_BIG = 0x2000000,
};
"""


class T(unittest.TestCase):
    def test_parse(self):
        v = E.parse_enum(SRC, "Flags")
        self.assertEqual(v["F_C"], 3)
        self.assertEqual(v["F_NEXT"], 4)
        self.assertEqual(v["F_BIG"], 0x2000000)

    def test_equal(self):
        a = E.parse_enum(SRC, "Flags")
        self.assertEqual(E.compare(a, dict(a), "Flags", {})[0], [])

    def test_value_and_missing(self):
        a = E.parse_enum(SRC, "Flags")
        b = dict(a); b["F_B"] = 4; del b["F_BIG"]
        p, _ = E.compare(a, b, "Flags", {})
        self.assertEqual(len(p), 2)

    def test_allow(self):
        a = E.parse_enum(SRC, "Flags")
        b = dict(a); b["F_B"] = 4
        p, used = E.compare(a, b, "Flags", {("Flags", "F_B"): "known"})
        self.assertEqual(p, [])
        self.assertEqual(used, {("Flags", "F_B")})

    def test_missing_enum(self):
        with self.assertRaises(ValueError):
            E.parse_enum(SRC, "Other")


if __name__ == "__main__":
    unittest.main()
