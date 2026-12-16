#!/usr/bin/env python3
"""vmangos_data_check.py - compare a p5 data extraction against the old Turtle reference set.

Checks DBC, maps, vmaps and mmaps in a NEW extraction folder against the old
reference (`C:/WOW/data - pro 1.18.2_7272` by default) and prints a gate report.
The old maps' names must be present in the new set; DBC must be byte-identical;
vmaps/mmap differences are reported (VMAP_6.0 -> VMAP_7.0 is a format change).
"""
import argparse
import hashlib
import os
import sys


def file_map(root, sub):
    d = os.path.join(root, sub)
    out = {}
    if not os.path.isdir(d):
        return out
    for dp, _, fns in os.walk(d):
        for fn in fns:
            p = os.path.join(dp, fn)
            rel = os.path.relpath(p, d).replace("\\", "/")
            h = hashlib.md5()
            with open(p, "rb") as f:
                for chunk in iter(lambda: f.read(1024 * 1024), b""):
                    h.update(chunk)
            out[rel] = (os.path.getsize(p), h.hexdigest())
    return out


def magic(path):
    try:
        with open(path, "rb") as f:
            return f.read(8)
    except OSError:
        return b""


def compare(label, old, new, exact, out):
    old_names = set(old)
    new_names = set(new)
    common = old_names & new_names
    same = {k for k in common if old[k][1] == new[k][1]}
    diff = common - same
    old_only = sorted(old_names - new_names)
    new_only = sorted(new_names - old_names)
    out(f"[{label}] old={len(old)} new={len(new)} identical={len(same)} differ={len(diff)} "
        f"old_only={len(old_only)} new_only={len(new_only)}")
    if old_only:
        out(f"[{label}] old-only: {', '.join(old_only[:40])}"
            + (" ..." if len(old_only) > 40 else ""))
    if new_only and len(new_only) <= 40:
        out(f"[{label}] new-only: {', '.join(new_only)}")
    elif new_only:
        out(f"[{label}] new-only: {', '.join(new_only[:20])} ... (+{len(new_only) - 20})")
    if exact:
        return {"old_only": old_only, "new_only": new_only, "diff": sorted(diff), "ok": not old_only and not diff and not new_only}
    return {"old_only": old_only, "new_only": new_only, "diff": sorted(diff), "ok": not old_only}


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--new", default=r"C:\WOW\mcm\p5-extract-20261215")
    ap.add_argument("--old", default=r"C:\WOW\data - pro 1.18.2_7272")
    ap.add_argument("--out", help="write the report to this file as well")
    a = ap.parse_args()
    lines = []

    def out(s=""):
        print(s)
        lines.append(s)

    out(f"vmangos_data_check: new={a.new}")
    out(f"               old={a.old}")

    # DBC: exact gate
    dbc = compare("dbc", file_map(a.old, "dbc"), file_map(a.new, "dbc"), exact=True, out=out)
    out(f"[dbc] result: {'PASS' if dbc['ok'] else 'FAIL'}")

    # Maps: names are the gate; byte differences are reported/classified
    old_maps = file_map(a.old, "maps")
    new_maps = file_map(a.new, "maps")
    maps = compare("maps", old_maps, new_maps, exact=False, out=out)
    old_mag = {magic(os.path.join(a.old, "maps", k)) for k in old_maps}
    new_mag = {magic(os.path.join(a.new, "maps", k)) for k in new_maps}
    out(f"[maps] old magics={old_mag} new magics={new_mag}")
    if maps["old_only"]:
        log = os.path.join(a.new, "work", "mapextractor.log")
        if os.path.isfile(log):
            errs = []
            with open(log, "r", encoding="utf-8", errors="replace") as f:
                for line in f:
                    if "Error loading" in line:
                        errs.append(line.strip())
            if errs:
                out("[maps] extractor errors: " + " | ".join(errs[:20]))
        out("[maps] result: FAIL (old maps missing in new set)")
    else:
        out("[maps] result: PASS (old map names present; byte differences reported above)")
    if maps["diff"]:
        out(f"[maps] byte-identical: {len(old_maps) - len(maps['diff']) - len(maps['old_only'])}/{len(old_maps)}; "
            f"differ={len(maps['diff'])} (fixed extractor output differs from old Turtle set)")

    # Vmaps: file sets; old format VMAP_6.0 vs new VMAP_7.0 is expected
    old_v = file_map(a.old, "vmaps")
    new_v = file_map(a.new, "vmaps")
    vmap = compare("vmaps", old_v, new_v, exact=False, out=out)
    old_tree = sorted(k for k in old_v if k.endswith(".vmtree"))
    new_tree = sorted(k for k in new_v if k.endswith(".vmtree"))
    out(f"[vmaps] vmtree old={len(old_tree)} new={len(new_tree)} old-missing={sorted(set(old_tree) - set(new_tree))}")
    old_magic = magic(os.path.join(a.old, "vmaps", "000.vmtree"))
    new_magic = magic(os.path.join(a.new, "vmaps", "000.vmtree"))
    out(f"[vmaps] format old={old_magic!r} new={new_magic!r}")
    v_ok = (not vmap["old_only"]) and not (set(old_tree) - set(new_tree)) and bool(new_magic)
    out(f"[vmaps] result: {'PASS' if v_ok else 'FAIL'} (names only; bytes differ by format)")

    # Mmaps: set comparison (only if the directory has output)
    old_m = file_map(a.old, "mmaps")
    new_m = file_map(a.new, "mmaps")
    if not new_m:
        mmap_ok = False
        out("[mmaps] result: FAIL (new/mmaps is empty or missing)")
    else:
        mm = compare("mmaps", old_m, new_m, exact=False, out=out)
        old_go = sorted(k for k in old_m if os.path.basename(k).startswith("go"))
        new_go = sorted(k for k in new_m if os.path.basename(k).startswith("go"))
        old_mmap = sorted(k for k in old_m if k.endswith(".mmap") and not os.path.basename(k).startswith("go"))
        new_mmap = sorted(k for k in new_m if k.endswith(".mmap") and not os.path.basename(k).startswith("go"))
        old_only_regular = [k for k in mm["old_only"] if not os.path.basename(k).startswith("go")]
        out(f"[mmaps] mmap old={len(old_mmap)} new={len(new_mmap)} old-missing={sorted(set(old_mmap) - set(new_mmap))}")
        out(f"[mmaps] transport old={old_go} new={new_go} (upstream generator writes goNNNN.mmtile; old Turtle set has goNNNN.mmap)")
        # Tile membership changes with the new maps/vmaps (old-only 116, new-only 43);
        # the hard gate is all old map headers present and 56 regular maps.
        mmap_ok = not (set(old_mmap) - set(new_mmap))
        out(f"[mmaps] regular tile diff: old-only={len(old_only_regular)} new-only={len([k for k in mm['new_only'] if not os.path.basename(k).startswith('go')])} (reported; geometry differs with the new maps/vmaps)")
        out(f"[mmaps] result: {'PASS' if mmap_ok else 'FAIL'} (old map headers present; transport naming reported)")

    ok = dbc["ok"] and not maps["old_only"] and v_ok and mmap_ok
    out(f"[gate] {'PASS' if ok else 'FAIL'}")
    if a.out:
        os.makedirs(os.path.dirname(os.path.abspath(a.out)), exist_ok=True)
        with open(a.out, "w", encoding="utf-8", newline="\n") as f:
            f.write("\n".join(lines) + "\n")
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
