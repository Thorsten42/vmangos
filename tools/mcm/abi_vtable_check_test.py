#!/usr/bin/env python3
"""Tests of the vtable gate: python tools/mcm/abi_vtable_check_test.py"""
import os, sys, unittest
from collections import Counter
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import abi_vtable_check as V

HDR = """
// virtual Fake() comment
class A : public B
{
public:
    ~A() override {}
    virtual void Foo(int x = f(1)) { if (x) { y(); } }
    void Bar() override;
    uint32 Baz() const final { return 1; }
    virtual bool Pure() const = 0;
    virtual bool operator==(A const&) const;
    void Plain();
    int m_x = 0;
private:
    virtual void Hidden() {}
};
class Fwd;
"""
DUMP = """A size 8 strict
  at 0 m
vtable A
  slot 0 A::{dtor}
  slot 1 B::Other
  slot 2 A::Foo
  slot 3 A::Foo
vtable C
  slot 0 C::X
"""


class Gate(unittest.TestCase):
    def virt(self):
        return V.body_virtuals(V.class_bodies(V.strip_noise(HDR), 'A')[0])

    def test_body_scan(self):
        self.assertEqual(self.virt(), Counter({'{dtor}': 1, 'Foo': 1, 'Bar': 1, 'Baz': 1, 'Pure': 1, 'Hidden': 1}))

    def test_forward_declaration_has_no_body(self):
        self.assertEqual(V.class_bodies(V.strip_noise(HDR), 'Fwd'), [])

    def test_dump_owned_slots_only(self):
        d = V.parse_dump_vtables(DUMP)
        self.assertEqual(d['A'], Counter({'{dtor}': 1, 'Foo': 2}))
        self.assertEqual(d['C'], Counter({'X': 1}))

    def test_header_only_and_dump_only(self):
        d = V.parse_dump_vtables(DUMP)
        r = V.compare(['A', 'C'], d, {'A': self.virt(), 'C': Counter()})
        self.assertTrue(any(f.startswith('A::Bar') and 'declared virtual' in f for f in r))
        self.assertTrue(any(f.startswith('A::Foo') for f in r))       # 1 in header, 2 slots
        self.assertTrue(any(f.startswith('C::X') for f in r))
        self.assertFalse(any('{dtor}' in f for f in r))

    def test_allow_list(self):
        al = V.parse_allow("A\tBar\theader\nA\tFoo\tdump # note\n")
        d = V.parse_dump_vtables(DUMP)
        r = V.compare(['A'], d, {'A': self.virt()}, al)
        self.assertFalse(any(f.startswith(('A::Bar', 'A::Foo')) for f in r))
        self.assertTrue(any(f.startswith('A::Baz') for f in r))

    def test_strict_list(self):
        self.assertEqual(V.strict_classes("#define MCM_ABI_STRICT_LIST(X) \\\n    X(A) X(B) \\\n    X(C)\n#define Z"), ['A', 'B', 'C'])


if __name__ == '__main__':
    unittest.main()
