# mod-shadowfang-keep (local only, not for the core)

Shadowfang Keep's C++ lives here and nowhere else:
its files are gone from the core, with their lines in `src/scripts/CMakeLists.txt` and
`ScriptLoader.cpp`; the module registers their scripts under the names the world database gives.

Taken from the core:

- `src/scripts/dungeons/shadowfang_keep/instance_shadowfang_keep.cpp`

## The switch

- **loaded**: its C++ runs, as before;
- **unloaded** (`module unload mod-shadowfang-keep` on a running server, or `mod-shadowfang-keep.Enable = 0` for the next
  start): the names find no script, and the core gives the creatures their `ai_name`.

Split out of the core by script.
