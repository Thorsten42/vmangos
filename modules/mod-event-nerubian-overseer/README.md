# mod-event-nerubian-overseer (local only, not for the core)

Nerubian Overseer's C++ lives here and nowhere else:
its files are gone from the core, with their lines in `src/scripts/CMakeLists.txt` and
`ScriptLoader.cpp`; the module registers their scripts under the names the world database gives.

Taken from the core:

- `src/scripts/events/boss_nerubian_overseer.cpp`

## The switch

- **loaded**: its C++ runs, as before;
- **unloaded** (`module unload mod-event-nerubian-overseer` on a running server, or `mod-event-nerubian-overseer.Enable = 0` for the next
  start): the names find no script, and the core gives the creatures their `ai_name`.

Split out of the core by script.
