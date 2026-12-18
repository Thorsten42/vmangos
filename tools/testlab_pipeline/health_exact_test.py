import os
import sys
import unittest

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import health_exact as g


class HealthExact(unittest.TestCase):
    def test_core_formula(self):
        self.assertEqual(g.core_health(2665, 604.29), 1610433)

    def test_compare(self):
        cls = {(2, 63): 2665}
        # 604.28967 -> 1610432; 604.29 -> 1610433; multiplier 1 -> 2665
        tpl = [(1, 2, 63, g.f32(1610432 / 2665)), (2, 2, 63, 604.29), (3, 2, 63, 1.0), (50516, 2, 63, 1.0), (9, 2, 63, 1.0)]
        ref = {1: 1610432, 2: 1610432, 3: 133250, 50516: 110000000}
        n, wrong, exc = g.compare(tpl, cls, ref)
        self.assertEqual(n, 4)
        self.assertEqual([w[0] for w in wrong], [2, 3])
        self.assertEqual([x[0] for x in exc], [50516])

    def test_tsv_is_well_formed(self):
        ref = g.read_tsv(os.path.join(HERE, "health_exact_expected.tsv"))
        self.assertGreater(len(ref), 400)
        self.assertEqual(ref[14599], 133250)
        self.assertTrue(all(v > 0 for v in ref.values()))


if __name__ == "__main__":
    unittest.main()
