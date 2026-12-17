# mod-blackwing-lair (local only, not for the core)

Blackwing Lair's C++ lives here and nowhere else: its files are gone from the core, with their lines in
`src/scripts/CMakeLists.txt` and `ScriptLoader.cpp` (EPIC10's AM1, `handoff/manager-091`, then AM2 for the rest:
the whole folder `src/scripts/dungeons/blackwing_lair/` left the core). The module registers every script under the
names the world database gives.

Taken from the core:

- `blackwing_lair.h`
- `blackwing_lair_trash.cpp`
- `boss_broodlord_lashlayer.cpp`
- `boss_ebonroc.cpp`
- `boss_firemaw.cpp`
- `boss_flamegor.cpp`
- `blackwing_lair_death_talon_captain.cpp`
- `boss_vaelastrasz.cpp` -- copied whole at first while the core kept his quest accept under the same name; that part
  went with the rest (AM2)
- `boss_razorgore.cpp` (Razorgore and `trigger_orb_of_command`), `boss_chromaggus.cpp`, `boss_victor_nefarius.cpp`,
  `boss_nefarian.cpp` (with `npc_corrupted_totem` and the spell script `spell_nefarian_corrupted_totems`),
  `instance_blackwing_lair.cpp` (the instance, the egg, the orb, the Suppression Device, `at_orb_of_command`, the
  technicians) -- AM2, `git mv` into the namespace `mod_blackwing_lair`

## The switch

- **loaded**: its C++ runs, as before;
- **unloaded** (`module unload mod-blackwing-lair` on a running server, or `mod-blackwing-lair.Enable = 0` for the next
  start): the names find no script, and the core gives the creatures their `ai_name`.

## Module off

With the module unloaded the map has no instance script; the core gives it a `GenericInstanceData` (64 slots,
saved as written). A28's rows write slots 1-5, 8 and 9 and read 0, 1, 8 and 9, all below 64, and the C++ writes the
same values, so with the module on or off they agree. What the rows do not say is lost with the C++, and it is a lot:
the six bosses after Razorgore are `spawn_flags` 2 (disabled) rows that only the instance's `Update` spawns, so they do
not appear; every door, the egg and orb, the Suppression Devices, the anti-cheat poll, the technicians' shared
threat and their run, the eggs' count (12 = IN_PROGRESS, never DONE), Chromaggus's breaths, Nefarius's drakes, the
Scepter run, Nefarian's seam (generic script 4690100 is never started) and Vaelastrasz's quest accept. Razorgore,
Chromaggus, Victor Nefarius and Nefarian have no rows at all. A save made with the module on loads with it off
with slot 9 holding the breath seed (the rows read it as the Scepter run), and one made off loads on with the two seeds
and the Scepter run zeroed. The full list, grouped, is `docs/am2-bwl-module-off-findings.md` in the trt repo.

## Spell and aura scripts

Registered in `boss_nefarian.cpp` with `spell_nefarian_corrupted_totems`: `spell_shadow_flame_script` (Tortoise
`boss_nefarian.cpp:725`) and the aura `spell_nefarian_wild_magic` (`:753`).

Blocked, the core has no hook for them (left out, core untouched): `spell_nefarian_warrior_call` needs
`AuraScript::BlocksShapeshift(Aura*)` and `AuraScript::GetShapeshiftExitSpell(Aura*, ShapeshiftForm)` (shapeshift cast
refused while the aura lasts, and the form to fall back to when it ends); `spell_nefarian_mage_call` needs
`AuraScript::OnTransformDisplay(Aura*, uint32& displayId, float& scale)` (the polymorph display chosen per apply).

Made by trt's `scripts/am1_modules.py` (AM1); the AM2 move was by hand, from `docs/am2-bwl-module-move-spec.md`.
