# Maleki the Pallid never leaves his spawn (st-maleki MA5, DrainRange)

Branch `fix/maleki-chase` off the Tortoise development line at aa4bd35af. Analysis: case 1 (run st-maleki__pc__w2__20261108-164620).

## Cause (confirmed on the Tortoise development line)

- `src/boss_maleki_the_pallid.cpp:145-151` (before the fix): while the victim is past 20 yd (NeedMoveCloser: HP < 60 %
  or mana < 50 %) or past 40 yd, or mana < 10 %, every `UpdateAI` called `MoveChase(pTarget)`.
- `src/game/Movement/MotionMaster.cpp:430-434`: for a creature, `MoveChase` first does
  `if (!m_owner->IsStopped()) m_owner->StopMoving();`, then mutates a new `ChaseMovementGenerator`.
- So each tick stopped the spline the tick before had started, at the spawn spot. The wire shows it: 90 pairs in the
  same ms, `move 10438 run to <One>` then `move 10438 stop at 4035.8 -3647.8`, about every 50 ms. `m5m moved=no d=0`.
- The rows world closes the range, so this is a C++ parity bug, not a lab check fault.

## Fix

`src/boss_maleki_the_pallid.cpp`:

- `IsChasing(pTarget)` (:79-89): true when the current movement generator is `CHASE_MOTION_TYPE` and its target is
  this victim. The same idiom as mod-naxxramas `naxxramas_zombie_chow.cpp:84-94` (Q-6, the chow's per-tick re-follow),
  hence the new `#include "TargetedMovementGenerator.h"`.
- `:163-164`: `MoveChase(pTarget)` only when `!IsChasing(pTarget)`. A new chase still starts when there is none (after
  `MoveIdle`, a fear, a root's end) or when the victim changed (Ice Tomb drops the iced player's threat, so the chase
  generator's `_lostTarget` holds it idle until a new chase). The chase range is not a parameter here (`MoveChase`
  is called with its default 0 offset), so there is no range to compare.

Unchanged: the 20 / 40 yd trigger ranges, the mana < 10 % chase, the NeedMoveCloser condition (HP < 60 % or
mana < 50 %), the Frostbolt, Ice Tomb and Drain Life / Drain Mana timers, `SetCombatMovement` and the `MoveIdle` branch.
Once inside the range the next tick takes the else branch (`SetCombatMovement(false)` expires the chase and goes idle,
`CreatureAI.cpp:425-428`), so he stops at 20 yd (40 yd) as the script intends.

## Other scripts with the same pattern

All 46 `MoveChase` calls under `modules/` were read. Only Maleki's is per tick. The others are one-shot: after a
flag flip (Ayamiss phase 2, Mandokir / AQ20 trash charge end, Onyxia landing), at a summon (Gandling, the
Scarlet-Citadel spirits in `boss_sc_attunement.cpp:165`, Westfall, EPL, Silithus), at an aggro or an event (Mr. Smite,
Emberseer, Heigan's dance end, Razorgore possess, Nefarian, Ragnaros, BRD arena), or already guarded
(`azshara.cpp:301`, only when the generator is IDLE). No other Stratholme script is affected.

## Build

`cl /c` of `boss_maleki_the_pallid.cpp`, the old and the new file, with the Release flags and include dirs of
`build-modline/modules/mod_mod_stratholme_objects.vcxproj` (sources pointed at this worktree), VS 18 x64:

- 0 errors. One warning, C4099 `CreatureCreatePos` class/struct in core `Creature.h:497`; the old file gives it too.
- `dumpbin /symbols`, UNDEF externals new vs old: one new import,
  `?GetCurrentMovementGeneratorType@MotionMaster@@QEBA?AW4MovementGeneratorType@@XZ`. It is in
  `build-modline/mangosd_modules.def` and exported by the current exes (tw-modline, tw-merge1181, bin-47653245;
  mod-naxxramas and mod-zone-azshara already import it). `ChaseMovementGenerator::GetTarget` is inline.
- **No exe swap.** A rebuilt mod-stratholme dll and a world restart are enough.

The whole module dll was not linked here (no build dir on this tree); 230 builds it with the branch.

## Rerun

st-maleki on the **C++** world (module on). Expected: MA5 DrainRange green, `ma5 close`, the wire shows one
`move 10438 run to` toward One and no same-ms `stop` pairs. The rows world stays green. The lab check's `m5m moved=yes`
premise is a separate lab check change, see the analysis.
