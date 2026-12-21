# mod-tortoise-db-scripts import: the module's own files

This folder holds only the **mechanism** of the rows import package, the files that change together with the module's C++:

- `00_schema.sql` - column widening of `conditions` / `generic_scripts`, `mcm_import_state` and the five hook tables.
- `47_drop_legacy_script_table.sql` - the table `mcm_drop_legacy_script` (read by `DropLegacyScripts`).
- `55_deal_damage_kill_datalong.sql` - puts DEAL_DAMAGE kill rows into the form the module's script loader accepts.
- `90_state.sql` - `mcm_import_state.numbering_version` (read by `ImportedNumbering`).
- `apply.py` and `MD5SUMS.txt` (md5 of the four files above).

The **content** (conditions, generic scripts, hook-table rows, references, the raid creature rows, `EXPECTED.txt`, `tw_ids.txt`,
`91_content_version.sql`) lives in the database repository, `sql/rows_package/` (its README describes it); the easter-egg rows are in its
`sql/easter_egg/`. The module loads with none of it (`>> Loaded 0 ...`, nothing is refused); it warns when the content version
(`mcm_content_version`, kContentVersion in `src/McmTwTranslate.cpp`) is missing and logs an error when it differs.

Apply on a pristine vmangos base (the six tables of `../module_tables.sql` first):

    python apply.py --db <database> --package-dir <database repository>/sql/rows_package [--host ..] [--port ..] [--user ..] [--password ..]

`--package-dir` (or the environment variable `MCM_ROWS_PACKAGE_DIR`) is required. The order of the files is the list `FILES` in `apply.py`
(the module's files and the package's files interleaved by their NN prefix). The generators in `../../tools/` write the content into that
directory (`--out` or `MCM_ROWS_PACKAGE_DIR`) and `00_schema` / `90_state` here (`--mechanism-out`, default this folder).
