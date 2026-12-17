# tools/mcm

Helpers for the module (MCM) layer of the core. Most are one-off analysis scripts. Their usage is in each script's docstring.

## The export list of mangosd.exe (Windows)

`src/mangosd/mcm_exports.def` is the set of core symbols a dynamic module may import. `tools/mcm/gen_exports.py` generates it from the core's static libraries. Two reviewed files decide what is selected:

- `modules/mcm_export_classes.txt` lists classes. All members of a listed class are exported, plus its vtable and its `Singleton<T>` statics.
- `modules/mcm_export_symbols.txt` lists free functions and variables by name. A line `=<mangled> [DATA]` adds one exact symbol: a single member, a single overload, or a symbol `mangosd` defines itself.

Free functions named `Mcm*` are selected by their prefix. The exception is a helper that is `inline` in a `src/game/Mcm/*.h` header. A module compiles its own copy of such a helper. The core's library carries an out-of-line copy only when the optimizer chose not to inline one call. Selecting those copies would make the list depend on inlining decisions.

The list is **append-only**. The generator keeps every entry already in the committed `.def` (it reports them as "pinned") as long as the symbol still exists in the core, even when the two lists above no longer select it. Before this rule, ~30 entries had been added to the `.def` by hand without a line in either list: PetAI/GuardAI/TotemAI/CritterAI members, the CreatureEventAI timers, the War Effort and talent helpers, a few stores. A plain regeneration silently dropped them, and the modules using them stopped linking.

Do not hand-edit the `.def`. To publish a new symbol, add a line to one of the two lists (an `=<mangled>` line for a single symbol), regenerate, and bump the API minor.

Regenerate from a Release build directory. The script runs `dumpbin` on all core libraries (the `CORE_LIBS` list) and on mangosd's own object files:

    python tools/mcm/gen_exports.py --classes modules/mcm_export_classes.txt --symbols modules/mcm_export_symbols.txt \
        --out src/mangosd/mcm_exports.def --build-dir <build> [--config Release] [-v]

Always pass the whole build directory, not a subset of libraries. A symbol missing from the given libraries counts as "gone". If a committed entry is gone (renamed or removed in the core), the run refuses to write and lists the entry. Look at it, then rerun with `--drop-gone`. A lambda instantiation (`<lambda_...>`) is the one exception: no module can import one, so it is never selected and drops by itself when its hash changes.

The output is sorted and comes out byte-identical when the libraries and lists are the same.

Check that the committed list covers what the built modules need. Run this after building the modules (it writes nothing):

    python tools/mcm/gen_exports.py --classes modules/mcm_export_classes.txt --symbols modules/mcm_export_symbols.txt \
        --out src/mangosd/mcm_exports.def --build-dir <build> --check

`--check` reads the undefined externals of every `modules/mod_*.dir/<config>/*.obj`. It fails, naming the module, when the core defines one of them and the `.def` lacks it. It works from object files, so it catches the gap even when the module's link already failed. It also lists the entries a regeneration would add.
