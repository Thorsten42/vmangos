#!/usr/bin/env python3
"""Generate the export list of the host executable (Windows) from the core's static libraries.

The API a module may call is the list of classes in --classes (one name per line, '#' comments); every member of a
listed class that a library defines is exported, plus the vtable of the class (modules derive from some of them) and the
Singleton<T>::Instance of a listed class. Besides the classes, --symbols lists free functions and namespace-level
variables a module may use (reviewed, one per line):
  name              a free function or variable of the global namespace, every overload / the variable (matched in the libraries)
  Ns::name          the same inside a namespace (Ns::Inner::name nests)
  =<mangled> [DATA] one symbol taken literally (a single member, a single overload, or one the host executable itself defines)

The committed list is append-only: every entry already in --out is kept (pinned) as long as the symbol still exists in
the core, whether or not the rules above select it. An entry whose symbol no longer exists in any library (renamed,
removed) is reported and the run refuses to write unless --drop-gone is given; a lambda instantiation, which no module
can import, is dropped by itself when its hash changes. Output is sorted and deterministic for the same libraries and lists.

  # regenerate (from the build directory of a Release build; runs dumpbin itself)
  gen_exports.py --classes modules/mcm_export_classes.txt --symbols modules/mcm_export_symbols.txt \
      --out src/mangosd/mcm_exports.def --build-dir <build> [--config Release]
  # the same from saved dumps (dumpbin /linkermember:1 x.lib > x.syms, once per library; all of CORE_LIBS)
  gen_exports.py --classes ... --symbols ... --out src/mangosd/mcm_exports.def game.syms shared.syms ...
  # check: fail when the committed list lacks a core symbol that a built module needs (the undefined externals of
  # its object files); writes nothing
  gen_exports.py --classes ... --symbols ... --out src/mangosd/mcm_exports.def --build-dir <build> --check
"""
import argparse, glob, os, re, shutil, subprocess, sys

# header-only helpers: inline on purpose, so each side computes them from the headers it saw (abi_layout.h fingerprints,
# the McmHookCall.h call-site wrappers). A copy the core's library happens to carry out of line (the optimizer did not
# inline one call) is not API: selecting it would make the list depend on inlining decisions.
HEADER_ONLY = {'McmAbiStrict', 'McmHookEnumHash', 'McmToolchainTag'}
HEADER_ONLY_SCAN = ('src/game/Mcm/*.h',)          # plus every 'inline <type> Mcm<Name>(' found in these headers

# the static libraries of the host executable (src/mangosd links them), relative to the build directory
CORE_LIBS = ('src/game/{c}/game.lib', 'src/scripts/{c}/scripts.lib', 'src/shared/{c}/shared.lib',
             'src/framework/{c}/framework.lib', 'dep/g3dlite/{c}/g3dlite.lib', 'dep/gsoap/{c}/gsoap.lib',
             'dep/recastnavigation/Detour/{c}/Detour.lib', 'dep/cpptrace/{c}/cpptrace.lib', 'dep/src/zlib/{c}/zlib.lib',
             'modules/{c}/modules.lib')
EXE_OBJS = 'src/mangosd/mangosd.dir/{c}/*.obj'     # what the executable defines itself (Main.cpp ...)
MODULE_OBJS = 'modules/mod_*.dir/{c}'              # one directory of object files per dynamic module

def class_of(sym):
    """('Class', is_data) when sym is a member / vtable of a plain class, else None."""
    head = sym.split('@@', 1)[0]
    m = re.match(r'\?(Mcm[A-Za-z0-9_]*)@@YA', sym)       # free functions of the MCM layer are API by their prefix
    if m:
        return (None if m.group(1) in HEADER_ONLY else 'Mcm'), False
    if sym.startswith('??_7'):                          # vftable
        m = re.match(r'\?\?_7([A-Za-z_]\w*)@@6B', sym)
        return (m.group(1), True) if m else None
    m = re.match(r'\?\?\$[A-Za-z_]\w*@.*?@@@([A-Za-z_]\w*)@@[A-Z]', sym)   # member template of a plain class (Map::Add<GameObject>)
    if m:
        return m.group(1), False
    if sym.startswith('??_') or '?$' in head:                    # other operators; members of a template class (decided by the name part, not the parameters)
        return None
    m = re.match(r'\?\??[01]?([A-Za-z_]\w*)@@', sym) if sym.startswith('??0') or sym.startswith('??1') else None
    if m:
        return m.group(1), False
    m = re.match(r'\?[A-Za-z_]\w*@([A-Za-z_]\w*)@@(.)', sym)
    if m:
        return m.group(1), m.group(2) in '0123'         # 0/1/2 = private/protected/public static member data
    return None

def is_data_symbol(sym):
    """True when sym names a variable (static member data, namespace-level variable, vftable), not a function.
    MSVC writes the storage class right after the qualified name: 0/1/2 = private/protected/public static member,
    3 = global or namespace variable. Exported without DATA such a symbol gets a code thunk in the import library: a
    module that reads it through an inline accessor links and reads the thunk instead of the variable."""
    if sym.startswith('??_7'):
        return True
    return re.match(r'\?[A-Za-z_]\w*(?:@[A-Za-z_]\w*)*@@[0-3]', sym) is not None

