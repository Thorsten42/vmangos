#!/usr/bin/env python3
"""MCM ABI dump: usage abi_dump.py <core-root> [--generated DIR] [--report FILE] [-o abi/layout-vmangos-1.12-msvc.txt] [--enums abi/enums.txt] [--check]

Layouts: compiles tools/mcm/abi_probe.cpp with MSVC /d1reportAllClassLayout (or reads a saved compiler report with --report) and
keeps, for every class of MCM_ABI_STRICT_LIST / MCM_ABI_LOOSE_LIST (src/game/Mcm/abi_layout.h) and MCM_ABI_EXTRA_LIST (the probe), its size,
its member offsets and its vtable slots, in a normalised text form abi_diff.py compares. Strict classes may not change at all within
an API major; loose and extra classes may only grow at the tail.
Enums: the module-visible enums of ENUMS below, read from the headers (name = value), into the enums file.
--check: regenerate and compare with the checked-in files; exit 1 when stale (the headers moved and nobody re-dumped).
"""
import os, re, subprocess, sys

ENUMS = {  # enum name -> header that declares it (relative to src/game)
    'eScriptCommand': 'ScriptMgr.h', 'TempSummonType': 'Objects/ObjectDefines.h', 'SpellCastResult': 'Spells/SpellDefines.h',
    'WorldHook': 'ScriptObjects.h', 'PlayerHook': 'ScriptObjects.h', 'UnitHook': 'ScriptObjects.h', 'ServerHook': 'ScriptObjects.h',
    'Powers': 'SharedDefines.h', 'Stats': 'SharedDefines.h', 'Team': 'SharedDefines.h',
    'DamageEffectType': 'SharedDefines.h', 'SpellEffects': 'SharedDefines.h', 'AuraType': 'SharedDefines.h',
    'UnitMoveType': 'Objects/UnitDefines.h', 'UnitState': 'Objects/UnitDefines.h', 'MovementGeneratorType': 'Movement/MovementDefines.h',
    'SelectFlags': 'AI/CreatureAI.h', 'CastFlags': 'AI/CreatureAI.h', 'ConditionType': 'ObjectMgr.h', 'GossipOptionIcon': 'GossipDef.h',
    'NPCFlags': 'Objects/UnitDefines.h', 'CreatureTypeFlags': 'Objects/Creature.h',
    'McmHookId': 'Mcm/McmHooks.h',
}


def find_enum_header(root, name, hint):
    p = os.path.join(root, 'src/game', hint)
    base = os.path.join(root, 'src/game')
    pat = re.compile(r'\benum\s+(class\s+)?' + re.escape(name) + r'\b[^;{]*\{')
    if os.path.isfile(p) and pat.search(open(p, encoding='utf-8', errors='replace').read()):
        return p
    for d, _, fs in os.walk(base):
        for f in fs:
            if f.endswith('.h'):
                q = os.path.join(d, f)
                if pat.search(open(q, encoding='utf-8', errors='replace').read()):
                    return q
    return None


def eval_enum(body):
    body = re.sub(r'//[^\n]*', '', body)
    body = re.sub(r'/\*.*?\*/', '', body, flags=re.S)
    items, depth, cur = [], 0, ''
    for ch in body:
        if ch in '([{': depth += 1
        if ch in ')]}': depth -= 1
        if ch == ',' and depth == 0:
            items.append(cur); cur = ''
        else:
            cur += ch
    if cur.strip(): items.append(cur)
    out, env, nxt = [], {}, 0
    for it in items:
        it = it.strip()
        if not it: continue
        m = re.match(r'(\w+)\s*(?:=\s*(.*))?$', it, re.S)
        if not m: continue
        n, expr = m.group(1), m.group(2)
        if expr is not None:
            e = re.sub(r'\b(?:uint32|uint64|int32|uint8|uint16|int|unsigned|long)\b\s*(?=\()', '', expr.strip())
            e = re.sub(r'(\d+)[uUlL]+\b', r'\1', e)
            e = re.sub(r'\b[A-Za-z_]\w*\b', lambda mm: str(env[mm.group(0)]) if mm.group(0) in env else mm.group(0), e)
            try:
                v = eval(e, {'__builtins__': {}}, {})
                nxt = int(v)
            except Exception:
                out.append((n, '?')); continue
        env[n] = nxt
        out.append((n, str(nxt)))
        nxt += 1
    return out


