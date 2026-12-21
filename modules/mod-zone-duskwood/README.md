# mod-zone-duskwood (local only, not for the core)

Duskwood's C++ lives here and nowhere else:
its files are gone from the core, with their lines in `src/scripts/CMakeLists.txt` and
`ScriptLoader.cpp`; the module registers their scripts under the names the world database gives.

Taken from the core:

- `src/scripts/world/duskwood.cpp`

## The switch

- **loaded**: its C++ runs, as before;
- **unloaded** (`module unload mod-zone-duskwood` on a running server, or `mod-zone-duskwood.Enable = 0` for the next
  start): the names find no script, and the core gives the creatures their `ai_name`.

Split out of the core by script.

## Source

- Origin: Tortoise WoW core (modules/ folder); the script exists in vmangos/core (src/scripts/), the same header style is in vmangos/core.
- Author as named in the file headers: the author named in the header ("Auteur") ; file authors ("Auteur"): Chakor.
- Files carrying these headers (1): `src/duskwood.cpp`.
- The headers are kept exactly as found in the source. The files are distributed under GPL-2.0 as part of this derived work (see the NOTICE file in the repository root).
