# mod-zulgurub (local only, not for the core)

Zulgurub's C++ lives here and nowhere else (EPIC10's AM1, `handoff/manager-091`, then AM2 for the rest):
its files are gone from the core, with their lines in `src/scripts/CMakeLists.txt` and `ScriptLoader.cpp` (the whole
Zulgurub folder under `src/scripts/dungeons` left the core); the module registers their scripts under the names the world
database gives.

Taken from the core:

- `src/scripts/dungeons/zulgurub/boss_gahzranka.cpp`
- `src/scripts/dungeons/zulgurub/boss_venoxis.cpp`
- `src/scripts/dungeons/zulgurub/zulgurub_bat_rider.cpp`
- `src/scripts/dungeons/zulgurub/zulgurub_gong.cpp`
- `src/scripts/dungeons/zulgurub/zulgurub_trash.cpp`
- `src/scripts/dungeons/zulgurub/boss_jeklik.cpp`
- `src/scripts/dungeons/zulgurub/zulgurub_brazier_tablets.cpp`
- `src/scripts/dungeons/zulgurub/zulgurub_shade_of_jindo.cpp`
- `src/scripts/dungeons/zulgurub/zulgurub_ohgan.cpp`
- AM2, `git mv` into the namespace `mod_zulgurub` (the header too, as `mod-temple-of-ahnqiraj`'s
  `temple_of_ahnqiraj.h`: class `instance_zulgurub` has members defined out of class in `instance_zulgurub.cpp`),
  13 files: `zulgurub.h`, `instance_zulgurub.cpp` (the instance and `event_summon_gahzranka`), `boss_arlokk.cpp`,
  `boss_grilek.cpp`, `boss_hakkar.cpp`, `boss_hazzarah.cpp`, `boss_jindo.cpp`, `boss_mandokir.cpp`, `boss_marli.cpp`,
  `boss_renataki.cpp`, `boss_thekal.cpp`, `boss_wushoolay.cpp`, `zulgurub_pile_dechets.cpp`. The loader calls their
  nine live `AddSC_*` functions after the nine AM1 ones; `boss_grilek`, `boss_hazzarah` and `boss_wushoolay` were never
  registered in the core (ScriptLoader had their `AddSC_*` commented out) and stay as comments in the loader: their
  code compiles into the DLL and registers nothing (Gri'lek, Hazza'rah and Wushoolay run EventAI both ways). The
  module registers 31 script names in all (34 `Name =` lines, 3 of them dead).

## The switch

- **loaded**: its C++ runs, as before;
- **unloaded** (`module unload mod-zulgurub` on a running server, or `mod-zulgurub.Enable = 0` for the next
  start): the names find no script, and the core gives the creatures their `ai_name`.

## Module off

With the module unloaded the map (309) has no instance script; the core gives it a `GenericInstanceData` (64 slots,
saved as written, no `SetData` side effects, no `OnCreatureCreate`/`OnCreatureDeath`, no `Create` or `Initialize`).
The instance, Arlokk, Hakkar, Jin'do, Mandokir, Mar'li, Renataki, Thekal and the Pile of Dirt are no longer the
core's: they go with the module, and none of those creatures has an `ai_name`, so they become plain melee creatures.
What the rows do not say is lost with the C++: Arlokk's gong state (slot 1 is never written back, so the gong stays
stopped after one Arlokk), Hakkar's power stacks, the Mudskunk lure (event 9104: Gahz'ranka is never fightable), the
creatures the moved AIs summon (Ohgan, the Shade of Jin'do, prowlers, spirits, tigers), the Pile of Dirt's Will of
Hakkar, the boss-done removals on spawn and the Edge of Madness force-start. The C++ stores `SetData(type)` in
`m_auiEncounter[n]` where n is not the type, so a save made with the module on loads shifted with it off, and the
other way round. The map's two doors are unaffected. Map 309 engine code that stays in the core, uncoupled (Hakkar's
spells 24320/24324/24693, their aura handling, the 24322/24323 exceptions, mounts in 309) is out of scope. The full
list is `docs/am2-zg-module-move-spec.md` ("What module off means for map 309") in the trt repo.

Made by trt's `scripts/am1_modules.py` (AM1); the AM2 move was by hand, from `docs/am2-zg-module-move-spec.md`.
