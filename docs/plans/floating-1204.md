# Spidey floats off the ground, perches and walls: research (Dec 4, beta3z)

Research only: no code changed, nothing built. Owner report (t172u): "some problem with Spidey floating off of
the ground, off of perches, and off of the wall unusually." Tip read: `31ffce4` on `feat/087-next`
(beta3z game code is `eed4bc0`; `31ffce4` only shares the blockedBy prefix).

## 1. Logs

The Drive connector lists **`Dev - SpidyVR` (`1u9SaL0KgE734pYvyMiDgXppe-kpfsaqw`) and `Dev3`
(`1mbsV8vQkAPf2R80pZolysPyB1MJXvmLA`) as `readable: false` and returns no children**. Searches for `game-vr`,
`summary.json` and `spidy-vr` after Nov 28 found nothing. **There are no logs newer than Nov 27 on the box and
none from any build after beta3q.** Nothing from beta3s to beta3z (the Unified handoff builds) has ever been
measured. The newest sessions on the box are beta3q `a4bc15c`: `game-vr-20261127-175614` (70 s),
`-175936` (729 s, 12 min), and the 184 s beta3m session `20261126-100519`.

So the evidence below is **code review plus the pre-unified logs used as a proxy**. Those logs measure exactly the
quantity the unified path now keeps instead of discarding. The root cause is a strong, mechanical hypothesis, not a
confirmed measurement on a beta3z log.

## 2. Root cause (high confidence on the mechanism, unconfirmed on a beta3z log)

**Unified handoff dropped the POSITION LOCK on every anim -> SpidyVR switch.** The tracking space stays displaced
from the actor's feet for the whole SpidyVR stint.

- Before (beta3r and earlier, and still with `unified_handoff=0`): `src/game_xr.cpp:11623-11630` calls
  `rig.lockToFeet(...)` -> `hybrid_handoff::lockedOrigin` (`include/spidy/hybrid_handoff.hpp:193-198`):
  `origin = feet - yaw.rotate({head.x, 0, head.z})`. The rig floor sits **exactly at the actor's feet** (Y = feet.y,
  head floor-point over the feet). The shown eyes are carried by a view ease. The Nov 11 approved point-jump rule
  is "lock the feet at the switch" (`docs/OWNERSHIP.md:29`).
- Now (beta3s, `ace33a7`): `game_xr.cpp:11619-11622` (`if (values.unifiedHandoff && ...) rig.adoptEyes(worldEyes, worldYaw,
  frame.head)`) -> `game_tracking.cpp:323-334` -> `hybrid_handoff::adoptEyesOrigin` (`hybrid_handoff.hpp:174-188`):
  `origin = worldEyes - standOff - headDrop - runViewOffset - yaw.rotate(trackedHead)`. This puts the tracked eyes on
  the animation's shown eyes, **including the headset's physical height (Y)**. The `lockToFeet` branch is skipped
  (`else if`), so the lock, `positionLockCheckNs` (`:11630`) and the ease are never run. Same on the T->G side at `:11740`
  (`rig.adoptEyes` in the second G->T block).
- Nothing ever re-locks. Per frame the rig only follows the actor's travel (`game_tracking.cpp:485-487`
  `rig_.origin += travel`, Y included), so the offset is kept for the whole stint. `adoptFeet`/`lockToFeet` run only
  at `:11625`, `:12396` (animated-moves yield exit) and the rested/adopt snap (`game_tracking.cpp:471-516`).