def enum_names(root, name, header):
    """The enumerator names of an enum, in order, from its header (names only: the values come from the compiler)."""
    t = open(header, encoding='utf-8', errors='replace').read()
    m = re.search(r'\benum\s+(?:class\s+)?' + re.escape(name) + r'\b[^;{]*\{(.*?)\}\s*;', t, re.S)
    body = m.group(1)
    inc = re.search(r'#include\s+"(Mcm/\w+\.inc)"', body)
    if inc:      # the hook enums: the names live in an .inc list, followed by the _END line of the body
        names = re.findall(r'MCM_HOOK\((\w+)\)', open(os.path.join(root, 'src/game', inc.group(1)), encoding='utf-8').read())
        rest = re.sub(r'#[^\n]*', '', body)
        return names + re.findall(r'\b(\w+)\b', rest)
    return [n for n, _ in eval_enum(body)]


def compiler_values(root, enums, generated, headers):
    """Compile and run a TU that prints every enumerator as the compiler evaluated it (the headers are the probe's)."""
    tmp = os.environ.get('TEMP', '.')
    src = os.path.join(tmp, 'mcm_enum_values.cpp')
    lines = ['#include "Mcm/abi_layout.h"', '#include "ScriptedAI.h"'] + ['#include "%s"' % os.path.abspath(h).replace(chr(92), '/') for h in sorted(headers)] + ['#include <cstdio>', 'int main(){']
    for en, names in enums:
        for n in names:
            lines.append('std::printf("%%s %%s %%lld\\n", "%s", "%s", (long long)(%s));' % (en, n, n))
    lines.append('return 0;}')
    open(src, 'w').write('\n'.join(lines))
    inc, defs = probe_flags(root, generated)
    rsp = os.path.join(tmp, 'mcm_enum_values.rsp')
    open(rsp, 'w').write('\n'.join(inc + defs))
    exe = os.path.join(tmp, 'mcm_enum_values.exe')
    vc = os.environ.get('MCM_VCVARS', r'C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat')
    bat = os.path.join(tmp, 'mcm_enum_values.bat')
    out = os.path.join(tmp, 'mcm_enum_values.out')
    open(bat, 'w').write('@echo off\ncall "%s" >nul\ncl /nologo /std:c++20 /EHsc /MD /bigobj /Zc:implicitNoexcept- /w /Fo:"%s\\mcm_enum_values.obj" /Fe:"%s" @"%s" "%s" /link /FORCE:UNRESOLVED > "%s" 2>&1\n"%s" > "%s.vals"\n'
                         % (vc, tmp, exe, rsp, src, out, exe, out))
    subprocess.run(['cmd', '/c', bat], check=False)
    vals = {}
    try:
        for ln in open(out + '.vals').read().split('\n'):
            p = ln.split()
            if len(p) == 3: vals[(p[0], p[1])] = p[2]
    except OSError:
        pass
    return vals, out


def dump_enums(root, generated=None):
    lines, todo, headers = [], [], set()
    for name in sorted(ENUMS):
        h = find_enum_header(root, name, ENUMS[name])
        if not h:
            raise SystemExit('abi_dump: enum %s of the list is declared in no header' % name)
        todo.append((name, enum_names(root, name, h)))
        headers.add(h)
    vals, out = compiler_values(root, todo, generated, headers)
    for name, names in todo:
        lines.append('enum %s' % name)
        for n in names:
            v = vals.get((name, n))
            if v is None:
                raise SystemExit('abi_dump: the compiler gave no value for %s::%s (see %s)' % (name, n, out))
            lines.append('  %s = %s' % (n, v))
    return '\n'.join(lines) + '\n'


