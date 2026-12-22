#!/usr/bin/env python3
"""Client-data VERSION gate of the installer.

The server refuses data made by other extractors: map files carry the tag z1.4, vmap files the magic
VMAP_7.0, mmap tiles the generator version 6 (data version 7.0). The installer's count check cannot see this, so
this check reads the headers of a SAMPLE of files per kind (first, last and evenly spaced ones; not every mmap)
and fails with the first wrong file named.

    python data_version_check.py <data dir with maps/ vmaps/ mmaps/> [--sample N]

Exit 0 = every sampled header is right, 1 = a wrong header (message on stdout), 2 = usage / missing folder.
"""
import argparse
import os
import struct
import sys

MAP_MAGIC = b"MAPS"
MAP_VERSION = b"z1.4"
VMAP_MAGIC = b"VMAP_7.0"
MMAP_MAGIC = 0x4D4D4150
MMAP_VERSION = 6
VERSION_NAME = "data version 7.0"


def sample(names, n):
    names = sorted(names)
    if len(names) <= n:
        return names
    step = (len(names) - 1) / float(n - 1)
    return [names[int(round(i * step))] for i in range(n)]


def read_head(path, size):
    with open(path, "rb") as f:
        return f.read(size)


def check_maps(folder, n):
    bad = []
    names = [x for x in os.listdir(folder) if x.endswith(".map")]
    for name in sample(names, n):
        head = read_head(os.path.join(folder, name), 8)
        if head[:4] != MAP_MAGIC or head[4:8] != MAP_VERSION:
            bad.append((os.path.join("maps", name), "map header %r, expected %r" % (head[:8], MAP_MAGIC + MAP_VERSION)))
    return len(names), bad


def check_vmaps(folder, n):
    bad = []
    total = 0
    for ext in (".vmtree", ".vmtile", ".vmo"):
        names = [x for x in os.listdir(folder) if x.endswith(ext)]
        total += len(names)
        for name in sample(names, n):
            head = read_head(os.path.join(folder, name), 8)
            if head != VMAP_MAGIC:
                bad.append((os.path.join("vmaps", name), "vmap magic %r, expected %r" % (head, VMAP_MAGIC)))
    return total, bad


def check_mmaps(folder, n):
    bad = []
    names = [x for x in os.listdir(folder) if x.endswith(".mmtile")]
    for name in sample(names, n):
        head = read_head(os.path.join(folder, name), 12)
        if len(head) < 12:
            bad.append((os.path.join("mmaps", name), "mmap tile shorter than its header"))
            continue
        magic, _dt, version = struct.unpack("<III", head)
        if magic != MMAP_MAGIC:
            bad.append((os.path.join("mmaps", name), "mmap tile magic 0x%08x, expected 0x%08x" % (magic, MMAP_MAGIC)))
        elif version != MMAP_VERSION:
            bad.append((os.path.join("mmaps", name), "mmap tile built by generator v%d, expected v%d" % (version, MMAP_VERSION)))
    return len(names), bad


def main(argv):
    ap = argparse.ArgumentParser()
    ap.add_argument("data_dir")
    ap.add_argument("--sample", type=int, default=24, help="files per kind to read (default 24)")
    a = ap.parse_args(argv)
    n = max(2, a.sample)
    seen = {}
    bad = []
    for kind, fn in (("maps", check_maps), ("vmaps", check_vmaps), ("mmaps", check_mmaps)):
        folder = os.path.join(a.data_dir, kind)
        if not os.path.isdir(folder):
            print("FAIL client data: folder %s not found" % folder)
            return 2
        count, b = fn(folder, n)
        seen[kind] = count
        if count == 0:
            bad.append((kind, "no data files of this kind"))
        bad.extend(b)
    if bad:
        first = bad[0]
        print("FAIL client data version: %s: %s (%d of the sampled files are wrong). "
              "Regenerate the client data (dbc, maps, vmaps, mmaps) with this core's extractors (%s); "
              "data from older extractors or other vmangos versions does not work."
              % (first[0], first[1], len(bad), VERSION_NAME))
        return 1
    print("client data version OK (%s): sampled headers of %d maps, %d vmap files, %d mmap tiles"
          % (VERSION_NAME, seen["maps"], seen["vmaps"], seen["mmaps"]))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
