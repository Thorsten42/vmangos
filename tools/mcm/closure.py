#!/usr/bin/env python3
"""MCM closure scan: the set of script command ids reachable from the module entry points.

Entry points: every `ScriptsStart(<map>, <id>` in the module sources. A script reaches another through
start-script commands (map event, for-all, on-group/zone, summon, move-to, ...) and through the
waypoint hop (START_WAYPOINTS -> creature_movement* points -> script_id -> creature_movement_scripts).
Usage: closure.py <core-root> [--sql DIR ...] [--modules DIR ...] [--json]
Exit 1 if an entry point has no rows, or a START_WAYPOINTS row has no resolvable path.
"""
import re, sys, os, glob, json, collections, argparse

TABLES = {'sGenericScripts': 'generic_scripts', 'sGossipScripts': 'gossip_scripts', 'sEventScripts': 'event_scripts',
          'sQuestEndScripts': 'quest_end_scripts', 'sQuestStartScripts': 'quest_start_scripts', 'sSpellScripts': 'spell_scripts',
          'sGameObjectScripts': 'gameobject_scripts', 'sCreatureMovementScripts': 'creature_movement_scripts',
          'sCreatureAIScripts': 'creature_ai_scripts', 'sCreatureSpellScripts': 'creature_spell_scripts', 'sItemScripts': 'item_scripts'}
SCRIPT_TABLES = set(TABLES.values())
WP_TABLES = {'creature_movement': 'guid', 'creature_movement_template': 'entry', 'creature_movement_special': 'special'}
ALL = SCRIPT_TABLES | set(WP_TABLES)
# columns of a script row (see the table definition): id,delay,priority,command,datalong..4,target_param1,2,target_type,data_flags,dataint..4,x,y,z,o,condition_id,comments
SC = ['id', 'delay', 'priority', 'command', 'dl', 'dl2', 'dl3', 'dl4', 'tp1', 'tp2', 'tt', 'flags', 'di', 'di2', 'di3', 'di4', 'x', 'y', 'z', 'o', 'cond']
# the start-style commands and which fields carry a script id (by command name, from eScriptCommand)
START = {'StartScript': ['dl', 'dl2', 'dl3', 'dl4'], 'StartScriptOnGroup': ['dl', 'dl2', 'dl3', 'dl4'],
         'StartScriptForAll': ['dl', 'di2'], 'StartScriptOnZone': ['dl'], 'TempSummonCreature': ['di2'],
         'StartMapEvent': ['di2', 'di4'], 'AddMapEventTarget': ['di2', 'di4'], 'EditMapEvent': ['di2', 'di4'],
         'MoveTo': ['di2']}  # fields: see the per-command structs in ScriptMgr.h; MoveTo only with SF_MOVETO_ARRIVAL_SCRIPT|SF_MOVETO_TRAVEL_SCRIPT (0x18)


def command_names(root):
    s = open(os.path.join(root, 'src/game/ScriptMgr.h'), encoding='utf-8', errors='replace').read()
    a = s.index('enum eScriptCommand'); b = s.index('SCRIPT_COMMAND_MAX', a)
    return {int(m.group(2)): ''.join(w.capitalize() for w in m.group(1).split('_'))
            for m in re.finditer(r'SCRIPT_COMMAND_(\w+)\s*=\s*(\d+)', s[a:b])}


def split_tuples(body):
    out, i, n = [], 0, len(body)
    while i < n:
        if body[i] != '(':
            i += 1; continue
        i += 1; vals = []; cur = []; q = False
        while i < n:
            c = body[i]
            if q:
                if c == '\\': cur.append(body[i:i + 2]); i += 2; continue
                if c == "'":
                    if body[i + 1:i + 2] == "'": cur.append("''"); i += 2; continue
                    q = False
                cur.append(c)
            else:
                if c == "'": q = True; cur.append(c)
                elif c == ',': vals.append(''.join(cur).strip()); cur = []
                elif c == ')': vals.append(''.join(cur).strip()); i += 1; break
                else: cur.append(c)
            i += 1
        out.append(vals)
    return out


def num(x):
    try: return int(x)
    except ValueError:
        try: return float(x)
        except ValueError: return x