def class_lists(root):
    lay = open(os.path.join(root, 'src/game/Mcm/abi_layout.h'), encoding='utf-8').read()
    prb = open(os.path.join(root, 'tools/mcm/abi_probe.cpp'), encoding='utf-8').read()

    def names(src, macro):
        m = re.search(r'#define\s+' + macro + r'\(X\)(.*?)(?:\n(?!\s)|\Z)', src, re.S)
        return re.findall(r'X\((\w+)\)', m.group(1)) if m else []
    kind = {}
    for n in names(lay, 'MCM_ABI_STRICT_LIST'): kind[n] = 'strict'
    for n in names(lay, 'MCM_ABI_LOOSE_LIST'): kind[n] = 'loose'
    for n in names(prb, 'MCM_ABI_EXTRA_LIST'): kind.setdefault(n, 'loose')
    return kind


# The compile definitions the core is built with that reach the layouts or the headers (src/game/CMakeLists.txt, root CMakeLists.txt).
PROBE_DEFINES = ['NDEBUG', '__ACE_INLINE__', 'USE_ANTICHEAT', 'DO_MYSQL', 'WIN32', '_WIN32', '_CRT_SECURE_NO_WARNINGS', 'USE_STANDARD_MALLOC', 'FMT_HEADER_ONLY']


def probe_flags(root, generated):
    sub = lambda top: [os.path.relpath(d, root).replace('\\', '/') for d, _, _ in os.walk(os.path.join(root, top)) if os.path.relpath(d, os.path.join(root, top)) != '.']
    inc = ['src/game', 'src/shared', 'src/framework', 'src', 'dep/include', 'dep/fmt/include', 'dep/windows/include/mysql', 'dep/windows/include', 'dep/include/g3dlite', 'dep/g3dlite/include', 'dep/recastnavigation/Detour', 'dep/recastnavigation', 'dep/libdeflate', 'dep/re2', 'dep/fmt', 'src/scripts'] + sub('src/game') + sub('src/framework')
    # ACE (and anything else the headers need that is not in the tree): MCM_PROBE_INCLUDES, ';'-separated; else ACE_ROOT/include, else the vcpkg of the lab
    extra = [d for d in os.environ.get('MCM_PROBE_INCLUDES', '').split(';') if d] or [os.path.join(os.environ.get('ACE_ROOT', r'vcpkg_installed/x64-windows'), 'include')]
    incs = ['/I"%s"' % os.path.join(root, i) for i in inc] + ['/I"%s"' % d for d in extra] + (['/I"%s"' % generated] if generated else []) + ['/D' + d for d in PROBE_DEFINES]
    return incs[:-len(PROBE_DEFINES)], incs[-len(PROBE_DEFINES):]


def run_probe(root, generated):
    inc_, defs_ = probe_flags(root, generated)
    incs = inc_ + defs_
    rsp = os.path.join(os.environ.get('TEMP', '.'), 'mcm_abi_probe.rsp')
    open(rsp, 'w').write('\n'.join(incs))
    vc = os.environ.get('MCM_VCVARS', r'C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat')
    bat = os.path.join(os.environ.get('TEMP', '.'), 'mcm_abi_probe.bat')
    out = os.path.join(os.environ.get('TEMP', '.'), 'mcm_abi_probe.out')
    open(bat, 'w').write('@echo off\ncall "%s" >nul\ncl /nologo /c /std:c++20 /EHsc /MD /bigobj /Zc:implicitNoexcept- /w /d1reportAllClassLayout /Fo:"%s" @"%s" "%s" > "%s" 2>&1\n'
                         % (vc, os.path.join(os.environ.get('TEMP', '.'), 'mcm_abi_probe.obj'), rsp, os.path.join(root, 'tools/mcm/abi_probe.cpp'), out))
    subprocess.run(['cmd', '/c', bat], check=False)
    return out


