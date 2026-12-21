# mod-zone-hinterlands (local only, not for the core)

Hinterlands's C++ lives here and nowhere else:
its files are gone from the core, with their lines in `src/scripts/CMakeLists.txt` and
`ScriptLoader.cpp`; the module registers their scripts under the names the world database gives.

Taken from the core:

- `src/scripts/world/hinterlands.cpp`

## The switch

- **loaded**: its C++ runs, as before;
- **unloaded** (`module unload mod-zone-hinterlands` on a running server, or `mod-zone-hinterlands.Enable = 0` for the next
  start): the names find no script, and the core gives the creatures their `ai_name`.

Split out of the core by script.
