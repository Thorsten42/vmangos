# Moving to this fork and updating it (for agents)

This file is written for an AI agent that a realm owner asked to do one of
two things:

- **Part 1:** move their accounts and characters from a TortoiseWoW server
  to a server built from `tortoise-1181`.
- **Part 2:** update a realm that already runs this fork to a newer state
  of the branch.

It is the only description of both; there is no step-by-step tutorial for
people, on purpose. Read the part you need whole before you start. The
rules apply to both parts.

# Part 1: from TortoiseWoW

## What this covers, and what not

- **Covered:** one move, from TortoiseWoW's `tw_char` and `tw_logon`
  databases to the `characters` and `realmd` databases of this fork, at the
  commit you have checked out.
- **Not covered here:** updating a realm of this fork; that is part 2.
- **Not moved:** the world database (it comes from this fork's dump and
  migrations), server state (respawn timers, instance resets and bindings,
  event state, Tortoise's `variables`), logs.
- Running this fork's migrations directly on Tortoise's databases does not
  work: Tortoise already has some of the same tables and columns under other
  names, and marks deleted mail instead of deleting it. Use the converter.

## Rules

- Work on copies. The converter only reads its input; you still make a
  backup of Tortoise's databases and of the target's before you import.
- The output holds account data (names, e-mail addresses, login values).
  Keep it in a private folder, never print rows, never put it in a
  repository, a chat or a report. Report counts only.
- Stop the Tortoise server before the final dump, and the target's mangosd
  and realmd before the import.
- Ask the owner before anything that replaces data in the target: the import
  overwrites every account and character there.
- Convert at the commit the target server was built from. The converter
  builds its target schema from the checkout it lies in.

## Steps

1. **Dump Tortoise's two databases** (server stopped):

   ```bash
   mariadb-dump --single-transaction --skip-triggers -uroot -p tw_char  > tw_char.sql
   mariadb-dump --single-transaction --skip-triggers -uroot -p tw_logon > tw_logon.sql
   ```

2. **Convert** (needs docker and Python 3; it starts a throwaway MariaDB
   container without network and removes it at the end):

   ```bash
   python3 sql/turtle/tools/convert_characters.py OUT --tw-char tw_char.sql --tw-logon tw_logon.sql
   ```

   `OUT/report.txt` lists what happened, in counts. Read it: a `WARNING`
   line needs a decision before you go on. The script's docstring says what
   it does beyond copying the shared columns (renamed columns, deleted mail,
   GM levels, login values for accounts that never logged in).

3. **Prepare the target**: the fork's databases as its README describes,
   with every migration in `sql/migrations` applied. Back up `characters`
   and `realmd`.

4. **Import** (mangosd and realmd stopped):

   - `characters`: drop and recreate the database, load `OUT/characters.sql`.
     It contains the schema and the `migrations` table of the commit you
     converted at.
   - `realmd`: delete the rows of `account`, `account_access`,
     `account_banned`, `ip_banned` and `realmcharacters`, then load
     `OUT/realmd.sql` (data only). Keep `realmlist` and the other tables.
   - Apply `sql/migrations` again for both databases; nothing should be
     pending.
   - If the realm uses modules with their own character tables
     (TortoiseBots), apply their character SQL now, as on a new realm.

5. **Restore what the converter held back and the fork has a place for.**
   `OUT/heldback.sql` holds Tortoise-only columns and tables.
   `restore_heldback.py` keeps the part that fits the target's schema and
   prints SQL for the database root:

   ```bash
   mariadb -N -B -uroot -p -e "SELECT table_schema, table_name, column_name FROM information_schema.columns WHERE table_schema IN ('characters','realmd')" > schema.tsv
   python3 sql/turtle/tools/restore_heldback.py OUT/heldback.sql schema.tsv | mariadb -uroot -p
   ```

   Its messages on stderr name the tables and columns it restored. Keep
   `heldback.sql`: when a later state of the fork ports another Tortoise
   system, the same command restores that part (it overwrites what players
   changed in those columns since).

6. **Start the realm and check** (next section).

## Checks after the move

| Check | How |
| --- | --- |
| Counts | Accounts, characters, guilds, items, mails, pets and auctions in the target equal the report's counts (mail: minus the dropped ones) |
| Start | mangosd starts; `DBErrors.log` and the `ERROR` lines of `Server.log` show nothing beyond the known lines in `.claude/skills/port-tortoise/SKILL.md` |
| Login | An account that played on Tortoise logs in with its old password; so does one that never logged in there, if the report says login values were computed |
| GM levels | A GM account has its level (`account_access`; the scale differs: Tortoise's 1-5 became 2, 3, 5, 6, 6) |
| A character | Enters the world where it logged out; bags, bank, equipment, spells, talents, skills, reputations, quest log, pet and mounts are there |
| Mail | The mailbox shows no mail the player had deleted |
| Tortoise systems | Whatever the realm used: hardcore state, titles, transmog looks, guild bank, PvP currency, shop coins. A system that shows nothing may still be in `heldback.sql` because the fork has not ported it |

`ingame_checks.md` describes how to look at a realm without a person, with
the benilla client.

## When something does not fit

- **The report's login check fails** (`... of ... existing ones
  reproduced`): the source does not store passwords the way TortoiseWoW
  does. No login values are computed then; accounts without them need a new
  password (`account set password` on the server console).
- **A migration error during conversion** stops the script unless it is one
  of VMaNGOS's own migrations on Tortoise's copy; those failures are listed
  in the report and expected for columns Tortoise had already changed.
- **A table the converter does not know** in a modified Tortoise core is
  held back as a whole. Look at it with the owner; do not drop it.
- **Bots**: TortoiseBots' own tables are held back and restored in step 5
  once the module's tables exist in the target (step 4, last point).

Report to the owner: the report's counts, each check with its result, and
everything that is still only in `heldback.sql`.

# Part 2: updating a realm of this fork

## Why this is not a plain `git pull`

`tortoise-1181` is a series of commits that is rebased on VMaNGOS and
force-pushed. A fix is folded into the commit it belongs to, so commit ids
change, and a migration that a realm has already applied can change later
or, rarely, disappear. The world dump can be replaced by a rebuilt one. An
update therefore compares two states of the tree, not a list of new
commits. Nothing here is automated, and no state is guaranteed to update
without thought: you work it out for the realm in front of you.

States that were published and later replaced stay on GitHub as tags:
`tortoise-1181-<date>` and `archive/tortoise-1181-<date>`
(`git fetch --tags origin`). The branch head is the newest state.

## 1. Find the state the realm runs (`OLD`)

Use the first of these that gives an answer, and confirm it with the next:

1. The checkout the server was built from: `git rev-parse HEAD` there. A
   rebase or pull must not have happened yet; if it has, look in
   `git reflog`.
2. The running server: `.server info` (or the `Core revision` line at the
   top of `Server.log`) prints the commit id and its date.
3. The tags: `git tag --contains <commit>` or, when the commit is in no
   tag, `git log -1 <commit>` in a clone that still has it. A commit you
   cannot find at all means the realm was built from a state that was never
   tagged: take the newest tag that is not newer than the commit's date as
   an approximation, and treat every applied migration as possibly changed.
4. The databases: `SELECT MAX(id) FROM migrations` in the world,
   characters and logon databases. The newest id that `OLD`'s
   `sql/migrations` holds for each database should be that value. If the
   database is behind, migrations were not applied; if it is ahead, `OLD`
   is wrong.

Also note what is local to the realm: its own commits on top (cherry-pick
them later), modules in `modules/`, changed `.conf` values, and rows
changed by hand in the world database.

## 2. Pick the target (`NEW`)

The branch head (`origin/tortoise-1181` after a fetch), unless the owner
names a tag. Read `git log --oneline OLD..NEW` only for orientation: after a
rebase it lists the whole series. What changed is `git diff OLD NEW`.

## 3. Work out what the update needs

| Question | Command | If yes |
| --- | --- | --- |
| Was the world dump replaced? | `git diff --stat OLD NEW -- 'sql/turtle/*.7z'` | Reload the world (below) |
| Did a world migration that is applied change or go? | `git diff --name-status OLD NEW -- 'sql/migrations/*_world.sql'`, lines not starting with `A`, for ids in the world's `migrations` table | Reload the world. Or, for a small change, read its diff and apply the difference by hand |
| The same for characters, logon and logs | `... -- 'sql/migrations/*_characters.sql'` and so on | Never reload these. Read the diff of each changed migration and write the SQL that brings the database from the old result to the new one; show it to the owner first |
| New migrations | Lines starting with `A` | Applied in step 5 |
| Did held-back module data change? | `git diff --stat OLD NEW -- sql/turtle/heldback/tortoisebots.sql` | Apply the file again after the world migrations, if the realm builds TortoiseBots |
| Did the extractors or the data formats change? | `git diff --stat OLD NEW -- contrib/extractor contrib/vmap_extractor contrib/vmap_assembler contrib/mmap` | Extract again with the new tools; mangosd refuses outdated maps at start |
| New or renamed settings? | `git diff OLD NEW -- 'src/mangosd/mangosd.conf.dist.in' 'src/realmd/realmd.conf.dist.in'` | Carry them into the realm's `.conf` files; the server ignores unknown keys silently |
| Module interface | The module's own repository and `modules/README.md` | Update the module checkout to a state that fits `NEW` |

**Reloading the world** is always correct for the world database, because
players do not write to it: create a fresh world database from `NEW`'s
dump and apply all of `NEW`'s world migrations, then the held-back module
data if the realm builds the module. Two things are lost and have to be
carried over by hand: the table `variables` (the core's saved state, for
example event progress; export it before and import it after) and every
row the realm's owner changed by hand.

## 4. Back up

Stop mangosd and realmd. Dump all databases (world, characters, logon,
logs) and keep the old build and its configs until the new one has run.
Without a backup that you have checked, stop here.

## 5. Update

1. Move the checkout to `NEW` (`git fetch origin`, then
   `git checkout -B tortoise-1181 origin/tortoise-1181` or the tag). Put
   the realm's own commits back on top with `git cherry-pick`; resolve
   conflicts by reading what `NEW` does in that place now.
2. Build, as the README describes. Extract again if step 3 said so.
3. Databases: reload the world if step 3 said so; apply the hand-written
   SQL for changed migrations; then apply every migration of
   `sql/migrations` that is not in each database's `migrations` table, in
   name order. Module SQL as on a new realm.
4. Configs: carry over new settings.
5. Start mangosd.

## 6. Check

| Check | How |
| --- | --- |
| Version | `.server info` prints `NEW`'s commit |
| Migrations | For each database, every id of `NEW`'s `sql/migrations` is in its `migrations` table |
| Start | `DBErrors.log` and the `ERROR` lines of `Server.log` show nothing beyond the known lines in `.claude/skills/port-tortoise/SKILL.md` |
| Data | The counts of accounts, characters, items, mails and guilds equal those before the update |
| A character | Logs in where it logged out, with its bags, quests and mail |
| What changed | Try what the commits between the two states touched; `ingame_checks.md` lists what is not yet seen in game |

Report to the owner: `OLD` and `NEW`, what step 3 found, every hand-written
statement, each check with its result, and where the backup is. If
something is wrong after the start, stop the server and restore the backup
with the old build; do not repair a live database by trial.
