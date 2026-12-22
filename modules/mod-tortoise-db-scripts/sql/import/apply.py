#!/usr/bin/env python3
"""Apply the rows import package to a vmangos world database. No Turtle database needed.

    python apply.py --db p5fresh --package-dir <database repository>/sql/rows_package [--host 127.0.0.1] [--port 3306] [--user mangos] [--password ...] [--mysql path/to/mysql]

The package lives in two directories: this one holds the module's own mechanism files (00_schema, 47_drop_legacy_script_table,
55_deal_damage_kill_datalong, 90_state, MD5SUMS.txt), --package-dir (or the environment variable MCM_ROWS_PACKAGE_DIR) holds the content
of the database repository (everything else, its MD5SUMS.txt, EXPECTED.txt). The files are applied in the order of FILES below.
The database must be the pristine base (official vmangos dump db-89a0aef + the six tables of ../module_tables.sql)
and must not carry mcm_import_state yet. Steps: verify both MD5SUMS, apply the files in order, print the
row counts and compare them with EXPECTED.txt. Exit 0 = counts match, 1 = a step or count failed, 2 = usage.
Password: --password or the TW_DB_PASSWORD environment variable.
"""
import argparse, hashlib, os, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
# The module's own files (the mechanism); every other file of FILES is read from the package directory.
MECHANISM = ['00_schema.sql', '47_drop_legacy_script_table.sql', '55_deal_damage_kill_datalong.sql', '90_state.sql']
FILES = ['00_schema.sql', '10_conditions.sql', '20_generic_scripts.sql', '30_hook_tables.sql', '40_references.sql',
         '45_condition_content.sql', '46_script_tables.sql', '47_drop_legacy_script_table.sql', '47_legacy_shadow_rows.sql', '48_vmangos_parity_flags.sql', '49_naxx_creature_rows.sql', '50_mc_creature_rows.sql', '51_taq_creature_rows.sql', '52_raq_creature_rows.sql', '53_raid_script_name_shadow.sql', '54_raid_script_name_shadow_module_scripts.sql', '55_deal_damage_kill_datalong.sql', '56_creature_ai_missing_conditions.sql', '57_majordomo_add_counter_order.sql', '58_kt_pull_portal_z.sql', '59_kt_pull_guard_script_loaded.sql', '60_stock_conditions_repointed.sql', '61_script_callers.sql', '62_held_callers.sql', '90_state.sql', '91_content_version.sql']
COUNTS = [('conditions', 'SELECT COUNT(*) FROM conditions'),
          ('generic_scripts', 'SELECT COUNT(*) FROM generic_scripts'),
          ('mcm_condition_map', 'SELECT COUNT(*) FROM mcm_condition_map'),
          ('gossip_menu', 'SELECT COUNT(*) FROM gossip_menu WHERE entry IN (202,30185,30187,30189,30191,30193,41285,60077,61001,62498,1201800,1201801,1201802,5502902)'),
          ('gossip_menu_option', 'SELECT COUNT(*) FROM gossip_menu_option WHERE menu_id IN (202,30185,30187,30189,30191,30193,41285,60077,61001,62498,1201800,1201801,1201802,5502902)')]


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--db', required=True)
    ap.add_argument('--package-dir', default=os.environ.get('MCM_ROWS_PACKAGE_DIR', ''), help='the database repository\'s sql/rows_package; env MCM_ROWS_PACKAGE_DIR')
    ap.add_argument('--host', default='127.0.0.1')
    ap.add_argument('--port', type=int, default=3306)
    ap.add_argument('--user', default='mangos')
    ap.add_argument('--password', default=os.environ.get('TW_DB_PASSWORD', ''))
    ap.add_argument('--mysql', default='mysql')
    ap.add_argument('--skip-md5', action='store_true')
    a = ap.parse_args()
    if not a.package_dir or not os.path.isdir(a.package_dir):
        print('FAIL no rows package directory: pass --package-dir <database repository>/sql/rows_package (or set MCM_ROWS_PACKAGE_DIR)')
        return 2
    def path(f):
        return os.path.join(HERE if f in MECHANISM else a.package_dir, f)
    base = [a.mysql, '-h' + a.host, '-P' + str(a.port), '-u' + a.user] + (['-p' + a.password] if a.password else [])
    if not a.skip_md5:
        sums = {}
        for d in (HERE, a.package_dir):
            for line in open(os.path.join(d, 'MD5SUMS.txt')):
                if line.strip():
                    h, n = line.split(None, 1)
                    sums[n.strip().lstrip('*')] = h
        for f in FILES:
            if not os.path.isfile(path(f)):
                print('FAIL missing package file %s' % path(f))
                return 1
            h = hashlib.md5(open(path(f), 'rb').read()).hexdigest()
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
        with open(path(f), 'rb') as fh:
            r = subprocess.run(base + [a.db], stdin=fh, capture_output=True, text=True, errors='replace')
        if r.returncode != 0:
            print('FAIL applying %s: %s' % (f, r.stderr.strip()[-800:]))
            return 1
        print('applied ' + f)
    exp = dict(l.split('=') for l in open(os.path.join(a.package_dir, 'EXPECTED.txt')).read().split() if '=' in l)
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
