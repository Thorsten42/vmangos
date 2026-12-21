#!/usr/bin/env python3
"""Proves the rows package is applied in the same order after the content moved to the database repository.

Before: the package folder of the base ref (git history) and the order lists of that ref's installer and apply.py.
After:  this checkout (mechanism files + apply.py + installer) and the database repository's sql/rows_package.
The two orders are built the way Install-Testlab.ps1 builds them (pre names, overlay names, the database repository's
90_repo_newer_values, the remaining package files in name order, 97) and the way apply.py lists them (FILES).
They must be equal, except for the intended differences, which are named below. Each one is applied to the base ref's
order only while the base ref still lacks it, so against a base that already has it (or the tree itself) it is a no-op and
the check reports 'no difference':
  - 47_legacy_shadow_rows.sql of an old base ref was split: the CREATE of mcm_drop_legacy_script is now
    47_drop_legacy_script_table.sql (directly before it);
  - 91_content_version.sql is new for an old base ref (directly after 90_state.sql);
  - MOVED: 53_raid_script_name_shadow.sql, 56_creature_ai_missing_conditions.sql and 60_stock_conditions_repointed.sql left the
    overlay list of the installers (ps1, sh) and run in the name-ordered loop with the other package files (after 49-52, 57-59).
    apply.py FILES is not touched by the move and must stay equal.

    python package_order_check.py --db-repo <database repository> [--base-ref origin/main]
"""
import argparse, os, re, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '..', '..'))
IMPORT = 'modules/mod-tortoise-db-scripts/sql/import'
PS1 = 'tools/testlab_pipeline/Install-Testlab.ps1'
SH = 'tools/testlab_pipeline/setup-testlab.sh'
NEW_SPLIT = '47_drop_legacy_script_table.sql'
NEW_FILE = '91_content_version.sql'
MOVED = ('53_raid_script_name_shadow.sql', '56_creature_ai_missing_conditions.sql', '60_stock_conditions_repointed.sql')


def git(*a):
    return subprocess.run(['git', '-C', ROOT] + list(a), capture_output=True, check=True).stdout.decode('utf-8', 'replace').replace('\r\n', '\n')


def names(text, var):
    m = re.search(r'\$%s = @\(([^)]*)\)' % var, text)
    return re.findall(r'"([^"]+)"', m.group(1))


def sh_names(text, var):
    m = re.search(r'%s=\(([^)]*)\)' % var, text)
    return m.group(1).split()


def install_order(files, pre, overlay):
    """The order of the package files: 4/8 pre, 6/8 overlay names, 6/8 the other files in name order (the database repository's
    overlay 90_repo_newer_values sits between the last two groups, 97_dangling_conditions and 98_gnomeregan_upstream after them)."""
    follow = sorted(f for f in files if f not in pre and f not in overlay)
    return list(pre) + ['<converters C1..C7>'] + list(overlay) + ['<db repo overlay/90_repo_newer_values>'] + follow + ['<db repo overlay/97_dangling_conditions>', '<db repo overlay/98_gnomeregan_upstream>']


def moved_out(overlay):
    """The intended move: the base ref's overlay list without the moved files (they fall into the name-ordered loop)."""
    return [n for n in overlay if n not in MOVED]


def apply_files(text):
    m = re.search(r'FILES = \[(.*?)\]', text, re.S)
    return re.findall(r"'([^']+\.sql)'", m.group(1))


