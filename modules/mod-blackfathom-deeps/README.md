# mod-blackfathom-deeps (local only, not for the core)

Blackfathom Deeps's C++ lives here and nowhere else:
its files are gone from the core, with their lines in `src/scripts/CMakeLists.txt` and
`ScriptLoader.cpp`; the module registers their scripts under the names the world database gives.

Taken from the core:

- `src/scripts/dungeons/blackfathom_deeps/blackfathom_deeps.h`
- `src/scripts/dungeons/blackfathom_deeps/boss_velthelaxx_the_defiler.cpp`
- `src/scripts/dungeons/blackfathom_deeps/instance_blackfathom_deeps.cpp`

## The switch

- **loaded**: its C++ runs, as before;
- **unloaded** (`module unload mod-blackfathom-deeps` on a running server, or `mod-blackfathom-deeps.Enable = 0` for the next
  start): the names find no script, and the core gives the creatures their `ai_name`.

Split out of the core by script.
