# mod-naxxramas (local only, not for the core)

Naxxramas's C++ lives here and nowhere else: its files
are gone from the core, with their lines in `src/scripts/CMakeLists.txt` and `ScriptLoader.cpp` (the whole folder
`src/scripts/dungeons/naxxramas/` left the core); the module registers every script under the names the world
database gives. `mod-event-naxxramas` (the Scourge Invasion world event) is a separate module and is not touched.

Taken from the core:

- `src/scripts/dungeons/naxxramas/naxxramas_crypt_guards.cpp`
- `src/scripts/dungeons/naxxramas/naxxramas_faerlina_rp.cpp`
- `src/scripts/dungeons/naxxramas/naxxramas_plague_cloud.cpp`
- `src/scripts/dungeons/naxxramas/naxxramas_shadow_fissure.cpp`
- `src/scripts/dungeons/naxxramas/naxxramas_spirits_slimes.cpp`
- `src/scripts/dungeons/naxxramas/naxxramas_zombie_chow.cpp`
- `src/scripts/dungeons/naxxramas/naxxramas_gargoyles_warriors.cpp`
- `src/scripts/dungeons/naxxramas/naxxramas_maggots.cpp`
- `src/scripts/dungeons/naxxramas/naxxramas_grobbulus.cpp`
- `src/scripts/dungeons/naxxramas/naxxramas_faerlina.cpp`
- `src/scripts/dungeons/naxxramas/naxxramas_omarion.cpp` (from `instance_naxxramas.cpp`)
- The second move, `git mv` into the namespace `mod_naxxramas` (the header too, as `mod-dire-maul`'s `dire_maul.h`: its class
  `instance_naxxramas` has members defined out of class in `instance_naxxramas.cpp` and `boss_kelthuzad.cpp`), 17
  files: `naxxramas.h`, `instance_naxxramas.cpp` (the instance, `at_naxxramas`, `spell_gargoyle_stoneform`,
  `spell_unrelenting_rider_shadow_bolt_volley`), `boss_anubrekhan.cpp`, `boss_faerlina.cpp` (her spell script),
  `boss_four_horsemen.cpp`, `boss_gluth.cpp`, `boss_gothik.cpp`, `boss_grobbulus.cpp` (his spell and aura scripts),
  `boss_heigan.cpp`, `boss_kelthuzad.cpp`, `boss_loatheb.cpp`, `boss_maexxna.cpp`, `boss_noth.cpp`,
  `boss_patchwerk.cpp`, `boss_razuvious.cpp`, `boss_sapphiron.cpp`, `boss_thaddius.cpp`. The loader calls their 16
  `AddSC_*` functions after the eleven of the first move; the module registers 66 script names in all.

## The switch

- **loaded**: its C++ runs, as before;
- **unloaded** (`module unload mod-naxxramas` on a running server, or `mod-naxxramas.Enable = 0` for the next
  start): the names find no script, and the core gives the creatures their `ai_name`.

## Module off

With the module unloaded the map (533) has no instance script; the core gives it a `GenericInstanceData` (64 slots,
saved as written, no `SetData` side effects, no `Update`, no `OnObjectCreate`). No boss has an `ai_name` of its own
(the Naxxramas rows give EventAI to Grobbulus and Faerlina only), and nothing waits for the instance to spawn it. What the
rows do not say is lost with the C++: every door past each wing's first boss (the Arachnid, Plague, Military and
Construct wings stop at their first boss, the wing-end portals never open), so Sapphiron and Kel'Thuzad are
unreachable (areatrigger 4156 has no teleport row); the Four Horsemen's death counter (four `SPECIAL` deaths never
reach `DONE`) and their chest; the Kel'Thuzad and Sapphiron gating; the instance's timers and dialogues; the creature
hooks (Anub'Rekhan's scarabs, the despawn timers, the Bile Sludge cap); and the 18 spell and aura scripts plus the
instance's two, less the ones rows now cover (next paragraph; re-checked 2026-10-24 against the Tortoise rows line, commit b08ce198). The Naxxramas rows write slots 1 and 10 and read 1 and 4, all
below 64, and the C++ writes the same values. A save made with the module on loads with it off, and the other way
round.