def singleton_of(sym):
    # Instance() and the two statics the inline Instance() of the header reads (a module inlines it)
    m = re.match(r'\?(?:Instance|si_instance|si_destroyed)@\?\$Singleton@V([A-Za-z_]\w*)@@', sym)
    return m.group(1) if m else None

def free_symbol(sym, wanted):
    """name from --symbols when sym is that free function / variable (any overload), else None."""
    m = re.match(r'\?([A-Za-z_]\w*)((?:@[A-Za-z_]\w*)*)@@(Y|3)', sym)
    if not m:
        return None
    ns = [x for x in m.group(2).split('@') if x]
    full = '::'.join(list(reversed(ns)) + [m.group(1)])
    return full if full in wanted else None

def is_lambda(sym):
    return '<lambda_' in sym

def find_dumpbin():
    exe = os.environ.get('DUMPBIN') or shutil.which('dumpbin')
    if exe:
        return exe
    hits = glob.glob('C:/Program Files*/Microsoft Visual Studio/*/*/VC/Tools/MSVC/*/bin/Hostx64/x64/dumpbin.exe')
    if not hits:
        sys.exit('dumpbin not found: run from a VS prompt or set DUMPBIN')
    return sorted(hits, key=lambda p: [int(x) if x.isdigit() else x for x in re.split(r'(\d+)', p)])[-1]

def dumpbin(args):
    return subprocess.run([find_dumpbin(), '/nologo'] + args, capture_output=True, text=True, errors='replace',
                          check=True).stdout

def lib_symbols(text):
    """public C++ symbols of a library (dumpbin /linkermember:1) or of object files (dumpbin /symbols, defined externals)"""
    out = set()
    for line in text.splitlines():
        m = re.match(r'\s+[0-9A-Fa-f]+\s+(\?\S+)\s*$', line)
        if m:
            out.add(m.group(1))
            continue
        m = re.match(r'\s*[0-9A-Fa-f]+\s+[0-9A-Fa-f]+\s+(SECT[0-9A-Fa-f]+|ABS)\s.*\bExternal\s+\|\s+(\?\S+)', line)
        if m:
            out.add(m.group(2))
    return out

def obj_symbols(text):
    """(defined, undefined) external C++ symbols of object files (dumpbin /symbols)"""
    defined, undef = set(), set()
    for line in text.splitlines():
        m = re.match(r'\s*[0-9A-Fa-f]+\s+[0-9A-Fa-f]+\s+(UNDEF|SECT[0-9A-Fa-f]+|ABS)\s.*\b(?:External|WeakExternal)\s+\|\s+(\?\S+)', line)
        if m:
            (undef if m.group(1) == 'UNDEF' else defined).add(m.group(2))
    return defined, undef

def objs_symbols(objs):
    defined, undef = set(), set()
    for i in range(0, len(objs), 40):               # keep the command line short
        d, u = obj_symbols(dumpbin(['/symbols'] + objs[i:i + 40]))
        defined |= d
        undef |= u
    return defined, undef

def header_only_names(root):
    names = set(HEADER_ONLY)
    for pat in HEADER_ONLY_SCAN:
        for h in sorted(glob.glob(os.path.join(root, pat))):
            text = open(h, encoding='utf-8', errors='replace').read()
            for m in re.finditer(r'^[ \t]*inline\s+[\w:<>\s\*&]+?\b(Mcm\w+)\s*\(', text, re.M):
                names.add(m.group(1))
    return names

def read_def(path):
    """{symbol: is_data} of a .def file (empty when it does not exist)"""
    out = {}
    if not os.path.exists(path):
        return out
    for line in open(path, encoding='utf-8'):
        line = line.split(';', 1)[0].strip()
        if not line or line == 'EXPORTS':
            continue
        parts = line.split()
        out[parts[0]] = len(parts) > 1 and parts[1] == 'DATA'
    return out

