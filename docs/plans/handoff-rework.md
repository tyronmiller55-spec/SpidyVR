# Unified NA ↔ SpidyVR handoff (phase 1 report, Nov 28)

Status: **implemented in 0.8.7-na-beta3s**, body-attach fix in **beta3t**, polish in **beta3u** (the owner,
t69u: the view was infinitely smoother, the body was severely disconnected).
Feature commit `ace33a7` (Unified handoff, settings revision **29**, on by default;
off equals beta3r); body-attach `aacd6c8`. Work branch `feat/087-next`.
The Phase 1 measurements below still describe beta3r.

Build under review when the report was written: **0.8.7-na-beta3r** (`8d09dce`),
settings revision **28**, `smooth_view_handoff=1` in the Nov 28 session.

The owner's ask (t67u): the switch between Native Animation and SpidyVR is
still jarring; the many settings are not fixing it; the transition must be
smooth and within a few frames; it must stay 1:1 with the current headset
position, direction and velocity; the incoming body must already be in those
positions before the handoff, then momentum steps into the next frame, then
control is released to the player. One singular solution, not more knobs.

## 1. Finding

The current system does the opposite of that ask. Ownership flips first, then
several independent view layers try to hide the gap between the shown eyes and
the incoming body: a landing snap, a place, a glide, an eye blend, a head-seat
reseat, and (since beta3q/r) a comfort cap and a decaying offset.

