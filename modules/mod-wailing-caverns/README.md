# mod-wailing-caverns (local only, not for the core)

Wailing Caverns's C++ lives here and nowhere else (a later step moved the last core files in):
its files are gone from the core, with their lines in `src/scripts/CMakeLists.txt` and
`ScriptLoader.cpp`; the module registers their scripts under the names the world database gives.

Taken from the core:

- `src/scripts/dungeons/wailing_caverns/instance_wailing_caverns.cpp`
- `src/scripts/dungeons/wailing_caverns/wailing_caverns.cpp`

The second move moved the last core files, so the map has no built C++ outside the module:

- `src/scripts/dungeons/wailing_caverns/wailing_caverns_disciple.cpp` (the Disciple of Naralex's escort and the awakening; registered)
- `src/scripts/dungeons/wailing_caverns/def_wailing_caverns.h` (the header, now wrapped in `namespace mod_wailing_caverns`; the module no longer includes a core path)

The module registers 3 names.

## Module off

Lost with the C++ is the Disciple's escort and the awakening: the Disciple has no AI, nothing starts, Mutanus cannot be got and slot 4 is never DONE.

## The switch

- **loaded**: its C++ runs, as before;
- **unloaded** (`module unload mod-wailing-caverns` on a running server, or `mod-wailing-caverns.Enable = 0` for the next
  start): the names find no script, and the core gives the creatures their `ai_name`.

Split out of the core by script.
