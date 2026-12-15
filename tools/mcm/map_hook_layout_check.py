#!/usr/bin/env python3
"""Layout proof for the Map extension hook (MCM_MAP_EXTRA_MEMBERS_FILE): the layout of class Map reported by the compiler is the same
(a) in <base-core> (a checkout without the hook), (b) in <core> with the macro empty, (c) in <core> with the macro set to a file of
member declarations. MSVC only (cl /d1reportSingleClassLayoutMap). Usage: map_hook_layout_check.py <base-core> <core> <response-file>
where the response file lists the core's include directories as /I"dir" lines (relative to the core root), as abi_dump.py writes it (mcm_abi_probe.rsp in the temp directory).
Exit 0 = identical in all three."""
import os, re, subprocess, sys, tempfile

BS = chr(92)
VCVARS = os.environ.get('VCVARS64', 'C:' + BS + 'Program Files' + BS + 'Microsoft Visual Studio' + BS + '18' + BS + 'Community' + BS + 'VC' + BS + 'Auxiliary' + BS + 'Build' + BS + 'vcvars64.bat')


def layout(tree, rsp_lines, extra, work, tag):
    pat = re.compile('/I".[' + BS + BS + '/](.*)"')
    out = []
    for l in rsp_lines:
        m = pat.match(l.strip())
        out.append('/I"%s/%s"' % (tree.replace(BS, '/'), m.group(1).replace(BS, '/')) if m else l.strip())
    rsp = os.path.join(work, tag + '.rsp'); tu = os.path.join(work, 'tu.cpp'); txt = os.path.join(work, tag + '.txt')
    open(rsp, 'w').write('\n'.join(out))
    open(tu, 'w').write('#include "Maps/Map.h"\n')
    bat = os.path.join(work, tag + '.bat')
    open(bat, 'w').write('@echo off\ncall "%s" >nul 2>&1\ncl /nologo /Zs /std:c++20 /EHsc /bigobj /w /Zc:implicitNoexcept- /d1reportSingleClassLayoutMap %s @"%s" "%s" > "%s" 2>&1\n' % (VCVARS, extra, rsp, tu, txt))
    subprocess.run(['cmd', '/c', bat], capture_output=True)
    t = open(txt, encoding='cp852', errors='replace').read()
    i = t.find('class Map' + chr(9))
    if i < 0:
        sys.exit('layout of Map not found for %s:\n%s' % (tag, t[:500]))
    return t[i:]


def main():
    base, core, rspf = sys.argv[1:4]
    rsp = open(rspf).read().split('\n')
    work = tempfile.mkdtemp(prefix='mcm_maplay_')
    inc = os.path.join(work, 'decl.inc')
    open(inc, 'w').write('void McmLayoutCheckDeclarationOnly(int);\n')
    a = layout(base, rsp, '', work, 'a')
    b = layout(core, rsp, '', work, 'b')
    c = layout(core, rsp, '/DMCM_MAP_EXTRA_MEMBERS_FILE=' + BS + '"' + inc.replace(BS, '/') + BS + '"', work, 'c')
    size = re.match(r'class Map\s+size\((\d+)\)', a)
    print('Map layout: base == hook-empty: %s, base == hook-declarations: %s (size %s)' % (a == b, a == c, size.group(1) if size else '?'))
    sys.exit(0 if a == b == c else 1)


main()