def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--classes', required=True)
    ap.add_argument('--symbols')
    ap.add_argument('--out', required=True, help='the committed .def: read (pinned entries) and rewritten')
    ap.add_argument('--build-dir', help='build directory: dump the core libraries (and for --check the modules) with dumpbin')
    ap.add_argument('--config', default='Release')
    ap.add_argument('--drop-gone', action='store_true', help='drop entries whose symbol no longer exists in the core')
    ap.add_argument('-v', '--verbose', action='store_true', help='list the pinned and the new entries')
    ap.add_argument('--check', action='store_true', help='write nothing; fail when the committed list lacks a symbol a module needs')
    ap.add_argument('--root', default=os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..')),
                    help='source root for the header-only scan (default: this script\'s repository)')
    ap.add_argument('syms', nargs='*', help='saved dumpbin outputs (instead of --build-dir)')
    a = ap.parse_args()
    if not a.syms and not a.build_dir:
        ap.error('give --build-dir or saved dumpbin outputs')
    if a.check and not a.build_dir:
        ap.error('--check needs --build-dir (the modules\' object files)')

    classes = {l.split('#')[0].strip() for l in open(a.classes, encoding='utf-8')} - {''}
    wanted, literal = set(), {}
    if a.symbols:
        for l in open(a.symbols, encoding='utf-8'):
            l = l.split('#')[0].strip()
            if l.startswith('='):
                sym, _, flag = l[1:].strip().partition(' ')
                literal[sym] = flag.strip() == 'DATA'
            elif l:
                wanted.add(l)
    HEADER_ONLY.update(header_only_names(a.root))

    core = set()                      # every public C++ symbol of the core's libraries: what the rules select from
    exe = set()                       # what mangosd's own objects define; only to tell a gone entry, never selected
                                      # (they carry out-of-line copies of header inlines the optimizer happened to keep)
    if a.build_dir:
        for rel in CORE_LIBS:
            lib = os.path.join(a.build_dir, rel.format(c=a.config))
            if not os.path.exists(lib):
                sys.exit('missing library %s (build the core first)' % lib)
            core |= lib_symbols(dumpbin(['/linkermember:1', lib]))
        exe_objs = sorted(glob.glob(os.path.join(a.build_dir, EXE_OBJS.format(c=a.config))))
        if exe_objs:
            exe = objs_symbols(exe_objs)[0]
    for f in a.syms:
        core |= lib_symbols(open(f, encoding='utf-8', errors='replace').read())

    selected = {}
    for s in sorted(core):
        if is_lambda(s):              # a lambda's type is local to its translation unit: no module can name it
            continue
        c = class_of(s)
        if c and (c[0] in classes or c[0] == 'Mcm'):
            selected[s] = c[1]
        elif singleton_of(s) in classes:
            selected[s] = s.startswith('?si_')
        elif free_symbol(s, wanted):
            selected[s] = s[len(s.split('@@', 1)[0]) + 2:][:1] == '3'      # '3' after the name = variable
    selected.update(literal)          # literal lines are taken as written (the executable may define them)

    committed = read_def(a.out)
    gone = sorted(s for s in committed if s not in core and s not in exe and s not in literal)
    gone_lambda = [s for s in gone if is_lambda(s)]
    gone_other = [s for s in gone if not is_lambda(s)]
    pinned = sorted(s for s in committed if s not in selected and s not in gone)
    new = sorted(s for s in selected if s not in committed)

    result = dict(selected)
    for s in committed:
        result.setdefault(s, committed[s])
    for s in result:                  # a variable is DATA whichever rule (or pin) brought it in
        result[s] = result[s] or is_data_symbol(s)
    no_data = sorted(s for s in committed if is_data_symbol(s) and not committed[s])
    dropped = gone if a.drop_gone else gone_lambda
    for s in dropped:
        result.pop(s, None)

    print('%d entries: %d selected by the lists (%d classes, %d names, %d literal), %d pinned (only in %s), %d new, %d gone'
          % (len(result), len(selected), len(classes), len(wanted), len(literal), len(pinned), os.path.basename(a.out),
             len(new), len(gone)))
    if a.verbose:
        for s in pinned:
            print('  pinned: %s' % s)
        for s in new:
            print('  new: %s' % s)
    for s in gone_lambda:
        print('  gone (lambda instantiation, dropped): %s' % s)
    for s in gone_other:
        print('  gone (not in the core%s): %s' % (', dropped' if a.drop_gone else '', s))

    if a.check:
        missing = {}
        for d in sorted(glob.glob(os.path.join(a.build_dir, MODULE_OBJS.format(c=a.config)))):
            mod = os.path.basename(os.path.dirname(d))[len('mod_'):-len('.dir')]
            objs = sorted(glob.glob(os.path.join(d, '*.obj')))
            if not objs:
                continue
            defined, undef = objs_symbols(objs)
            for s in sorted((undef - defined) & (core | exe)):
                if s not in committed:
                    missing.setdefault(s, []).append(mod)
        if not a.verbose:
            for s in new:
                print('  new on regeneration: %s' % s)
        for s in sorted(missing):
            print('  MISSING (needed by %s): %s' % (', '.join(missing[s]), s))
        for s in no_data:
            print('  NO DATA (a variable exported as a function): %s' % s)
        if missing or no_data:
            print('check FAILED: %d core symbols that modules need are not in %s, %d variables lack DATA'
                  % (len(missing), a.out, len(no_data)))
            return 1
        print('check passed: every core symbol the built modules need is in %s' % a.out)
        return 0

    if gone_other and not a.drop_gone:
        print('refusing to write: %d entries no longer exist in the core (renamed or removed?); look at them, then rerun with --drop-gone'
              % len(gone_other))
        return 2
    with open(a.out, 'w', newline='\n') as o:
        o.write('; generated by tools/mcm/gen_exports.py (append-only: existing entries are kept) - do not edit, regenerate\nEXPORTS\n')
        for s in sorted(result):
            o.write('    %s%s\n' % (s, ' DATA' if result[s] else ''))
    return 0

sys.exit(main())
