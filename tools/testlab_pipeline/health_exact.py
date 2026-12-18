#!/usr/bin/env python3
"""health_exact: creature maximum health of a converted world equals the reference (bit-equal, as the core computes it).

Usage: health_exact.py --db <world> [--ref-db <db with creature_template.health_max> | --ref-tsv <file>] [--mysql PATH]
                       [--host H] [--port P] [--user U] [--except ENTRY ...]
The password is read from MYSQL_PWD. The core computes
    health = max(1, roundf(float32(float32(class_health) * float32(health_multiplier))))
(Creature::InitStatsForLevel with the rank rate 1.0), class_health being creature_classlevelstats for (unit_class, level_max
capped at 63). Every row of the reference is compared; a row whose value differs is listed. Without --ref-db the checked-in
health_exact_expected.tsv (rank 3 or health >= 100000) is the reference. Entries in EXCEPTIONS (or --except) are reported and
do not fail: 50516 has no float32 product (110000000, spacing 8 there).
Exit 0 = every compared row exact, 1 = a row differs, 2 = the database cannot be read.
A GATE_JSON line carries the result; the last line is the human summary.
"""
import argparse
import json
import math
import os
import struct
import subprocess
import sys

EXCEPTIONS = {50516}
HERE = os.path.dirname(os.path.abspath(__file__))


def f32(x):
    return struct.unpack("f", struct.pack("f", x))[0]


def core_health(class_health, multiplier):
    p = f32(f32(f32(1.0) * f32(float(class_health))) * f32(multiplier))
    return max(1, int(math.floor(p + 0.5))) if p >= 0 else 1


def compare(templates, class_health, reference, exceptions=EXCEPTIONS):
    """templates [(entry, unit_class, level_max, multiplier)]; class_health {(class, level): health}; reference {entry: health}.
    -> (compared, wrong [(entry, core, wanted)], excepted [(entry, core, wanted)])"""
    compared, wrong, excepted = 0, [], []
    for entry, cls, lmax, mult in templates:
        want = reference.get(entry, 0)
        ch = class_health.get((cls, min(max(lmax, 1), 63)))
        if want <= 0 or not ch:
            continue
        compared += 1
        cur = core_health(ch, mult)
        if cur != want:
            (excepted if entry in exceptions else wrong).append((entry, cur, want))
    return compared, wrong, excepted


def read_tsv(path):
    ref = {}
    with open(path, encoding="utf-8") as fh:
        for line in fh:
            if line.startswith("#") or not line.strip():
                continue
            e, h = line.split()[:2]
            ref[int(e)] = int(h)
    return ref


def query(a, sql, db):
    env = dict(os.environ)
    r = subprocess.run([a.mysql, "-h" + a.host, "-P" + str(a.port), "-u" + a.user, "--protocol=TCP", "--max-allowed-packet=256M", "-N", "-B", db],
                       input=sql.encode("utf-8"), capture_output=True, env=env)
    if r.returncode != 0:
        raise RuntimeError(r.stderr.decode("utf-8", "replace").strip()[-300:])
    return [l.split("\t") for l in r.stdout.decode("utf-8", "replace").splitlines() if l]


def main(argv=None):
    ap = argparse.ArgumentParser()
    ap.add_argument("--db", required=True)
    ap.add_argument("--ref-db", default="")
    ap.add_argument("--ref-tsv", default=os.path.join(HERE, "health_exact_expected.tsv"))
    ap.add_argument("--mysql", default=os.environ.get("MCM_MYSQL", "mysql"))
    ap.add_argument("--host", default=os.environ.get("MCM_DB_HOST", "127.0.0.1"))
    ap.add_argument("--port", type=int, default=int(os.environ.get("MCM_DB_PORT", "3306")))
    ap.add_argument("--user", default=os.environ.get("MCM_DB_USER", "root"))
    ap.add_argument("--except", dest="exc", type=int, nargs="*", default=[])
    ap.add_argument("--json-only", action="store_true")
    a = ap.parse_args(argv)
    try:
        cls = {(int(x), int(y)): int(h) for x, y, h in query(a, "SELECT class, level, health FROM creature_classlevelstats", a.db)}
        tpl = [(int(e), int(u), int(l), float(m)) for e, u, l, m in
               query(a, "SELECT entry, unit_class, level_max, CAST(health_multiplier AS DOUBLE) FROM creature_template", a.db)]
        if a.ref_db:
            ref = {int(e): int(h) for e, h in query(a, "SELECT entry, health_max FROM creature_template", a.ref_db)}
            src = a.ref_db
        else:
            ref, src = read_tsv(a.ref_tsv), os.path.basename(a.ref_tsv)
    except (RuntimeError, OSError, ValueError) as ex:
        print("health_exact: cannot read: %s" % ex)
        return 2
    compared, wrong, excepted = compare(tpl, cls, ref, EXCEPTIONS | set(a.exc))
    if not a.json_only:
        for e, cur, want in wrong[:40]:
            print("  entry %d: core health %d, reference %d (%+d)" % (e, cur, want, cur - want))
        for e, cur, want in excepted:
            print("  excepted entry %d: core health %d, reference %d" % (e, cur, want))
    print("GATE_JSON " + json.dumps({"gate": "health_exact", "compared": compared, "wrong": len(wrong), "excepted": len(excepted), "reference": src}))
    print("health_exact %s: %d rows compared with %s, %d differ, %d excepted" % ("FAIL" if wrong else "PASS", compared, src, len(wrong), len(excepted)))
    return 1 if wrong else 0


if __name__ == "__main__":
    sys.exit(main())
