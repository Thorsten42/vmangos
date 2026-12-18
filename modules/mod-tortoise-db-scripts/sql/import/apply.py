#!/usr/bin/env python3
"""Apply the ready-made mod-tortoise-db-scripts import package to a vmangos world database. No Turtle database needed.

    python apply.py --db p5fresh [--host 127.0.0.1] [--port 3306] [--user mangos] [--password ...] [--mysql path/to/mysql]

The database must be the pristine base (official vmangos dump db-89a0aef + the six tables of ../module_tables.sql)
and must not carry mcm_import_state yet. Steps: verify MD5SUMS, apply 00,10,20,30,40,45,46,90 in order, print the
row counts and compare them with EXPECTED.txt. Exit 0 = counts match, 1 = a step or count failed, 2 = usage.
Password: --password or the TW_DB_PASSWORD environment variable.
"""
import argparse, hashlib, os, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
FILES = ['00_schema.sql', '10_conditions.sql', '20_generic_scripts.sql', '30_hook_tables.sql', '40_references.sql',
         '45_condition_content.sql', '46_script_tables.sql', '47_legacy_shadow_rows.sql', '48_vmangos_parity_flags.sql', '49_naxx_creature_rows.sql', '50_mc_creature_rows.sql', '51_taq_creature_rows.sql', '52_raq_creature_rows.sql', '53_raid_script_name_shadow.sql', '54_raid_script_name_shadow_module_scripts.sql', '55_deal_damage_kill_datalong.sql', '56_creature_ai_missing_conditions.sql', '57_majordomo_add_counter_order.sql', '58_kt_pull_portal_z.sql', '59_kt_pull_guard_script_loaded.sql', '60_stock_conditions_repointed.sql', '61_script_callers.sql', '62_held_callers.sql', '90_state.sql']
COUNTS = [('conditions', 'SELECT COUNT(*) FROM conditions'),
          ('generic_scripts', 'SELECT COUNT(*) FROM generic_scripts'),
          ('mcm_condition_map', 'SELECT COUNT(*) FROM mcm_condition_map')]


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--db', required=True)
    ap.add_argument('--host', default='127.0.0.1')
    ap.add_argument('--port', type=int, default=3306)
    ap.add_argument('--user', default='mangos')
    ap.add_argument('--password', default=os.environ.get('TW_DB_PASSWORD', ''))
    ap.add_argument('--mysql', default='mysql')
    ap.add_argument('--skip-md5', action='store_true')
    a = ap.parse_args()
    base = [a.mysql, '-h' + a.host, '-P' + str(a.port), '-u' + a.user] + (['-p' + a.password] if a.password else [])
    if not a.skip_md5:
        sums = {}
        for line in open(os.path.join(HERE, 'MD5SUMS.txt')):
            if line.strip():
                h, n = line.split(None, 1)
                sums[n.strip().lstrip('*')] = h
        for f in FILES:
            h = hashlib.md5(open(os.path.join(HERE, f), 'rb').read()).hexdigest()
            if sums.get(f) != h:
                print('FAIL md5 of %s: file %s, MD5SUMS %s' % (f, h, sums.get(f)))
                return 1
        print('md5 ok (%d files)' % len(FILES))
    have = subprocess.run(base + ['-B', '-N', a.db, '-e', "SHOW TABLES LIKE 'mcm_import_state'"], capture_output=True, text=True)
    if have.returncode != 0:
        print('FAIL cannot read %s: %s' % (a.db, have.stderr.strip()))
        return 1
    if have.stdout.strip():
        print('FAIL %s already carries mcm_import_state: apply the package to a pristine base only' % a.db)
        return 1
    for f in FILES:
        with open(os.path.join(HERE, f), 'rb') as fh:
            r = subprocess.run(base + [a.db], stdin=fh, capture_output=True, text=True, errors='replace')
        if r.returncode != 0:
            print('FAIL applying %s: %s' % (f, r.stderr.strip()[-800:]))
            return 1
        print('applied ' + f)
    exp = dict(l.split('=') for l in open(os.path.join(HERE, 'EXPECTED.txt')).read().split() if '=' in l)
    bad = 0
    for name, q in COUNTS:
        got = subprocess.run(base + ['-B', '-N', a.db, '-e', q], capture_output=True, text=True).stdout.strip()
        ok = got == exp.get(name)
        bad += not ok
        print('%-18s %s (expected %s) %s' % (name, got, exp.get(name), 'OK' if ok else 'MISMATCH'))
    print('PACKAGE PASS' if not bad else 'PACKAGE FAIL: counts differ')
    return 1 if bad else 0


if __name__ == '__main__':
    sys.exit(main())
