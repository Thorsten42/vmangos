# mod-event-stormwind-rendezvous (local only, not for the core)

the Stormwind rendezvous's C++ lives here and nowhere else:
its files are gone from the core, with their lines in `src/scripts/CMakeLists.txt` and
`ScriptLoader.cpp`; the module registers their scripts under the names the world database gives.

Taken from the core:

- `src/scripts/events/quest_stormwind_rendezvous.cpp`
- `src/scripts/events/quest_stormwind_rendezvous.h`

## The switch

- **loaded**: its C++ runs, as before;
- **unloaded** (`module unload mod-event-stormwind-rendezvous` on a running server, or `mod-event-stormwind-rendezvous.Enable = 0` for the next
  start): the names find no script, and the core gives the creatures their `ai_name`.

Split out of the core by script.