def load_rows(sqldirs):
    rows = {t: collections.defaultdict(list) for t in ALL}
    pat = re.compile(r"(INSERT|REPLACE)\s+(?:IGNORE\s+)?INTO\s+`?(\w+)`?\s*(?:\([^)]*\))?\s*VALUES(.*?);\s*$", re.S | re.M | re.I)
    files = []
    for d in sqldirs:
        files += glob.glob(os.path.join(d, '**', '*.sql'), recursive=True)
    for f in sorted(set(files)):
        txt = open(f, encoding='utf-8', errors='replace').read()
        for m in pat.finditer(txt):
            t = m.group(2).lower()
            if t not in ALL: continue
            for v in split_tuples(m.group(3)):
                v = [num(x) for x in v]
                if t in SCRIPT_TABLES:
                    if len(v) < 21: continue
                    r = dict(zip(SC, v[:21])); r['file'] = os.path.basename(f); rows[t][r['id']].append(r)
                else:
                    if len(v) < 9: continue
                    rows[t][v[0]].append({'point': v[1], 'script_id': v[-1], 'file': os.path.basename(f)})
    return rows


def entry_points(moddirs):
    consts = {}
    srcs = []
    for d in moddirs:
        srcs += [f for f in glob.glob(os.path.join(d, '**', '*.[ch]*'), recursive=True) if f.endswith(('.cpp', '.h', '.hpp'))]
    texts = {f: open(f, encoding='utf-8', errors='replace').read() for f in srcs}
    for t in texts.values():
        for m in re.finditer(r'\b([A-Z][A-Z0-9_]{3,})\s*=\s*(\d+)\s*[,}]', t): consts[m.group(1)] = int(m.group(2))
        for m in re.finditer(r'constexpr\s+\w+\s+([A-Z][A-Z0-9_]{3,})\s*=\s*(\d+)\s*;', t): consts[m.group(1)] = int(m.group(2))
        for m in re.finditer(r'#define\s+([A-Z][A-Z0-9_]{3,})\s+(\d+)\b', t): consts[m.group(1)] = int(m.group(2))
    eps = []
    for f, t in texts.items():
        for m in re.finditer(r'ScriptsStart\(\s*(s\w+Scripts)\s*,\s*(\w+)', t):
            if m.group(1) not in TABLES: continue
            v = m.group(2); v = int(v) if v.isdigit() else consts.get(v)
            eps.append((TABLES[m.group(1)], v, os.path.relpath(f, os.path.commonpath(moddirs)) if moddirs else f, m.group(2)))
    return eps


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('root'); ap.add_argument('--sql', action='append'); ap.add_argument('--modules', action='append'); ap.add_argument('--json', action='store_true')
    a = ap.parse_args()
    sql = a.sql or [os.path.join(a.root, 'sql'), os.path.join(a.root, 'modules')]
    mods = a.modules or [os.path.join(a.root, 'modules')]
    names = command_names(a.root); rows = load_rows(sql); eps = entry_points(mods)
    problems = []; seen = set(); queue = []
    for t, i, f, raw in eps:
        if i is None: problems.append('UNRESOLVED entry id %s in %s' % (raw, f)); continue
        queue.append((t, i))
    cmds = collections.Counter(); reached = []
    while queue:
        t, i = queue.pop()
        if (t, i) in seen: continue
        seen.add((t, i))
        rs = rows[t].get(i, [])
        if not rs: problems.append('NO ROWS %s %s' % (t, i)); continue
        for r in rs:
            c = r['command']; nm = names.get(c, '?'); cmds[c] += 1; reached.append((t, i, c, nm, r['file']))
            for fld in START.get(nm, []):
                if nm == 'MoveTo' and not (r['flags'] & 0x18): continue
                v = r[fld]
                if isinstance(v, int) and v > 0:
                    tbl = 'generic_scripts'
                    if v in rows[tbl]: queue.append((tbl, v))
            if nm == 'StartWaypoints':
                src = r['dl']; key = r['di'] or r['di2']
                tbl = {1: 'creature_movement', 2: 'creature_movement_template', 3: 'creature_movement_special'}.get(src)
                if not key or not tbl:
                    problems.append('WAYPOINT path not resolvable statically: %s %s (source %s, overwrite %s/%s)' % (t, i, src, r['di'], r['di2'])); continue
                pts = rows[tbl].get(abs(key), [])
                if not pts: problems.append('NO POINTS %s %s (from %s %s)' % (tbl, key, t, i))
                for p in pts:
                    if p['script_id']: queue.append(('creature_movement_scripts', p['script_id']))
    res = {'entry_points': [[t, i, f] for t, i, f, _ in eps], 'scripts': len(seen), 'ids': sorted(cmds), 'names': {c: names.get(c, '?') for c in sorted(cmds)}, 'problems': problems}
    if a.json: print(json.dumps(res, indent=1))
    else:
        print('entry points:', len(eps), ' scripts reached:', len(seen))
        print('command ids (%d): %s' % (len(cmds), ', '.join(str(c) for c in sorted(cmds))))
        for c in sorted(cmds): print('  %3d %s x%d' % (c, names.get(c, '?'), cmds[c]))
        for p in problems: print('!', p)
    return 1 if problems else 0

if __name__ == '__main__':
    sys.exit(main())
