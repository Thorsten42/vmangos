#!/usr/bin/env python3
"""Turn held-back TortoiseWoW character and account data back into SQL.

convert_characters.py writes Tortoise's extra columns and tables to
heldback.sql, since the port has no place for them yet. Once a ported system
adds its columns or tables, this script restores that part: it keeps only the
columns and tables that the port's databases have now and prints SQL for
`mariadb` as root (fully qualified names, no default database).

  restore_heldback.py HELDBACK.sql SCHEMA.tsv [TABLE[.COLUMN] ...]

SCHEMA.tsv holds `database<TAB>table<TAB>column` lines of the port's
`characters` and `realmd` (from information_schema). Filters restrict the
restore to the named tables or columns; without them everything that fits is
restored. Columns are written with UPDATE, tables with REPLACE through a
scratch database, so running it twice changes nothing, but it does overwrite
what a player changed on the port since the import.

The output holds account data: pipe it into the database, never print it.
"""
import re
import sys
from collections import defaultdict

# Tortoise tables whose rows go to another database than `characters`.
LOGON_TABLES = {'account', 'shop_coins', 'shop_diff'}
# Tortoise table -> port table, and (Tortoise table, Tortoise column) -> port
# column, where a ported system renamed them.
TABLE_MAP = {}
COLUMN_MAP = {
    ('characters', 'customFlags'): 'custom_flags',
    ('characters', 'extraBonusTalentCount'): 'extra_bonus_talent_count',
    ('item_instance', 'transmogrifyId'): 'transmogrify_id',
}

SCRATCH = 'heldback_restore'
ASSIGN = re.compile(r"`(\w+)`=(NULL|'(?:[^'\\]|\\.|'')*')")
UPDATE = re.compile(r"^UPDATE `(\w+)` SET (.*) WHERE (.*);$")


def main():
    if len(sys.argv) < 3:
        sys.exit(__doc__)
    heldback, schema_file, filters = sys.argv[1], sys.argv[2], sys.argv[3:]
    schema = defaultdict(set)
    for line in open(schema_file):
        db, table, column = line.rstrip('\n').split('\t')
        schema[(db, table)].add(column)

    def wanted(table, column=None):
        if not filters:
            return True
        return table in filters or (column is not None and f'{table}.{column}' in filters)

    out = ['SET NAMES utf8mb4;']
    restored = defaultdict(set)
    sections = []
    current = None
    for line in open(heldback, encoding='utf-8'):
        line = line.rstrip('\n')
        m = re.match(r'^-- (tw_char|tw_logon)\.(\w+)$', line)
        if m:
            current = [m.group(2), []]
            sections.append(current)
            continue
        if current is not None:
            current[1].append(line)
            continue
        m = UPDATE.match(line)
        if not m:
            continue
        table, sets, where = m.groups()
        db = 'realmd' if table in LOGON_TABLES else 'characters'
        target = TABLE_MAP.get(table, table)
        have = schema.get((db, target), set())
        keep = []
        for column, value in ASSIGN.findall(sets):
            port_column = COLUMN_MAP.get((table, column), column)
            if port_column in have and wanted(table, column):
                keep.append(f'`{port_column}`={value}')
                restored[f'{db}.{target}'].add(port_column)
        if keep:
            out.append(f'UPDATE `{db}`.`{target}` SET {", ".join(keep)} WHERE {where};')

    scratch_used = False
    for table, lines in sections:
        db = 'realmd' if table in LOGON_TABLES else 'characters'
        target = TABLE_MAP.get(table, table)
        have = schema.get((db, target))
        if not have or not wanted(table):
            continue
        text = '\n'.join(lines)
        create = re.search(r'CREATE TABLE `\w+` \((.*?)\n\)', text, re.S)
        if not create:
            continue
        columns = re.findall(r'^\s+`(\w+)`', create.group(1), re.M)
        pairs = [(c, COLUMN_MAP.get((table, c), c)) for c in columns]
        pairs = [(c, p) for c, p in pairs if p in have]
        if not pairs:
            continue
        if not scratch_used:
            out += [f'DROP DATABASE IF EXISTS `{SCRATCH}`;', f'CREATE DATABASE `{SCRATCH}`;']
            scratch_used = True
        out += [f'USE `{SCRATCH}`;', text]
        out.append(f'REPLACE INTO `{db}`.`{target}` ({", ".join(f"`{p}`" for _, p in pairs)}) '
                   f'SELECT {", ".join(f"`{c}`" for c, _ in pairs)} FROM `{SCRATCH}`.`{table}`;')
        restored[f'{db}.{target}'].update(p for _, p in pairs)
    if scratch_used:
        out.append(f'DROP DATABASE `{SCRATCH}`;')

    print('\n'.join(out))
    for table in sorted(restored):
        print(f'restored {table}: {", ".join(sorted(restored[table]))}', file=sys.stderr)
    if not restored:
        print('nothing to restore: the port has none of the held-back columns or tables yet', file=sys.stderr)


if __name__ == '__main__':
    main()
