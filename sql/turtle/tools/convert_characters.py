#!/usr/bin/env python3
"""Move TortoiseWoW's characters and accounts to the schema of this fork.

convert_characters.py OUTPUT_DIR --tw-char tw_char.sql --tw-logon tw_logon.sql
convert_characters.py OUTPUT_DIR --tortoise-container NAME

Reads Tortoise's `tw_char` and `tw_logon`, from two mariadb-dump files or from
a running Tortoise database container (read-only, `MYSQL_ROOT_PASSWORD` in its
environment), into a throwaway MariaDB container (tmpfs, no network) and
upgrades them the way VMaNGOS upgrades its own 2019 databases: VMaNGOS's
character and logon migrations since Tortoise's fork point (2019-12-10), in
order. The migrations that touch columns Tortoise had already changed fail
and don't matter: only the columns the target schema has are copied. The
target is a fresh schema built from this checkout's sql/ (characters.sql,
logon.sql and their migrations), so the output fits exactly this commit.

Beyond the shared columns:
  - Columns the fork renamed (RENAMED below) are copied under their new name.
  - Mail that Tortoise marked deleted (mail.isDeleted) is dropped with its
    items: this core has no such mark and would deliver it again.
  - account.rank becomes account_access, on VMaNGOS's scale.
  - An account without login values (v, s: it never logged in on Tortoise)
    gets them computed from its sha_pass_hash, so its password keeps working.

Writes to OUTPUT_DIR (created mode 0700, files 0600; they hold account data):
  characters.sql   the whole `characters` database
  realmd.sql       account, realmcharacters, ban and account_access rows
  heldback.sql     Tortoise-only data the fork has no place for (yet), for
                   restore_heldback.py
  report.txt       counts only

Never prints row contents. Server state (respawn timers, instance resets,
event state, Tortoise's variables) is not moved: the new server starts clean.
Needs docker and Python 3.8.
"""
import argparse, hashlib, os, subprocess, sys, time

ap = argparse.ArgumentParser()
ap.add_argument('output')
ap.add_argument('--tw-char', help="mariadb-dump of Tortoise's tw_char")
ap.add_argument('--tw-logon', help="mariadb-dump of Tortoise's tw_logon")
ap.add_argument('--tortoise-container', help="running Tortoise database container to read instead of the dumps")
ap.add_argument('--core', default=os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..'),
                help='the fork checkout (default: the one this script is in)')
ap.add_argument('--container', default='tortoise-chars-convert')
ap.add_argument('--image', default='mariadb:10.6')
ap.add_argument('--keep-container', action='store_true')
args = ap.parse_args()
if bool(args.tortoise_container) == bool(args.tw_char and args.tw_logon):
    sys.exit('give either --tw-char and --tw-logon, or --tortoise-container')
PW = 'convert'  # throwaway container without network
sql_dir = os.path.join(args.core, 'sql')
report = []

# Server state: not moved.
SKIP = {'creature_respawn', 'gameobject_respawn', 'instance', 'instance_reset', 'game_event_status',
        'saved_variables', 'group_instance', 'character_instance', 'migrations', 'world', 'worldstates'}
# Tortoise-only tables that are copies, logs or caches: neither moved nor held back.
NOT_KEPT = {'character_inventory_copy', 'character_skills_copy', 'character_bck', 'characters_namecleanup2020_2',
            'characters_total_money', 'character_item_logs', 'character_xp_from_log',
            'logs_anticheat', 'logs_movement', 'logs_shellcoin', 'logs_spamdetect', 'logs_warden',
            'ai_playerbot_rnditem_cache', 'ai_playerbot_item_info_cache', 'ai_playerbot_equip_cache',
            'tortoise_migrations', 'variables', 'census', 'bugreport', 'bugreports',
            'account_copy_060621', 'account_ip_logins', 'uptime', 'statistics_online', 'statistics_online_old',
            'system_fingerprint_usage', 'system_fingerprint_usage_archive', 'gp_history', 'shop_logs',
            'shop_coins_history', 'account_mailstatus_deprecated', 'account_mailstatus_deprecated_archive'}
# Columns the fork renamed when it ported their system: (table, Tortoise's name) -> the fork's.
RENAMED = {('characters', 'customFlags'): 'custom_flags',
           ('characters', 'extraBonusTalentCount'): 'extra_bonus_talent_count',
           ('item_instance', 'transmogrifyId'): 'transmogrify_id'}
# SRP6 as the login server computes it (src/shared/Crypto/Authentication/SRP6.cpp).
SRP_N = int('894B645E89E1535BBDAD5B8B290650530801B18EBFBF5E8FAB3C82872A3E9BB7', 16)