- `game_tracking.cpp:1005-1105`: the collider is never moved ("This shifts the tracking space, never the
  collider"). So eyes, hands, webs, wrists and the drawn SpidyVR body all sit at `actor + offset`.
  The ground, a perch's top and the wall are the collider's. The plan itself warned about this:
  `docs/plans/handoff-rework.md:402` "snapping feet to the headset can bury or float the actor"; the old comment at
  `hybrid_handoff.hpp:~214` says the adopt-eyes placement "baked 0.7 m median, up to 2 m, into the VR stint".

### Why it reads as "floating off ground / perch / wall"

Which stints start on or against a surface (so the displacement is visible against it):

| VR-owned stint | Starts where | Source |
| --- | --- | --- |
| **point jump** (ground, perch, wall) | the actor is still on the ground, held on it up to 400 ms (`pointJumpHold`) | `docs/OWNERSHIP.md:29` |
| **wall run / Spidy wall / wall jump** | on the wall for seconds | `hybrid_owner.hpp:21-25` |
| punch / combat | ground | `view ease` logs, kind `punch` |
| web fired from ground or perch | ground or perch | `hybrid_owner.hpp:~382` |
| handstand, jump-timer | ground / short air | logs |

For all of them the drawn body, eyes and hands are displaced from the surface the actor stands on by the amounts
below. On landing the game's own body (at the actor) takes over after the T->G hold, so the offset is also seen as a
jump at touchdown (`unified_handoff.hpp:34` `holdMaxSeconds .2`, `game_xr.cpp:14288-14301`).

### Magnitude (proxy: pre-unified logs, 486 G->T view eases + 8,094 position-lock lines, Nov 12-27, 19 sessions)

`diag` lines `<kind> view ease: start offset A m level, height H m` log `shownEyes(anim) - trackedEyes(after lock)`. That is
exactly the offset `adoptEyes` now keeps (level = across the ground, height = vertical).

- **Level offset** (`anim-view offset discarded`): median 0.23-0.31 m per session, p90 0.44-0.61 m, max 1-1.7 m in the
  recent sessions (a 3-8 m tail is teleports and cutscenes). 76 of 8,094 over 1 m.
- **Vertical offset H is negative in 486 of 486 samples (never above +0.15 m)**: the animation eyes are below where the
  headset puts them over the feet. Median -0.26 m (punch), -0.27 (jump handoff), -0.28 (point jump), -0.32 (wall run),
  -0.48 (grip cancel), -0.72 (swing), -1.14 (handstand); p10 -0.65 to -0.87 for point jump / punch / wall run /
  flip-break. 94 of 140 jump handoffs, 82 of 133 point jumps and 24 of 30 wall runs are below -0.15 m.
- Stints are a large share of play: beta3q `175936` (12 min): 62 G->T switches (22 point jumps, 11 punches, 9 flip
  breaks, 7 jump timers, 5 grip cancels, 3 swings, 3 webs, 2 wall runs); 61 VR stints, median 1.1 s, p90 4.9 s, longest 110 s,
  **46% of the session in VR stints**; the 184 s session: 43%.
- So with unified the rig floor sits roughly 0.25-0.9 m *under* the actor's feet and about 0.3 m (up to 1 m+) to the
  side, for about half of the playtime. Which way that looks (body sunk, hovering, or off a ledge) depends on the
  state: on a wall the vertical offset rotates into the wall's normal through `surfaceTurn_` /
  `placed.origin = feet + surfaceShift_ + surfaceTurn_.rotate(placed.origin - feet + ...)` (`game_tracking.cpp:921`),
  and the stand-off logic then reacts to the displaced head (`:870-895`). On a perch or the ground the body and hands
  are beside or under the collider's surface. **I could not determine the on-screen sign from code alone**; see
  section 6.

### The instrumentation can't see it (why beta3s-z "passed")

- `game_xr.cpp:14226-14244`: for anim->vr, `refP` is `motion.headPose.position` and then `bodyP` is set to the same
  `motion.headPose.position` (domain vr). **The G->T handoff residual is 0.000 m / 0.0 deg by construction**, so every
  `handoff residual: anim->vr ... pass` line is vacuous for position and heading. The real gap is invisible.
- `positionLockCheckNs` (the "1 s into VR" residual) is only armed in the non-unified branch (`:11630`).
  The `position lock: residual X m at VR->anim` line **is** still written on every VR->anim edge (`:12266-12277`,
  gated on `hybridOn && enterAnim`), and in unified mode it now contains the whole stint offset. That is the number to
  read in the next log: pre-unified it was 0.00-0.48 m (player steps); with this bug it should be about the offset above.

## 3. Bisect (by reasoning; no builds)

| Build | Commit | Effect on this |
| --- | --- | --- |
| beta3s | `ace33a7` Unified handoff | **Introduces it**: `adoptEyes` replaces `lockToFeet` at G->T (`:11619`), bypasses the eye ease / view glide, `positionLockCheckNs` never armed. Revision 29 turned it on once. |
| beta3t | `aacd6c8` | Draws the SpidyVR body on the headset while the anim body is off it (`unifiedKeepBody`, `:12520-12531`; skips `resyncAfterYield` `:12366`). Hides the mismatch from the body but not from the world. |
| beta3u | `0748f12` | Residual redefined; the metric becomes vacuous for G->T (above). Hold lasts through N..N+5. |
| beta3x | `712188e` | `landHandBack = false` under unified (`:11330-11333`): no predicted landing; the hand-back is at touchdown only, so the displaced SpidyVR body is drawn to the ground. T->G hold ends at 200 ms (`vrToAnimHoldDone`), then the view moves to the anim head: the whole stint offset appears as one jump at touchdown. |
| beta3y/z | ASW, polish | Not involved. `99add2c` (view_step) only affects the 1 m anchor-jump bookkeeping, no placement. |

Not the cause (read, ruled out):
- **Rope pull** (`55c2618`, `cdd42eb`): `swing.cpp:1982-1991` applies it only with `!body_.grounded` and a web attached, and
  `swing_line.hpp:268` only `!in.grounded`. The pull is along the rope's first segment (down-ish), 6 m/s^2 cap at the
  default, eased 80 ms (`:278`). It cannot lift him off the ground or a perch. Minor gap: `swing.cpp:1982` lacks a
  `!wall_.on` check, so a hanging line while a wall is held still pulls (downward along the rope); low risk, worth the
  same one-line guard but not the reported symptom.
- **Body follows view** (`73ec6d1`): `body_follow.hpp` has no position output, yaw of the drawn body only.
- **Smooth view handoff cap** (`1787c0a`): bypassed under unified (`bypassClassic`), and eyes only.
- **Level head lock**, **head seat**: not changed since beta3p; not read for this.

## 4. Proposed fixes

All new behavior gets its own toggle, ON by default, OFF equal to beta3z, `movementDefaultsRevision` 31
(currently 30: `vr_settings.hpp:1629`). These change play feel, so **ask the owner first** (rule: ask before play-feel
changes; owner sign-off t141u). I recommend F0 + F1.

- **F0 - measure it (log only, rides `view_jump_log`, no play change).** At each unified switch, then once a second and at
  VR->anim, log `rig origin - actor feet` (level, and vertical), the state (ground / perch / wall / air), and the owner
  state. Add a real G->T residual: tracked head vs the anim headbone (not `motion.headPose` against itself,
  `:14226-14244`). This turns the unconfirmed sign and size into numbers on the first beta3z-or-later log.
- **F1 - restore the feet lock under unified, with the view kept 1:1 on the swap frame (`unified_feet_lock`, ON, revision 31;
  OFF == beta3z).** In the unified G->T branch (`:11619`): `rig.lockToFeet(...)` (the same call as `:11625`), then
  `rig.beginViewEase(worldEyes, frame.head, ...)` (`game_tracking.cpp:343-352`) so the shown eyes are exactly where they
  were at frame N (no snap), and the offset decays under a speed cap (the existing `handoff_glide_cm_s` 200 and the split
  vertical fade `head_height_fade_ms` 275, `view_ease.hpp:81-110`). After the ease, rig floor = actor feet exactly,
  as in beta3r. Eyes, hands, webs and body move together, so he is never drawn off the surface for longer than the ease.
  Do the same at `:11740`. Play impact: after a switch the view travels the 0.25-0.9 m over 250-450 ms at <= 2 m/s,
  instead of staying 1:1 forever with the body offset. The yaw is never written. Risk: the owner removed these glides for
  "head drift" (t75u); keep them short and capped, and do not hold the eyes on the headset after the ease.
- **F2 - narrower variant if F1 feels like the old glides:** lock to feet and ease only where a surface is under him
  (`point-jump`, `wallrun`, `punch`, `handstand`, web from ground or perch, i.e. `swingState.grounded` or wall/perch at the
  switch), keep today's 1:1 adopt for pure air entries (swing, jump-timer, flip-break, grip-cancel), and in air bleed the
  offset toward the lock at <= 0.3 m/s so it is zero by touchdown. Same toggle (two sub-modes). Less change in the air,
  where there is no surface to float off, but more states to test.
- **F3 - guard `swing.cpp:1982` with `!wall_.on`** (own toggle or fold into `swing_rope_physics`; OFF == beta3z). Tiny.
- **F4 - fix the vacuous residual** (part of F0) and arm `positionLockCheckNs` under unified, so a regression is visible.

Tests to add: a pure test for the new ease (offset at frame N equals shown-eyes minus locked eyes, decays to exactly zero,
speed cap respected, vertical and level split) next to `unified_handoff_tests`; `defaults_off` for the new toggle;
a regression check that with it OFF the origin is bit-identical to `adoptEyesOrigin`.

## 5. Which builds to blame, in one line

beta3s introduced it (`ace33a7`), beta3t/u hid it from the logs (`aacd6c8`, `0748f12`), beta3x made the touchdown the only
hand-back (`712188e`). beta3r and earlier, and `unified_handoff=0` in beta3z, do not have it. The quickest owner test:
**set Unified handoff OFF in the launcher and play the same wall, perch and point jump.** If the floating is gone, this
is it. (Off in beta3z plays like beta3r except that a web already out no longer predicts a landing.)

## 6. Could not confirm

- No beta3s-beta3z session log exists on the box or in Drive. Nothing is measured on the Unified builds. The sizes above
  come from the pre-unified logs of the same quantity. The first beta3z log should show `position lock: residual X m at VR->anim`
  well above 0.5 m if this is right.
- The on-screen sign. From code: the rig floor goes **below** the collider (H always negative), which reads as sunk or
  crouched on flat ground and as displaced off a perch edge or a wall's face; on walls the offset is rotated into the surface
  normal. "Floating" may be the owner's word for the body hanging off the surface, or for the animation body appearing at
  touchdown away from the SpidyVR body. Ask him: which state (point jump, wall run, landing on a perch), how far, and
  whether it is his drawn body, his hands, or the view.
- Whether `native_body`'s planted-feet path (`pose.floor`, `standing`) adds or hides part of the vertical offset on the ground.
  Not read in depth (`src/native_body.cpp:561-604`).
- Head seat / level head lock vertical contributions: not examined.
