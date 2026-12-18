"""Test of the condition load-time validation (ObjectMgr::LoadConditions + ConditionEntry::IsValid) for composite conditions.

It MIRRORS the C++ algorithm (IsValid existence checks in id order, dangling erase to a fixpoint, DFS cycle erase, dangling erase again);
it does not run the C++. Rows come from a scratch DB so the table shape is the real one.

  python tools/mcm/condition_load_test.py [--mysql PATH] [--host 127.0.0.1] [--port 3317]      (exit 0 = all cases pass)
"""
import argparse, subprocess, sys

NOT, AND, OR = -3, -1, -2   # CONDITION_NOT / AND / OR (type < 0)
TRUE_COND = 0               # a plain leaf condition (type 0 of the table is not composite)


def operands(c):
    t, v1, v2, v3, v4 = c
    if t == NOT:
        return [v1]
    if t in (AND, OR):
        return [v1, v2] + ([v3] if v3 else []) + ([v4] if v4 else [])
    return []


def load(rows):
    st = dict(rows)                                   # id -> (type, v1, v2, v3, v4)
    for i in sorted(st):                              # IsValid: operand exists (NOT: no ordering demanded; AND/OR: v1, v2, v3 must exist)
        c = st[i]
        if c[0] == NOT and c[1] not in st:
            del st[i]
        elif c[0] in (AND, OR) and (c[1] not in st or c[2] not in st or (c[3] and c[3] not in st)):
            del st[i]

    def dangling():
        while True:
            gone = [i for i in sorted(st) if any(o not in st for o in operands(st[i]))]
            if not gone:
                return
            for i in gone:
                st.pop(i, None)

    dangling()
    colour, cyc = {}, []
    for root in sorted(st):
        if root not in st or colour.get(root):
            continue
        stack = [[root, operands(st[root]), 0]]
        colour[root] = 1
        while stack:
            f = stack[-1]
            if f[2] >= len(f[1]):
                colour[f[0]] = 2
                stack.pop()
                continue
            o = f[1][f[2]]
            f[2] += 1
            if o not in st or colour.get(o) == 2:
                continue
            if colour.get(o) == 1:
                k = next(n for n in range(len(stack) - 1, -1, -1) if stack[n][0] == o)
                cyc += [s[0] for s in stack[k:]]
                continue
            colour[o] = 1
            stack.append([o, operands(st[o]), 0])
    for i in cyc:
        st.pop(i, None)
    if cyc:
        dangling()
    return set(st)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--mysql', default='C:/WOW/source/tortoise-wow_AIBot/server/mariadb-10.3.39-winx64/bin/mysql.exe')
    ap.add_argument('--host', default='127.0.0.1')
    ap.add_argument('--port', default='3317')
    a = ap.parse_args()
    db = 'mcm_c9_scratch_cond'

    def sql(q):
        r = subprocess.run([a.mysql, '-h', a.host, '-P', a.port, '-umangos', '-pmangos', '-N', '-B', '-e', q], capture_output=True, text=True)
        if r.returncode:
            sys.exit(r.stderr)
        return [l.split('\t') for l in r.stdout.splitlines()]

    cases = [  # name, rows {id: (type, v1, v2, v3, v4)}, expected surviving ids
        ('NOT with a lower operand loads', {5: (0, 0, 0, 0, 0), 9: (NOT, 5, 0, 0, 0)}, {5, 9}),
        ('NOT with a HIGHER operand id loads', {3: (NOT, 8, 0, 0, 0), 8: (0, 0, 0, 0, 0)}, {3, 8}),
        ('NOT with a missing operand is erased', {3: (NOT, 8, 0, 0, 0)}, set()),
        ('NOT of NOT, ids descending, loads', {1: (NOT, 2, 0, 0, 0), 2: (NOT, 3, 0, 0, 0), 3: (0, 0, 0, 0, 0)}, {1, 2, 3}),
        ('cycle NOT<->NOT is erased', {1: (NOT, 2, 0, 0, 0), 2: (NOT, 1, 0, 0, 0), 7: (0, 0, 0, 0, 0)}, {7}),
        ('NOT self reference is erased', {4: (NOT, 4, 0, 0, 0), 7: (0, 0, 0, 0, 0)}, {7}),
        ('cycle through AND is erased, its user too', {1: (AND, 2, 7, 0, 0), 2: (NOT, 1, 0, 0, 0), 5: (NOT, 2, 0, 0, 0), 7: (0, 0, 0, 0, 0)}, {7}),
        ('operand erased as a cycle member leaves no dangling user', {1: (NOT, 2, 0, 0, 0), 2: (NOT, 1, 0, 0, 0), 3: (OR, 1, 7, 0, 0), 7: (0, 0, 0, 0, 0)}, {7}),
        ('diamond (shared operand, no cycle) loads', {1: (AND, 2, 3, 0, 0), 2: (NOT, 4, 0, 0, 0), 3: (NOT, 4, 0, 0, 0), 4: (0, 0, 0, 0, 0)}, {1, 2, 3, 4}),
    ]
    sql('DROP DATABASE IF EXISTS %s' % db)
    sql('CREATE DATABASE %s' % db)
    sql('CREATE TABLE %s.c (id INT, t INT, v1 INT, v2 INT, v3 INT, v4 INT)' % db)
    bad = 0
    for name, rows, want in cases:
        sql('TRUNCATE %s.c' % db)
        sql('INSERT INTO %s.c VALUES %s' % (db, ','.join('(%d,%d,%d,%d,%d,%d)' % ((i,) + v) for i, v in rows.items())))
        got = load({int(r[0]): tuple(int(x) for x in r[1:]) for r in sql('SELECT * FROM %s.c' % db)})
        ok = got == want
        bad += not ok
        print('%s  %s%s' % ('PASS' if ok else 'FAIL', name, '' if ok else '  got %s want %s' % (sorted(got), sorted(want))))
    sql('DROP DATABASE %s' % db)
    sys.exit(1 if bad else 0)


main()