def srp_verifier(sha_pass_hash, salt_hex):
    salt = int(salt_hex, 16)
    x = hashlib.sha1(salt.to_bytes((salt.bit_length() + 7) // 8, 'little') + bytes.fromhex(sha_pass_hash)).digest()
    return format(pow(7, int.from_bytes(x, 'little'), SRP_N), 'X')


# Account tables moved to realmd (the rest of realmd stays VMaNGOS's: realms, clients, ...).
REALMD_TABLES = ['account', 'realmcharacters', 'account_banned', 'ip_banned']


def note(msg):
    report.append(msg)
    print(msg, flush=True)


def run(cmd, stdin=None, check=True):
    r = subprocess.run(cmd, input=stdin, capture_output=True)
    if check and r.returncode:
        sys.exit(f"failed: {' '.join(cmd[:4])}...: {r.stderr.decode(errors='replace')[-500:]}")
    return r


def sql(stmt, db='mysql', fetch=False, check=True):
    r = run(['docker', 'exec', '-i', args.container, 'mariadb', '-uroot', f'-p{PW}', '-N', '-B',
             '--max-allowed-packet=256M', db],
            ("SET SESSION sql_mode='STRICT_ALL_TABLES,NO_ENGINE_SUBSTITUTION'; "
             "SET SESSION group_concat_max_len=1000000;\n" + stmt).encode(), check)
    if not check and r.returncode:
        return None
    return [l.split('\t') for l in r.stdout.decode().splitlines()] if fetch else r


def source(db, path, check=True):
    with open(path, 'rb') as f:
        r = run(['docker', 'exec', '-i', args.container, 'mariadb', '-uroot', f'-p{PW}',
                 '--max-allowed-packet=256M', db], f.read(), check)
    return r.returncode == 0


def tables(db):
    return {r[0] for r in sql(f"SELECT table_name FROM information_schema.tables WHERE table_schema='{db}'",
                              fetch=True)}


def cols(db, t):
    return [r[0] for r in sql(f"SELECT column_name FROM information_schema.columns WHERE table_schema='{db}' "
                              f"AND table_name='{t}' ORDER BY ordinal_position", fetch=True)]


def rows(db, t):
    return int(sql(f'SELECT COUNT(*) FROM `{db}`.`{t}`', fetch=True)[0][0])


def migrations(kind, since):
    found = []
    for d in ('old_migrations', 'migrations'):
        for f in os.listdir(os.path.join(sql_dir, d)):
            if f.endswith(f'_{kind}.sql') and f[:14] >= since:
                found.append((f[:14], os.path.join(sql_dir, d, f)))
    return [p for _, p in sorted(found)]


if run(['docker', 'container', 'inspect', args.container], check=False).returncode == 0:
    sys.exit(f'container {args.container} exists; remove it first')
os.makedirs(args.output, mode=0o700, exist_ok=True)
os.umask(0o077)
run(['docker', 'run', '-d', '--name', args.container, '--network', 'none', '--tmpfs', '/var/lib/mysql:size=8g',
     '-e', f'MARIADB_ROOT_PASSWORD={PW}', args.image, '--max-allowed-packet=256M', '--skip-log-bin'])
try:
    for _ in range(60):
        if sql('SELECT 1', check=False):
            break
        time.sleep(2)
    sql('CREATE DATABASE tw_char; CREATE DATABASE tw_logon; '
        'CREATE DATABASE characters DEFAULT CHARSET utf8 COLLATE utf8_general_ci; '
        'CREATE DATABASE realmd DEFAULT CHARSET utf8 COLLATE utf8_general_ci;')

    # 1. Tortoise's data, read-only.
    for db, path in (('tw_char', args.tw_char), ('tw_logon', args.tw_logon)):
        if args.tortoise_container:
            dump = run(['docker', 'exec', args.tortoise_container, 'sh', '-c',
                        'exec mariadb-dump --single-transaction --skip-triggers -uroot -p"$MYSQL_ROOT_PASSWORD" "$1"',
                        'sh', db]).stdout
        else:
            with open(path, 'rb') as f:
                dump = f.read()
        run(['docker', 'exec', '-i', args.container, 'mariadb', '-uroot', f'-p{PW}', '--max-allowed-packet=256M', db],
            dump)
        del dump
    note(f"Tortoise: {rows('tw_char', 'characters')} characters, {rows('tw_logon', 'account')} accounts")

    # Password hashes, before VMaNGOS's logon migrations drop the column.
    accounts = None
    if 'sha_pass_hash' in cols('tw_logon', 'account'):
        accounts = sql("SELECT id, sha_pass_hash, IFNULL(v, ''), IFNULL(s, '') FROM tw_logon.account", fetch=True)
        accounts = [(r + ['', '', ''])[:4] for r in accounts]

    # 2. VMaNGOS's upgrade since the fork. Tortoise's own migrations table has another layout.
    for db, kind in (('tw_char', 'characters'), ('tw_logon', 'logon')):
        sql('RENAME TABLE migrations TO tortoise_migrations; CREATE TABLE `migrations` (`id` varchar(255) NOT NULL, '
            'PRIMARY KEY (`id`)) ENGINE=MyISAM DEFAULT CHARSET=utf8;', db)
        failed = [os.path.basename(p) for p in migrations(kind, '20191211') if not source(db, p, check=False)]
        note(f"  {kind} migrations since the fork applied to Tortoise's copy; failed (columns Tortoise already "
             f"changed, harmless): {', '.join(failed) or 'none'}")

    # Mail Tortoise only marked as deleted: this core would deliver it again.
    if 'isDeleted' in cols('tw_char', 'mail'):
        gone = int(sql('SELECT COUNT(*) FROM tw_char.mail WHERE isDeleted <> 0', fetch=True)[0][0])
        sql('DELETE FROM tw_char.item_instance WHERE guid IN (SELECT item_guid FROM tw_char.mail_items WHERE mail_id IN '
            '(SELECT id FROM tw_char.mail WHERE isDeleted <> 0)); '
            'DELETE FROM tw_char.mail_items WHERE mail_id IN (SELECT id FROM tw_char.mail WHERE isDeleted <> 0); '
            'DELETE FROM tw_char.mail WHERE isDeleted <> 0;')
        note(f'  mail marked deleted on Tortoise, dropped with its items: {gone}')

    # 3. Target: VMaNGOS's schema as the core builds it.
    source('characters', os.path.join(sql_dir, 'characters.sql'))
    source('realmd', os.path.join(sql_dir, 'logon.sql'))
    for db, kind in (('characters', 'characters'), ('realmd', 'logon')):
        for p in migrations(kind, '0'):
            if '/old_migrations/' not in p:
                source(db, p)

    # 4. Copy the shared columns.
    held = []
    tw_c, tw_l = tables('tw_char'), tables('tw_logon')
    for t in sorted(tables('characters')):
        if t in SKIP or t not in tw_c or not rows('tw_char', t):
            continue
        have, theirs = set(cols('characters', t)), cols('tw_char', t)
        # A renamed column wins over a same-named one that a fork migration added to the copy in step 2.
        chosen = {c: c for c in theirs if c in have}
        chosen.update({RENAMED[(t, c)]: c for c in theirs if (t, c) in RENAMED and RENAMED[(t, c)] in have})
        pairs = sorted(chosen.items())
        sql(f"INSERT INTO characters.`{t}` ({', '.join(f'`{p}`' for p, _ in pairs)}) "
            f"SELECT {', '.join(f'`{c}`' for _, c in pairs)} FROM tw_char.`{t}`;")
        extra = [c for c in theirs if RENAMED.get((t, c), c) not in have]
        note(f"  characters.{t}: {rows('characters', t)} rows" + (f"; Tortoise columns held back: {', '.join(extra)}"
                                                                   if extra else ''))
        if extra:
            held.append(('tw_char', t, extra))
    for t in REALMD_TABLES:
        if t not in tw_l or not rows('tw_logon', t):
            continue
        tcols = cols('realmd', t)
        common = [c for c in tcols if c in set(cols('tw_logon', t))]
        src = [f'`{c}`' for c in common]
        if t == 'account':  # Tortoise renamed gmlevel to rank
            common.append('gmlevel')
            src.append('`rank`')
        sql(f"DELETE FROM realmd.`{t}`; INSERT INTO realmd.`{t}` ({', '.join(f'`{c}`' for c in common)}) "
            f"SELECT {', '.join(src)} FROM tw_logon.`{t}`;")
        if t == 'account':
            # The core reads an account's level from account_access (account.gmlevel is
            # a leftover column), on VMaNGOS's scale: Tortoise's observer, moderator,
            # developer and administrator (1-4; 5 is its level above that) become
            # ticket master, game master, developer and administrator.
            sql("DELETE FROM realmd.account_access; "
                "INSERT INTO realmd.account_access (id, gmlevel, RealmID) "
                "SELECT id, ELT(`rank`, 2, 3, 5, 6, 6), -1 FROM tw_logon.account WHERE `rank` BETWEEN 1 AND 5;")
            note(f"  realmd.account_access: {rows('realmd', 'account_access')} accounts with a GM level")
            # Login values. Tortoise writes v and s at an account's first login; this
            # core has no sha_pass_hash and needs them.
            if accounts is not None:
                def has_values(v, s_):  # Tortoise also leaves "0" in both
                    return bool(v.strip('0') and s_.strip('0'))
                known = [(h, v, s_) for _, h, v, s_ in accounts if len(h) == 40 and has_values(v, s_)]
                good = sum(1 for h, v, s_ in known if int(v, 16) == int(srp_verifier(h, s_), 16))
                note(f'  login values: {good} of {len(known)} existing ones reproduced from sha_pass_hash (the check)')
                made = 0
                if good == len(known):
                    for i, h, v, s_ in accounts:
                        if len(h) == 40 and not has_values(v, s_):
                            salt = format(int.from_bytes(os.urandom(32), 'big') | 1, 'X')
                            sql(f"UPDATE realmd.account SET v='{srp_verifier(h, salt)}', s='{salt}' WHERE id={int(i)};")
                            made += 1
                    note(f'  login values computed for accounts that never logged in: {made}')
                else:
                    note('  WARNING: the check failed, no login values computed; accounts without v and s cannot log in')
        extra = [c for c in cols('tw_logon', t) if c not in set(tcols) and c not in ('rank', 'sha_pass_hash')]
        note(f"  realmd.{t}: {rows('realmd', t)} rows" + (f"; Tortoise columns held back: {', '.join(extra)}"
                                                          if extra else ''))
        if extra:
            held.append(('tw_logon', t, extra))

    # 5. Tortoise-only data: held back with the keys needed to put it back.
    lines = ['-- Tortoise-only character and account data, held back by convert_characters.py.',
             '-- Restore into the matching database once the feature is ported. Private: account data.']
    keys = {'characters': ['guid'], 'item_instance': ['guid'], 'account': ['id'], 'character_inventory': ['item_guid'],
            'mail': ['id'], 'auction': ['id']}
    for db, t, extra in held:
        k = keys.get(t)
        if not k:
            note(f'  WARNING: no key for {db}.{t}; its Tortoise columns are not held back')
            continue
        src_k = [c for c in k if c in cols(db, t)]
        for r in sql(f"SELECT CONCAT('UPDATE `{t}` SET ', CONCAT_WS(', ', "
                     + ', '.join(f"CONCAT('`{c}`=', QUOTE(`{c}`))" for c in extra)
                     + f"), ' WHERE ', CONCAT_WS(' AND ', "
                     + ', '.join(f"CONCAT('`{c}`=', QUOTE(`{c}`))" for c in src_k)
                     + f"), ';') FROM `{db}`.`{t}`", fetch=True):
            lines.append(r[0])
    held_tables = 0
    for db, have in (('tw_char', tw_c - tables('characters')), ('tw_logon', tw_l - tables('realmd'))):
        for t in sorted(have - NOT_KEPT - {'tortoise_migrations'}):
            if not rows(db, t):
                continue
            dump = run(['docker', 'exec', args.container, 'mariadb-dump', '-uroot', f'-p{PW}', '--skip-dump-date',
                        '--single-transaction', db, t]).stdout.decode()
            lines.append(f'-- {db}.{t}\n' + dump)
            held_tables += 1
            note(f'  held back: {db}.{t} ({rows(db, t)} rows)')
    with open(os.path.join(args.output, 'heldback.sql'), 'w') as f:
        f.write('\n'.join(lines) + '\n')
    note(f'  held back: Tortoise columns of {len(held)} tables, {held_tables} Tortoise tables')

    # 6. Output.
    with open(os.path.join(args.output, 'characters.sql'), 'wb') as f:
        f.write(run(['docker', 'exec', args.container, 'mariadb-dump', '-uroot', f'-p{PW}', '--skip-dump-date',
                     '--single-transaction', '--max-allowed-packet=256M', 'characters']).stdout)
    with open(os.path.join(args.output, 'realmd.sql'), 'wb') as f:
        f.write(run(['docker', 'exec', args.container, 'mariadb-dump', '-uroot', f'-p{PW}', '--skip-dump-date',
                     '--no-create-info', '--replace', '--single-transaction', 'realmd'] + REALMD_TABLES
                    + ['account_access']).stdout)
    with open(os.path.join(args.output, 'report.txt'), 'w') as f:
        f.write('\n'.join(report) + '\n')
    print(f'Wrote {args.output}/characters.sql, realmd.sql, heldback.sql, report.txt')
finally:
    if not args.keep_container:
        run(['docker', 'rm', '-f', args.container], check=False)
