"""Tests of package_order_check.py: the helpers, and the whole check against the tree itself (base == tree: no difference)."""
import os, subprocess, sys, tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import package_order_check as poc  # noqa: E402

IMPORT_DIR = os.path.join(poc.ROOT, poc.IMPORT)


def test_moved_out_drops_only_the_moved_files():
    ov = ['40_a.sql', '53_raid_script_name_shadow.sql', '55_x.sql', '56_creature_ai_missing_conditions.sql', '60_stock_conditions_repointed.sql', '90_state.sql']
    assert poc.moved_out(ov) == ['40_a.sql', '55_x.sql', '90_state.sql']
    assert poc.moved_out(['40_a.sql']) == ['40_a.sql']


def test_moved_files_land_in_the_name_ordered_loop():
    files = ['40_a.sql', '49_b.sql', '53_raid_script_name_shadow.sql', '54_c.sql', '60_stock_conditions_repointed.sql']
    old = poc.install_order(files, ['00_s.sql'], ['40_a.sql', '53_raid_script_name_shadow.sql', '60_stock_conditions_repointed.sql'])
    new = poc.install_order(files, ['00_s.sql'], poc.moved_out(['40_a.sql', '53_raid_script_name_shadow.sql', '60_stock_conditions_repointed.sql']))
    assert old != new
    loop = new[new.index('<db repo overlay/90_repo_newer_values>') + 1:]
    assert loop[:4] == ['49_b.sql', '53_raid_script_name_shadow.sql', '54_c.sql', '60_stock_conditions_repointed.sql']


def test_expand_before_splits_only_once():
    assert poc.expand_before(['46.sql', '47_legacy_shadow_rows.sql']) == ['46.sql', poc.NEW_SPLIT, '47_legacy_shadow_rows.sql']
    already = ['46.sql', poc.NEW_SPLIT, '47_legacy_shadow_rows.sql']
    assert poc.expand_before(already) == already


def test_check_passes_against_the_tree_itself():
    # a database repository stand-in: every package file the tree does not carry itself
    with tempfile.TemporaryDirectory() as d:
        rp = os.path.join(d, 'sql', 'rows_package')
        os.makedirs(rp)
        mine = set(os.listdir(IMPORT_DIR))
        for f in poc.apply_files(open(os.path.join(IMPORT_DIR, 'apply.py'), encoding='utf-8').read()):
            if f not in mine:
                open(os.path.join(rp, f), 'w').close()
        r = subprocess.run([sys.executable, os.path.join(HERE, 'package_order_check.py'), '--db-repo', d, '--base-ref', 'HEAD'], capture_output=True, text=True)
        assert r.returncode == 0, r.stdout + r.stderr
        assert 'ORDER CHECK PASS' in r.stdout
        assert 'DIFFERENT' not in r.stdout
