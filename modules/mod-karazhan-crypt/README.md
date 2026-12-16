# mod-karazhan-crypt (local only, not for the core)

Karazhan Crypt's C++ lives here and nowhere else (EPIC10's AM1, `handoff/manager-091`, and AM2):
its files are gone from the core, with their lines in `src/scripts/CMakeLists.txt` and
`ScriptLoader.cpp`; the module registers their scripts under the names the world database gives.
After AM2 the core has no built C++ of map 800 or of the gate on map 0 left.
The module registers 8 names (2 AddSC functions). One of them, `karazhan_crypt_gate`, is an object on
map 0 (Deadwind Pass), outside the instance: the module's switch reaches the open world.

Taken from the core:

- `src/scripts/dungeons/karazhan_crypt/instance_karazhan_crypt.cpp`

AM2 (1181dev, base `df6d9df1`, with the Stormwind Vaults move on top) took the last file, wrapped in
`namespace mod_karazhan_crypt` (AM1 had left it in the core on purpose):

- `src/scripts/dungeons/karazhan_crypt/karazhan_crypt_triggers.cpp` (the Remains Trigger and the Tomb Bats
  Waiting objects, and the Karazhan Crypt Gate)

## The switch

- **loaded**: its C++ runs, as before;
- **unloaded** (`module unload mod-karazhan-crypt` on a running server, or `mod-karazhan-crypt.Enable = 0` for the next
  start): the names find no script, and the core gives the creatures their `ai_name`.

## Module off

With the module unloaded, map 800 gets a `GenericInstanceData` (as since AM1) and the rows. Lost with the C++ of
this move:

- the Skeletal Remains never rise (no Remains Active 177311 is ever placed);
- the tomb-bat ambush: no Tomb Bats Active 177301, no music 1171, no Crypt Fearfeaster summoned;
- the gate's key rule: its lock alone decides (a lockpick opens it), no kneel, no "Requires Karazhan Crypt Key.";
- and, as since AM1, the instance's door and line hooks, the runes, the Watcher, the remains and the bats, where
  A31's rows (t1_world) do not say them.

Nothing is saved either way, so a save loads both ways. The full list, covered and not covered, is in the trt
repo: the spec section "What module off means for the map" in `docs/am2-karazhan-crypt-module-move-spec.md` and
`docs/am2-karazhan-crypt-module-off-findings.md`.

Made by trt's `scripts/am1_modules.py`.