def extract(report, kind):
    txt = open(report, encoding='utf-8', errors='replace').read().replace('\r\n', '\n')
    blocks = re.split(r'\n(?=(?:class|struct|union) [^\n]*\tsize\(\d+\):)', '\n' + txt)
    res = {}
    for b in blocks:
        m = re.match(r'\s*(?:class|struct|union) ([\w:]+)\tsize\((\d+)\):\n', b)
        if not m or m.group(1) not in kind or m.group(1) in res: continue
        name, size = m.group(1), m.group(2)
        lines = ['%s size %s %s' % (name, size, kind[name])]
        body = b[m.end():]
        vt = False
        for ln in body.split('\n'):
            if not ln.strip():
                if lines and len(lines) > 1 and not vt: continue
                continue
            if ln.startswith(name + '::$vftable@') or re.match(r'[\w:]+::\$vftable@', ln):
                vt = True; lines.append('vtable ' + ln.split('::$vftable')[0]); continue
            if re.match(r'(?:class|struct|union) ', ln): break
            if ln.startswith('\t+---') or ln.startswith('\t| &') and 'meta' in ln: continue
            if vt:
                m2 = re.match(r'\s*(\d+)\t\| &(.*?)\s*$', ln)
                if m2: lines.append('  slot %s %s' % (m2.group(1), m2.group(2)))
            else:
                m2 = re.match(r'\s*(\d+)\t\|((?: \|)*) (?:\+--- )?(.*?)\s*$', ln)
                if m2 and not ln.strip().startswith('+---'):
                    lines.append('  at %s %s' % (m2.group(1), m2.group(3)))
                elif m2 is None and '| +---' in ln and 'base class' in ln:
                    lines.append('  ' + ln.strip().split('+---')[-1].strip())
        res[name] = lines
    return res


def main():
    a = sys.argv[1:]
    if not a: print(__doc__); return 2
    root = a[0]
    opt = lambda k, d=None: a[a.index(k) + 1] if k in a else d
    out_layout = opt('-o', os.path.join(root, 'abi/layout-vmangos-1.12-msvc.txt'))
    out_enums = opt('--enums', os.path.join(root, 'abi/enums.txt'))
    kind = class_lists(root)
    report = opt('--report') or run_probe(root, opt('--generated'))
    cls = extract(report, kind)
    missing = sorted(set(kind) - set(cls))
    if missing:
        print('abi_dump: classes of the lists not found in the compiler report:', ', '.join(missing)); return 1
    layout = '# MCM ABI layout, MSVC x64 (tools/mcm/abi_dump.py). Do not edit; regenerate. strict: no change within an API major; loose: tail growth only.\n' + \
        '\n'.join('\n'.join(cls[n]) for n in sorted(cls)) + '\n'
    enums = '# MCM module-visible enums (tools/mcm/abi_dump.py). Do not edit; regenerate. Changed or removed value = major, appended = minor.\n' + dump_enums(root, opt('--generated'))
    if '--check' in a:
        stale = []
        for p, t in ((out_layout, layout), (out_enums, enums)):
            if not os.path.isfile(p) or open(p, encoding='utf-8', newline='').read().replace('\r\n', '\n') != t: stale.append(p)
        if stale: print('abi_dump: STALE', ', '.join(stale)); return 1
        print('abi_dump: layout and enums are current'); return 0
    os.makedirs(os.path.dirname(out_layout), exist_ok=True)
    open(out_layout, 'w', encoding='utf-8', newline='\n').write(layout)
    open(out_enums, 'w', encoding='utf-8', newline='\n').write(enums)
    print('abi_dump: %d classes -> %s, %d enum lines -> %s' % (len(cls), out_layout, enums.count('\n'), out_enums))
    return 0


sys.exit(main())