def expand_before(seq):
    out = []
    for i, n in enumerate(seq):
        if n == '47_legacy_shadow_rows.sql' and NEW_SPLIT not in seq:
            out.append(NEW_SPLIT)
        out.append(n)
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--db-repo', required=True, help='the database repository checkout (has sql/rows_package)')
    ap.add_argument('--base-ref', default='origin/main')
    a = ap.parse_args()
    before_files = sorted(f.split('/')[-1] for f in git('ls-tree', '--name-only', a.base_ref, IMPORT + '/').split() if re.match(r'[0-9]{2}_.*\.sql$', f.split('/')[-1]))
    after_files = sorted(f for d in (os.path.join(ROOT, IMPORT), os.path.join(a.db_repo, 'sql', 'rows_package')) for f in os.listdir(d) if re.match(r'[0-9]{2}_.*\.sql$', f))
    if NEW_SPLIT in before_files:
        # the base ref is already past the move of the content to the database repository: its package files live there too
        before_files = sorted(set(before_files) | set(f for f in os.listdir(os.path.join(a.db_repo, 'sql', 'rows_package')) if re.match(r'[0-9]{2}_.*\.sql$', f)))
    if len(after_files) != len(set(after_files)):
        print('FAIL a package file is in both folders'); return 1
    ps_before, ps_after = git('show', a.base_ref + ':' + PS1), open(os.path.join(ROOT, PS1), encoding='utf-8').read().replace('\r\n', '\n')
    sh_before, sh_after = git('show', a.base_ref + ':' + SH), open(os.path.join(ROOT, SH), encoding='utf-8').read()
    ap_before, ap_after = git('show', a.base_ref + ':' + IMPORT + '/apply.py'), open(os.path.join(ROOT, IMPORT, 'apply.py'), encoding='utf-8').read()
    bad = 0

    def same(label, before, after, expand=True):
        nonlocal bad
        b = expand_before(before) if expand else list(before)
        x = [n for n in after if n != NEW_FILE or NEW_FILE in b]
        ok = b == x
        bad += not ok
        print('%-34s %s (%d entries)' % (label, 'EQUAL' if ok else 'DIFFERENT', len(x)))
        if not ok:
            for i, (p, q) in enumerate(zip(b + [None] * 99, x + [None] * 99)):
                if p != q:
                    print('  first difference at %d: before %s, after %s' % (i, p, q)); break

    ib = install_order(before_files, names(ps_before, 'preNames'), moved_out(names(ps_before, 'overlayNames')))
    ia = install_order(after_files, names(ps_after, 'preNames'), names(ps_after, 'overlayNames'))
    same('installer (ps1) order', ib, ia)
    sb = install_order(before_files, sh_names(sh_before, 'pre_names'), moved_out(sh_names(sh_before, 'overlay_names')))
    sa = install_order(after_files, sh_names(sh_after, 'pre_names'), sh_names(sh_after, 'overlay_names'))
    same('installer (sh) order', sb, sa)
    same('apply.py FILES (rows selection)', apply_files(ap_before), apply_files(ap_after))
    # every name the installer lists must exist in one of the two folders, and the 91 file sits directly after 90_state
    for label, lst in (('ps1', names(ps_after, 'preNames') + names(ps_after, 'overlayNames')), ('sh', sh_names(sh_after, 'pre_names') + sh_names(sh_after, 'overlay_names')), ('apply.py', apply_files(ap_after))):
        miss = [n for n in lst if n not in after_files]
        bad += bool(miss)
        print('%-34s %s' % (label + ' names all exist', 'OK' if not miss else 'MISSING ' + ', '.join(miss)))
    # the move: the moved files are in no overlay list of the installers any more, and each one is in the name-ordered loop
    for label, ov, pre in (('ps1', names(ps_after, 'overlayNames'), names(ps_after, 'preNames')), ('sh', sh_names(sh_after, 'overlay_names'), sh_names(sh_after, 'pre_names'))):
        stuck = [n for n in MOVED if n in ov or n in pre]
        lost = [n for n in MOVED if n not in after_files]
        bad += bool(stuck or lost)
        print('%-34s %s' % (label + ' moved files in the loop', 'OK' if not (stuck or lost) else 'STILL LISTED ' + ', '.join(stuck) + ' MISSING ' + ', '.join(lost)))
    fa = apply_files(ap_after)
    ok = fa[fa.index('90_state.sql') + 1] == NEW_FILE and fa.index(NEW_SPLIT) + 1 == fa.index('47_legacy_shadow_rows.sql')
    bad += not ok
    print('%-34s %s' % ('intended differences placed', 'OK' if ok else 'WRONG'))
    print('order before (ps1):', ' '.join(ib))
    print('order after  (ps1):', ' '.join(ia))
    print('ORDER CHECK PASS' if not bad else 'ORDER CHECK FAIL')
    return 1 if bad else 0


if __name__ == '__main__':
    sys.exit(main())