In the Nov 28 beta3r session (~50 minutes, Oculus 1.210, ASW off, Drive Dev3,
`/workspace/logs-asw/game-vr-20261128-115838-console.log`) those layers were
all on, including Smooth view handoff. The first frame of an owner switch is
usually capped to 2 cm / 1°, but the body is still metres away, so the rest
of the handoff is a visible slide, a later snap, or an uncapped yaw spike.
The cap does not apply to "anchor jumps" (swings, zips, SpidyVR's air), which
are most of the log.

**The singular fix is to pre-pose the incoming body to the headset's position,
heading and velocity, then swap authority in one frame, inject momentum on the
next frame, and release within a few frames.** Stop hiding a mismatch after
the fact.

## 2. How the switch works today

Two owners share one actor (`hybrid_owner.hpp`):

- **animation** (Native Animation): the game's body and camera-on-head / level
  head lock.
- **SpidyVR** (traversal): the tracking rig, swing / zip / wall / air mover.

`hybrid_owner` decides *when* to switch (a jump timer, a web, a wall run, a
land, a predicted landing, a punch, a grip cancel, a flip break, a handstand,
a sidestep, a zip). `game_xr.cpp` then runs *how* the eyes and body catch up.
That "how" is not one function. It is a stack:

1. **Owner flip** (`hybrid_owner`, causes `EnterAnim::*`: land, point-jump,
   web, zip, jump-timer, predicted-landing, punch, grip-cancel, swing,
   wallrun, flip-break, handstand, sidestep).
2. **Position lock / adopt eyes** (`hybrid_handoff::lockedOrigin`,
   `adoptEyesOrigin`): place the tracking origin over the actor's feet, or
   adopt the last shown eyes. The feet are often not under the headset (see
   head-gap numbers below). Comment in `hybrid_handoff.hpp`: the old
   head-bone adopt baked 0.7 m median, up to 2 m, into the VR stint; the lock
   was meant to fix that. The gap remains.
3. **Eye blend** (`hybrid_handoff` blend windows, `view_ease.hpp`,
   TAKEOVER VIEW EASE, ONE HANDOFF BLEND, AIR VIEW EASE, LANDING BLEND,
   HANDOFF GLIDE SPEED / LONGEST, HANDOFF EASE CURVE, HANDOFF ANGLE TIME,
   HANDOFF HEAD LEADS / HEAD FIRST).
4. **LANDING VIEW SNAP** (`hybrid_handoff::landingSnap`, beta3 H1): if on, a
   landing or zip puts the view within `landing_view_snap_cm` (15 cm) at once
   and glides only the last 15 cm over `landing_view_snap_ms` (120 ms). This
   **replaces** the glide/place plan for that landing. It still runs when
   Smooth view handoff is on (`src/game_xr.cpp` around the landing-head probe).
5. **HANDOFF PLACE** (only if snap is off): gaps farther than
   `handoff_place_cm` (125 cm) place the far part at once.
6. **Head-seat pull / glide** (`head_seat.hpp`): reseats the view on the neck.
   In beta3r a reseat is not a cap window, so a large reseat can reach the
   eyes.
7. **Smooth view handoff** (`view_step.hpp`, beta3q/r): measure the step the
   head did not make; decay one offset (critically damped spring, 300 ms,
   ≤150 cm/s, seeded with the old source's velocity); while a *real* handoff
   is under way (`capWindowBits`: owner switch, source change, landing snap,
   place, blend, blend-end, latch, guard, or the first 0.6 s after a switch)
   cap non-head motion to 2 cm and 1° per frame. A real teleport (>3 m or
   90°) is let through. **Anchor jumps, head-seat reseats, swings, zips and
   SpidyVR's air are not capped** (beta3r, `1787c0a`): leftover offset is
   dropped so the cap cannot hold the head off the body.
8. **Body follows view / Level keeps him with you** (`body_follow.hpp`,
   `level_head_lock.hpp`): turn the *drawn body* toward the view on the
   ground. They do not pre-pose a switch and they do not move the view.

The headset heading stays the only yaw authority: these paths must not write
view yaw (`AGENTS.md`, `HANDOFF_NA.md`). HANDOFF PLACE and LANDING VIEW SNAP
claim to move position only, with the angle still blending.

### Paths (both directions)

| Path | Direction | Trigger (owner) | View path today |
| --- | --- | --- | --- |
| Jump timer / air takeover / fall | anim → VR | `jump_handoff_ms`, `fall_handoff_ms` | Takeover view ease + one blend + smooth cap |
| Point jump | anim → VR | point jump fire | Same, often a large head gap |
| Web / swing / zip start | anim → VR | web or zip | Same; zip also hits landing snap when coming back |
| Wall run / wall crawl | both | wall-run enter/leave | Same; wall-run blend is a separate timer |
| Grip cancel / flip break | VR → anim or anim → VR | cancel / break | Same |
| Land / predicted landing | VR → anim | touchdown, or `air_landing_release` 0.2 s early (`EnterAnim::predicted`, still marked unverified) | Landing view snap + landing blend + smooth cap |
| Punch / kick / combat | often anim → VR mid-combo | punch owner | Large residual gaps after "settle" (see logs) |
| Handstand / sidestep | both | those moves | Few events; some uncapped yaw |
| Showtime / cutscene / menu / monitor | special | `showtimeMachine`, `flatScreen` | `view_step` is skipped; not a traversal handoff |
| Crime Run | same owners | same `hybrid_owner` | Same stack; no separate handoff. Headset Crime Run play is still thin. |

`air_landing_release` is the closest existing "give the body to the incoming
owner before the event." It hands the *animation* the body 0.2 s before
touchdown. It does **not** pre-pose that body to the headset. The comment in
`landing_blend.hpp` still says this relies on the game keeping velocity, and
is unverified.

## 3. Evidence (Nov 28 beta3r, and Nov 27 beta3q)

Session: `game-vr-20261128-115838`, folder `…-player-torso-8d09dce`, Pacific
time, ~50 minutes, median 72 fps, clean quit. Settings at start included
`smooth_view_handoff=1`, `view_jump_log=1`, `landing_view_snap=1` (15 cm /
120 ms), `takeover_view_ease=1`, `handoff_one_blend=1`, `handoff_place_cm=125`,
`handoff_head_leads=1`, `head_seat_pull=1`, `air_landing_blend=1`,
`air_landing_release=1`, `body_follows_view=1`, `level_head_lock=1`. Several
timing rows were already shorter than code defaults (`jump_handoff_ms=150`
then later `0`, `air_view_ease_ms=100`, `landing_blend_ms=125`,
`handoff_glide_cm_s=200`, `fall_handoff_ms=50`).

View-jump log (threshold 2 cm or 1° of motion the head did not make):

| What | Count / value |
| --- | --- |
| Per-frame jump lines | 11,262 (plus 1,645 one-second summaries) |
| Comfort cap held the frame | 4,269 |
| Landing view snap events (log line) | 257 (202 land, 55 zip) |
| Handoff head-gap accounts | 927 |
| Handoff glide accounts | 835 |

Causes of those 11,262 frames: **7,586 anchor jump**, 2,812 handoff blend,
461 owner switch, 229 unknown, 93 landing view snap (as the named cause),
60 view source change, 21 head-seat reseat. Owner at the jump: 8,279
SpidyVR, 2,983 animation.

**Owner-switch frame (n=461):** the cap works here. Shown motion is at most
2 cm and 1° (median 2 cm / 1°). Measured motion on that same frame can be
larger (for example 0.17 m / 27° measured, 2 cm / 1° shown). This is not
the same as a 1:1 switch: the mismatch was hidden for one frame, not
removed.

**Within 100 ms of a switch (n=3,176):** median shown is 2 cm / 1° because
the cap is on, but 126 frames still show more than 5 cm, 110 more than
15 cm, and 118 more than 1°. The 124 *uncapped* frames in that window are
the ugly ones: shown yaw p90 151°, max 179°. Those are teleports over the
3 m / 90° pass-through, or anchor jumps that beta3r explicitly does not
cap. By switch kind, medians look fine and the tails do not: punch max
1.21 m / 151°, web max 1.15 m / 170°, grip-cancel max 3.71 m / 177°,
handstand max 1.13 m / 179°, land max 1.02 m / 94°.

**Landing view snap still fires under Smooth view handoff.** 257 times the
plan snapped almost the whole gap at once and glided only the last 15 cm
over 120 ms. Distance from the head: median 0.70 m, p90 2.21 m, max 4.48 m.
Snapped at once: median 0.55 m, p90 2.06 m, max 4.33 m (a land at ~4.48 m
from the head, 4.33 m placed in one frame). The cap then tries to hide that
step: on the 93 frames named "landing view snap," shown median is 2 cm, but
outliers still show 0.83 m (measured 2.41 m). A 4 m snap that the cap
spreads at 2 cm/frame is still a long, visible slide, not a few-frame
1:1 switch.

**Handoff head gap (view vs drawn head through the handoff):** 927 events,
both directions (467 anim→VR, 460 VR→anim). Worst gap in the window: median
**1.18 m**, p90 2.42 m, max 6.12 m; 535 over 1 m, 258 over 2 m. After the
account "settled": median **0.18 m**, p90 **1.90 m**, max 5.57 m; 491 still
over 15 cm, 344 over 30 cm. Time spent over settled+5 cm: median 0.32 s, p90
0.62 s. Punch is the worst settler (median settled 0.86 m, n=135). Land
median worst 0.99 m, median settled 0.21 m (n=321). Point-jump median worst
1.22 m. This is the body not being where the headset is when control
changes, and often still not being there after the blend.

**Anchor jumps (n=7,586), by design not a handoff in beta3r:** shown median
0.54 m, p90 0.86 m, p99 1.36 m, max 22 m. 6,564 of these are while SpidyVR
owns the body (swings, zips, air). The player still sees them as jumps.
Smooth view handoff was changed in beta3r *not* to cap these, after the
beta3q regression that held the head off the body mid-swing.

The Nov 27 beta3q session (`game-vr-20261127-175936`, ~12 min) is the same
shape: 1,051 jump frames, 29 snaps (median 0.96 m at once, max 5.81 m),
owner-switch frames capped to 2 cm / 1°.

ASW is not in these logs (see `docs/plans/asw-off-link-1128.md`). It is a
separate Link smoothness finding, not a handoff cause.

## 4. Why the settings feel like they do nothing

They often *do* apply, live, and then another layer undoes or hides the
change.

- **LANDING VIEW SNAP on** replaces HANDOFF PLACE, HANDOFF GLIDE SPEED and
  HANDOFF GLIDE LONGEST on landings and zips. Changing those sliders while
  snap is on does not change the landing plan.
- **Smooth view handoff** then caps (or, for anchor jumps, refuses to cap)
  whatever snap, place, blend or reseat just did. Changing LANDING BLEND or
  AIR VIEW EASE changes the blend clock, but the cap still meters 2 cm / 1°
  per frame, so the *felt* motion is the cap, not the slider.
- **Ini-only tunables** for the cap (`smooth_view_handoff_ms`,
  `_speed_cm_s`, `smooth_view_cap_mm`, `smooth_view_cap_cdeg`) are not on
  the Handoff tab. The Nov 27 regression note already recorded this: the
  owner changed Camera / Handoff / Head-seat rows 142 times; they applied;
  he never changed `smooth_view_handoff` itself.
- **Body follows view** turns the drawn body on the ground. It does not
  close a landing or takeover gap.
- **JUMP TO SPIDYVR / AIR TAKEOVER** only choose *when* VR takes the air,
  not how the view meets the body.
- Competing clocks (100–450 ms glides, 120 ms snap remainder, 300 ms
  spring, 0.6 s cap window, 165 ms head-seat glide, 275 ms height fade)
  mean no one slider is "the handoff."

## 5. Settings that touch the switch

Defaults below are **code defaults** in revision 28 (`vr_settings.hpp`). The
Nov 28 session's live values are noted when they differ. "Takes effect"
means: does a change of this row change what the player sees on a switch,
given the other defaults (snap on, smooth on).

### When to switch (keep; not the how)

| Setting | Default | Where | What it does | Takes effect? |
| --- | --- | --- | --- | --- |
| `jump_handoff_ms` (JUMP TO SPIDYVR) | 250 ms (session 150, later 0) | NA · Movement / Handoff timing; `hybrid_owner.hpp` | How long a mid-air animation waits before SpidyVR takes the air; 0 stays to the landing | Yes, for *when* |
| `fall_handoff_ms` (AIR TAKEOVER) | 150 ms (session 50) | same | A plain fall hands to SpidyVR this soon | Yes, for *when* |
| `air_landing_blend` | on | `landing_blend.hpp` | Time-to-impact from a downward ray | Yes, as a probe |
| `air_landing_release` | on (unverified) | `landing_blend.hpp`, `EnterAnim::predicted` | Hands the animation the body 0.2 s before touchdown | Partially: early owner flip, not a headset pre-pose |

### How the view moves (the competing stack)

| Setting | Default | Where | What it does | Takes effect? |
| --- | --- | --- | --- | --- |
| `landing_view_snap` + `_cm` + `_ms` | on, 15 cm, 120 ms | NA · Handoff; `hybrid_handoff::landingSnap`, `game_xr.cpp` | Places all but 15 cm of a landing/zip gap at once | **Yes, and it overrides glide/place** |
| `handoff_place_cm` | 125 cm | NA · Handoff | Place the far part of a landing/zip at once | **Only if snap is off** |
| `handoff_glide_cm_s` / `handoff_glide_max_ms` | 350 cm/s, 450 ms (session speed 200) | NA · Handoff | Stretch a glide so peak speed stays under the cap | **Only if snap is off**; then the smooth cap still meters the result |
| `handoff_ease_curve` | 1 (slow start) | NA · Handoff | Shape of a takeover glide | Under the cap |
| `landing_blend_ms` | 200 (session 125) | NA · Handoff | Landing view glide length (0 = air view ease) | Under snap (shortened to 120 ms) and the cap |
| `air_view_ease_ms` | 200 (session 100) | NA · Handoff / Camera | Takeover / jump view ease length | Yes as a clock; felt motion is still the cap |
| `takeover_view_ease` | on | NA · Handoff | Every takeover gets the air-view ease, not only jumps | Yes, starts a blend |
| `handoff_one_blend` | on | NA · Handoff | One blend length for a switch | Yes, clock only |
| `handoff_angle_ms` | 200 | NA · Handoff | How long anim pitch/roll fade; headset still leads yaw | Yes for residual pitch/roll |
| `handoff_head_leads` | on | NA · Handoff | Head turns stay 1:1 during a blend | Yes, yaw rule |
| `handoff_head_first` | on | NA · Handoff | Avoid a frame of body without the neck | Yes, first-frame body |
| `head_height_fade_ms` | 275 | NA · Handoff | Height change on takeover | Yes, adds a vertical ease |
| `view_relatch_fix` | on | NA · Handoff | Fresh latch after a landing/takeover | Yes, can add a latch step |
| `head_seat_pull` + `_cm` + `_cm_s` | on, 5 cm, 50 cm/s | Head-seat | Pull the view back to the neck | Yes; reseats are not cap-window in beta3r |
| `head_seat_glide_ms` | 165 | Head-seat | How long a reseat slide takes | Yes |
| `smooth_view_handoff` | on | NA · Handoff | Spring offset + comfort cap | **Yes, but it only hides; it does not pre-pose** |
| `smooth_view_handoff_ms` / `_speed_cm_s` / `smooth_view_cap_mm` / `_cdeg` | 300, 150, 20, 100 | **ini only** | Spring settle, max speed, cap 2 cm / 1° | Yes if the ini is edited; not on the tab |

### Body / facing (not the switch itself)

| Setting | Default | Where | What it does | Takes effect? |
| --- | --- | --- | --- | --- |
| `body_follows_view` + soft/hard deg + ms | on, 60° / 400 ms / 100° | NA · Core; `body_follow.hpp` | Turn him to face the view on the ground | Yes, on the ground; not a handoff close |
| `body_follow_fights` | off | ini / row | Same during fights | Off in the session |
| `level_head_lock` | on | NA · Core; `level_head_lock.hpp` | In HEAD LEVEL, view turns only with you; body is turned back under it | Yes, on the ground |
| `landing_body_to_view` + ease + rear turn + hold | on, 300 ms, on, on | Movement / landing body | After a land, ease the body toward the view | Yes, after the land, too late for the first frames |
| `headset_first` | on | Camera | Headset heading is the yaw authority | Must stay on |

`view_jump_log` (on, logging only) is the existing discontinuity telemetry.
It does not change play.

## 6. Root causes

1. **Ownership flips before the incoming body matches the headset.** The
   median worst head gap at a handoff is 1.18 m. Punch often "settles" still
   0.86 m off. There is no pre-pose-to-headset step.
2. **The view, not the body, is asked to close the gap.** Snap, place, glide,
   blend, reseat and the comfort cap are all view-side. A 4 m landing snap
   plus a 2 cm/frame cap is a long slide, not a few-frame 1:1 switch.
3. **Several view layers fight.** Snap overrides place and glide. The cap
   overrides the felt speed of every blend. Head-seat can reseat outside the
   cap window. Beta3r then exempts anchor jumps from the cap, so mid-air
   placement steps (median 0.54 m shown) reach the eyes.
4. **Velocity is not carried as a first-class handoff state.** The smoother
   seeds its offset with the old *view* velocity. The game body's velocity
   (`docs/REFERENCE.md`, jump/fall state +`0x3f8`, native pre-query
   movement `0x1fbe360`, velocity lease in `VALIDATION.md`) is not the thing
   being matched at the switch. `air_landing_release` still calls this
   unverified.
5. **One-frame lag is built in.** Landing snap is applied a few milliseconds
   into the blend ("14 ms in" in the glide lines), after the owner has
   already changed. The first capped frame hides a gap that was already
   opened.
6. **Settings cannot express "be 1:1."** They express "hide this many
   centimetres over this many milliseconds." That is why more knobs have not
   ended the jump.

## 7. One unified handoff

Name (player-facing, proposed): **UNIFIED HANDOFF**. Code: `unified_handoff`.
One path, both directions, every `EnterAnim` / takeover kind including Crime
Run (same owners). Showtime, cutscenes and the monitor stay as they are
(`view_step` already skips `flatScreen` and `showtimeMachine`).

### Sequence (target: a few frames at 72–90 Hz)

**Frame N − k (prepare, still under the outgoing owner).** As soon as a
switch is decided (and, for a predicted landing, as soon as the time-to-impact
probe is due), pose the *incoming* body to the current headset world
position, heading and velocity. The player still looks 1:1 through the
outgoing owner. No view yaw is written. The shown eyes do not move except
with the headset.

How to pose, without inventing addresses:

- SpidyVR as the incoming owner: place the tracking rig with the existing
  `hybrid_handoff::lockedOrigin` / `adoptEyesOrigin` math so the tracked
  head already sits on the current shown eyes, and set the mover's velocity
  to the outgoing velocity (SpidyVR already owns flight velocity). Feet come
  from the live body matrix already used in `game_xr.cpp`.
- Native Animation as the incoming owner: use only already-validated native
  body and movement paths (`native_body`, the movement bridge, the velocity
  lease in `docs/REFERENCE.md` / `docs/VALIDATION.md`). If a required write
  is not in those documents, stop and add a measured validation; do not
  invent an offset. The drawn body may be pre-turned with the existing
  body-follow / landing-body helpers so the mesh already faces the headset
  heading. The actor must not be teleported through collision; if the pose
  cannot be made safe in time, delay the owner flip (keep the outgoing owner)
  rather than snap the view.

**Frame N (authority swap).** One owner, one frame. No eye blend, no snap,
no place, no spring offset, no cap. The shown pose is already the headset
pose. Log the residual (pos / heading / speed) on this frame; the pass bar
is in the test plan.

**Frame N + 1 (momentum).** Apply the carried velocity to the incoming
owner's mover or to the lease-backed displacement the game already uses. Do
not wait for a 300 ms spring to "feel" like speed.

**Frames N + 2 … N + few (release).** Player control is live. Drop any
temporary prepare latch. No leftover view offset.

Headset heading remains the only direction authority. Never write view yaw.

### What this is not

Not a longer blend. Not a tighter comfort cap. Not another slider on the
Handoff tab. Not Body follows view. The beta3q/r smoother can stay in the
tree for `unified_handoff=0` (previous behaviour).

## 8. Migration (revision 29)

- New toggle **UNIFIED HANDOFF** (`unified_handoff`), **ON by default**,
  settings revision **29**. **OFF plays like beta3r** (the full current
  stack: snap, place, glides, smooth cap, head-seat, landing blend-in, as
  now).
- When ON, the view-hiding stack is bypassed on owner switches: landing
  view snap, handoff place, takeover view ease / one blend / air view ease
  as a *switch* glide, handoff glide speed/longest/ease curve, landing
  blend ms, handoff angle time, view relatch on the switch, and the smooth
  view spring/cap on the switch. Those rows stay in the menu for the OFF
  path and can be grouped as "Classic handoff (when Unified is off)."
- Keep, still active when ON: **when** to switch (`jump_handoff_ms`,
  `fall_handoff_ms`, web/wall/punch/grip rules), `handoff_head_leads` /
  `headset_first` (yaw rule), `handoff_head_first` if it is still needed to
  avoid a bodiless neck frame, body-follow and level-head-lock as ground
  facing, head-seat as a *steady* neck hold (not as a switch reseat),
  `view_jump_log`, Showtime.
- `air_landing_release` becomes the prepare window for a landing under
  Unified (pre-pose, then flip), or is folded into the one path. OFF of
  Unified keeps today's unverified early hand-back.
- No play-feel change when the new switch is off. Ask before shipping a
  CURRENT. The already-approved ASW advice line may ship in the same or a
  later build; it is not part of this handoff.

## 9. Test plan

Telemetry (extend the existing `view_jump_log`, do not add a second log
language):

- On every owner switch, record one `handoff residual:` line: direction,
  kind, prepare frames, position error (m), heading error (deg), speed
  error (m/s), shown view step (m / deg) on frames N−1, N, N+1, N+2, N+5,
  and whether Unified was on.
- Session summary: count of switches, how many missed the pass bar, worst
  residual, worst shown step, by kind.

Pass bar (proposed, for the ON path): on frames N through N+5, shown motion
the head did not make stays under **2 cm and 1°**, and the body residual at
frame N is under **5 cm and 5°**, speed error under **0.5 m/s**, except a
true teleport (cutscene, load, >3 m) which is logged and excluded.

Headset checklist (same kinds as section 2): jump-timer and stay-to-landing,
point jump, web and swing start/release, zip, wall run and crawl, land and
predicted landing, punch and kick, grip cancel, flip break, handstand,
sidestep, menu / load / showtime, and a Crime Run pass if he plays it.
Also: Unified off equals beta3r; toggled mid-session applies at the next
switch; no view-yaw writes; ASW still off on Link 1.210 for the test.

Code tests: extend `tests/view_step_tests.cpp` and add a pure
`unified_handoff` helper test (prepare, swap, momentum, residual) without
Windows, in the same style as `hybrid_handoff` / `view_step`.

## 10. Risks

- **Pre-posing the animation body** needs a verified write. The movement
  hook in `REFERENCE.md` "does not directly write the actor transform." If
  no validated path can place the game body on the headset without a
  collision teleport, delay the flip rather than invent an address.
- **Collision and floors:** snapping feet to the headset can bury or float
  the actor. Prepare must ray against the same ground/wall probes already
  used (`landing_blend` ray tag 8, existing clearance).
- **Punch / combat** currently leaves a large settled gap. Pre-pose may
  fight a native attack clip. May need to wait for a safe animation tick,
  still without moving the view.
- **Anchor jumps mid-VR** are not owner switches. Unified does not cap
  them. If they still read as jumps after the switch itself is fixed, that
  is a separate rig-placement bug; do not reopen the beta3q comfort-cap
  regression to hide them.
- Two threads and the head lock (already noted in `handoff-blend-1127.md`).
- Crime Run and cutscenes must not pick up a traversal pre-pose.

## 11. Next

Wait for the owner's go. Then implement revision 29 as one feature commit
plus a docs commit, fork only, CI `publish=false`, no CURRENT, no IlyaMez,
no force push, no workflow edits. Tell him not to press the launcher's
Update button.
