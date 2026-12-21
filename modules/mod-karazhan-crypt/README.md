# mod-karazhan-crypt (local only, not for the core)

Karazhan Crypt's C++ lives here and nowhere else:
its files are gone from the core, with their lines in `src/scripts/CMakeLists.txt` and
`ScriptLoader.cpp`; the module registers their scripts under the names the world database gives.
After the second move the core has no built C++ of map 800 or of the gate on map 0 left.
The module registers 8 names (2 AddSC functions). One of them, `karazhan_crypt_gate`, is an object on
map 0 (Deadwind Pass), outside the instance: the module's switch reaches the open world.

Taken from the core:

- `src/scripts/dungeons/karazhan_crypt/instance_karazhan_crypt.cpp`

The second move took the last file, wrapped in
`namespace mod_karazhan_crypt` (the first move had left it in the core on purpose):

- `src/scripts/dungeons/karazhan_crypt/karazhan_crypt_triggers.cpp` (the Remains Trigger and the Tomb Bats
  Waiting objects, and the Karazhan Crypt Gate)

## The switch

- **loaded**: its C++ runs, as before;
- **unloaded** (`module unload mod-karazhan-crypt` on a running server, or `mod-karazhan-crypt.Enable = 0` for the next
  start): the names find no script, and the core gives the creatures their `ai_name`.

## Module off

With the module unloaded, map 800 gets a `GenericInstanceData` (as since the first move) and the rows. Lost with the C++ of
this move:

- the Skeletal Remains never rise (no Remains Active 177311 is ever placed);
- the tomb-bat ambush: no Tomb Bats Active 177301, no music 1171, no Crypt Fearfeaster summoned;
- the gate's key rule: its lock alone decides (a lockpick opens it), no kneel, no "Requires Karazhan Crypt Key.";
- and, as since the first move, the instance's door and line hooks, the runes, the Watcher, the remains and the bats, where
  the rows do not say them.

Nothing is saved either way, so a save loads both ways.

Split out of the core by script.
