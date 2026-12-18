#!/usr/bin/env python3
"""Unit tests of the module drift gate: python -m unittest tools/mcm/module_drift_test.py"""
import os, subprocess, sys, tempfile, unittest
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import module_drift as D

BODY = 'void A()\n{\n    x = 1;\n    Cast(5);\n}\n'


def w(root, rel, text):
    p = os.path.join(root, rel)
    os.makedirs(os.path.dirname(p), exist_ok=True)
    open(p, 'w', newline='').write(text)


class Drift(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self.tmp.cleanup)
        self.ref = os.path.join(self.tmp.name, 'ref')
        self.mods = os.path.join(self.tmp.name, 'modules')
        os.makedirs(self.ref)
        for c in (['init', '-q'], ['config', 'user.name', 't'], ['config', 'user.email', 't@t']):
            subprocess.run(['git', '-C', self.ref] + c, check=True)
        w(self.ref, 'modules/mod-a/a.cpp', '#include "x.h"\nnamespace N {\n' + BODY + '}\n')
        w(self.ref, 'modules/mod-wboss-b/b.cpp', BODY)
        subprocess.run(['git', '-C', self.ref, 'add', '-A'], check=True)
        subprocess.run(['git', '-C', self.ref, 'commit', '-q', '-m', 'ref'], check=True)
        subprocess.run(['git', '-C', self.ref, 'branch', '-M', 'main'], check=True)
        w(self.mods, 'mod-a/a.cpp', BODY)
        w(self.mods, 'mod-event-b/b.cpp', BODY)

    def run_check(self, allow=(), only=None):
        return D.check(self.ref, 'main', self.mods, set(allow), only)

    def test_identical_passes(self):
        self.assertEqual(self.run_check(), [])

    def test_comment_namespace_signature_difference_passes(self):
        w(self.mods, 'mod-a/a.cpp', '// note\n#include "y.h"\nnamespace Q\n{\n' + BODY +
          'void SpellHit(Unit* a, SpellEntry const* b) {}\n}  // namespace Q\n')
        self.assertEqual(self.run_check(), [])

    def test_behavioural_line_fails(self):
        w(self.mods, 'mod-a/a.cpp', BODY.replace('Cast(5)', 'Cast(6)'))
        f = self.run_check()
        self.assertEqual([(x['module'], x['file'], x['kind']) for x in f], [('mod-a', 'a.cpp', 'diff')])
        self.assertEqual(f[0]['lines'], 2)
        self.assertIn('ref', f[0]['commit'])

    def test_allow_listed_passes(self):
        w(self.mods, 'mod-a/a.cpp', BODY.replace('Cast(5)', 'Cast(6)'))
        self.assertEqual(self.run_check([('mod-a', 'a.cpp')]), [])

    def test_rename_event_wboss_passes(self):
        self.assertEqual(self.run_check(only='mod-event-b'), [])

    def test_local_only_and_missing_reference_file_reported(self):
        w(self.mods, 'mod-a/extra.h', 'int z;\n')
        w(self.mods, 'mod-zz/z.cpp', BODY)
        kinds = {(x['module'], x['file']): x['kind'] for x in self.run_check()}
        self.assertEqual(kinds, {('mod-a', 'extra.h'): 'local-only', ('mod-zz', '*'): 'no-reference'})

    def test_reference_file_we_lack_is_reported(self):
        os.remove(os.path.join(self.mods, 'mod-a', 'a.cpp'))
        self.assertEqual([x['kind'] for x in self.run_check()], ['ref-only'])

    def test_exit_codes(self):
        base = ['--reference', self.ref, '--ref', 'main', '--modules-dir', self.mods, '--allow', os.devnull]
        self.assertEqual(D.main(base), 0)
        w(self.mods, 'mod-a/a.cpp', BODY.replace('Cast(5)', 'Cast(6)'))
        self.assertEqual(D.main(base), 1)
        self.assertEqual(D.main(['--reference', self.ref, '--ref', 'nope', '--modules-dir', self.mods]), 2)


if __name__ == '__main__':
    unittest.main()