**The 18 spell and aura scripts, what rows cover (re-checked 2026-10-24 against the Tortoise rows line, commit b08ce198).** Since the
first write-up the Tortoise rows line has taken most of them as rows (`sql/database_updates/world/`, with the table
`aura_event_script` and the filter table `spell_target_condition`; the rows act only with the module off). Covered:
`spell_noth_curse_of_the_plaguebringer` (`spell_mod` 29213, `20261020140000`), `spell_sapphiron_life_drain`
(`spell_mod` 28542 with a cap of 9, `20261020140000`; only approximately, the C++ takes a random 7 to 10),
`spell_loatheb_corrupted_mind` (`20261020173000`; the rows reach players only, the C++ asked every unit hit),
`spell_gargoyle_stoneform` (`aura_event_script` 29153, `20261020180500`), `spell_kelthuzad_void_blast` (27812),
`spell_unrelenting_rider_shadow_bolt_volley` (27831), `spell_thaddius_positive_charge` (28062),
`spell_thaddius_negative_charge` (28085) and `spell_maexxna_web_spray` (29484) as `spell_target_condition` rows
(`20261020163015`), `spell_mutating_injection` (`aura_event_script` 28169, `20261020203000`) and
`spell_gluth_decimate` (the Decimate rows of `naxxramas_as_rows.sql`: `creature_ai_scripts` 1593212 and its
generic script 5330100, and the chows' 1636012).

Still lost with the module off, from the C++ at `modules/mod-naxxramas/src/`:

- `spell_heigan_mana_burn` (29310, `boss_heigan.cpp:514`): the C++ sets the spell's radius to 28 yd; no row names 29310,
  so Mana Burn keeps the radius `spell_template` gives it.
- `spell_sapphiron_ice_block` (28535, `boss_sapphiron.cpp:812`): the C++ sets the respawn time of the Ice Block object
  it summons to 30 s; no row says it.
- `spell_grobbulus_mutagen_explosion` (28206, `boss_grobbulus.cpp:69`): the C++ scales the damage by 1.5 when the
  spell was triggered by another (the Mutating Injection's removal) and divides it by 1.5 otherwise; the Mutating
  Injection rows cast 28206 but nothing scales it.
- `spell_faerlina_poison_bolt_volley` (28796, `boss_faerlina.cpp`): the target cap was held back on purpose (a cap above 1
  is not inert with the module on, `20261020140000` says so); no row.
- and the five of the next section.

**The class-D hits (lab check, re-checked 2026-10-24 against the Tortoise rows line, commit b08ce198).** All five scripts and the one hook
still have no rows. With the module off the script name stays on the spell (`script_name` in `spell_template`), finds
no script, and the core logs it; the spell then runs with its plain effects. Details, from the C++:

- *Thaddius's charges* (`spell_thaddius_positive_charge_aura`, `spell_thaddius_negative_charge_aura`; 28059 / 28084,
  bonus auras 29659 / 29660). The C++ counts, on each tick of a player's charge aura, the other living players with
  the same charge within 13 yd of the aura's caster, sets the stacks of the bonus aura to that count (adds it, or
  removes it at zero) and removes the bonus when the charge goes. Module off nothing counts and nothing removes:
  29659 / 29660 never get their stacks (the base `spell_mod` rows for them only set `Custom` flags). The charges
  themselves are put on the players by Thaddius's own AI (`boss_thaddius.cpp:855`, `:862`, with Polarity Shift 28089),
  which is also gone with the module: the rows in `naxxramas_as_rows.sql` carry his add phase only and
  leave phase 2 a plain fight (no Polarity Shift, Chain Lightning or Ball Lightning), so the practical loss is the
  whole polarity mechanic, not only the stacking.
- *The two pulls* (`spell_thaddius_magnetic_pull`, 28337, and `spell_maexxna_spider_web`, 28434). Both are effect 124
  (player pull). The C++ replaces the effect with a knock back: Thaddius's at horizontal speed misc/10 and a vertical
  speed that grows with the distance, Maexxna's at distance / 1.5 s horizontally and `12 + 0.5 * height difference`
  vertically. Module off the core's own `EffectPlayerPull` (`src/game/Spells/SpellEffects.cpp:5156`) runs: a knock
  back toward the caster, horizontal distance capped by the spell's base points, vertical speed misc/10. The player
  still lands at the caster, on a different arc. What it looks like in play (and whether the base points of either
  spell make the cap bite) is UNVERIFIED; the spell data is not in the repo as a readable file.
- *Grobbulus's cloud* (`spell_grobbulus_cloud_poison`, 28241, reads the cloud's own aura 28158). The C++ sets the
  radius of each tick to `2 + 18 * elapsed / total duration`, so the cloud grows from 2 to 20 yd. Module off the cloud
  is cast by its `creature_ai_scripts` row (1636302) and keeps the spell's fixed radius (radius index 10 by the
  survey; UNVERIFIED, the radius table is a DBC the repo does not hold). It does not grow.
- *Gothik's anchors* (the `pEffectDummyCreature` hook of the script `spell_anchor`, 27892, 27893, 27915, 27928, 27929,
  27931, 27935, 27936, 27937). Module off the trigger creature (16137) has no script and no AI of this module, the
  instance's `GetClosestAnchorForGoth` and `GetGothSummonPointCreatures` do not exist (the instance is a
  `GenericInstanceData`), and the dummy effect does nothing. The chain that the C++ starts when one of Gothik's
  unrelenting adds dies (a temporary trigger casts at the closest high anchor on that side, which casts at the closest
  high anchor on the other, which casts at a random low summon point, where Gothik's AI spawns a spectral trainee,
  death knight or rider with a horse) therefore never runs, and no spectral add arrives on the other side. The
  `spell_script_target` rows (27892, 27893, 27928, 27929, 27935, 27936 -> 16137) are inert on their own. Gothik's rows in
  `naxxramas_as_rows.sql` write his encounter slot, gates and zone pull only: nothing for the living side.

## Spell script `spell_void_zone_destination`

`spell_void_zone_destination` (Tortoise `boss_faerlina.cpp:40`, registered at `:61`, spell 28863) is registered in
`boss_faerlina.cpp`. It uses `SpellScript::OnSetTargetDestination` of core API minor 39 (the destination a little above
the target, as the core's own special case for 28863 does when no script is bound).

Split out of the core by script; the remaining files were moved by hand.

## Rebinding after the rows package

The rows package clears the script name of Thaddius, Stalagg and Feugen (15928, 15929, 15930) for a world without this module, so that EventAI runs there. The module's world SQL (`data/sql/world/2026_12_21_00_thaddius_script_names.sql`) gives the name back after the package (the installer applies module SQL after the world step); it only fills an empty `script_name`, so it is idempotent. Loaded: the module's script runs; module not selected: the rows run. The names of the other creatures the package clears stay cleared and run as rows.
