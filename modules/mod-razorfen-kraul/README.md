# mod-razorfen-kraul (local only, not for the core)

Razorfen Kraul's C++ lives here and nowhere else (a later step moved the last core files in):
its files are gone from the core, with their lines in `src/scripts/CMakeLists.txt` and
`ScriptLoader.cpp`; the module registers their scripts under the names the world database gives.

Taken from the core:

- `src/scripts/dungeons/razorfen_kraul/instance_razorfen_kraul.cpp`
- `src/scripts/dungeons/razorfen_kraul/razorfen_kraul.cpp`
- `src/scripts/dungeons/razorfen_kraul/razorfen_kraul.h`

The second move moved the last core files, so the map has no built C++ outside the module:

- `src/scripts/dungeons/razorfen_kraul/razorfen_kraul_quests.cpp` (Willix the Importer's escort and the Snufflenose gopher; registered)

The module registers 4 names.

## Module off

Lost with the C++ are Willix's escort (quest 1144, which can never be completed) and the Snufflenose gopher (it stands still, so the tubers stay locked and quest 1221 cannot be done).

**The gopher's command spell (re-checked 2026-10-24).** The rows took most
of it into rows (`sql/d6/razorfen_kraul_quests_as_rows.sql`, generator `a42_razorfen_kraul_quests.py`): the gopher's
`creature_ai_events` 478102 / 478103 on Snufflenose Command 8283 give the emote, the search for the nearest hidden,
covered, visible Blueleaf Tuber within 60 yd and the walk back to its owner, and the arrival uncovers the tuber for
3 minutes. The "stands still" above holds for a world without those rows only. What the rows do not say: the
`pEffectDummyCreature` hook of `npc_snufflenose_gopher` (`razorfen_kraul_quests.cpp:294`) answers the command only if the
player has the gopher targeted, and otherwise sends a bad-target pet cast failure (`:309`) and does nothing; module off
the rules run whoever the caster targets and no failure message comes (what the client then shows is UNVERIFIED).
The 3 s and 5 s holds around a dig are not kept either (the generator's notes).

## The switch

- **loaded**: its C++ runs, as before;
- **unloaded** (`module unload mod-razorfen-kraul` on a running server, or `mod-razorfen-kraul.Enable = 0` for the next
  start): the names find no script, and the core gives the creatures their `ai_name`.

Split out of the core by script.
