# Never looking behind the body: study and design (Nov 27)

Owner, t158u: *"We tried putting limits on the head so that it doesn't ever rotate behind the body, but that broke
things. See if you can figure out a way to do that so that the player NEVER is looking behind the body. Be careful,
everything is tied together precariously. Study how everything is linked, then compose your answer."*

This is a read-only study. No code, commits, builds or settings were changed. The base is fork `feat/087-next`
c1976d8 (beta3p b426479 plus docs). Line numbers are `src/game_xr.cpp` at that head unless a file is named.
The sibling study on view snaps at handoffs and VR dropouts (`plans/handoff-blend-1127.md`) did not exist when this
was written. Nothing here duplicates it, and section 3.7 lists where the two meet.

Rules this design keeps:
- The headset heading is the only direction authority, and view yaw is never written.
- The air belongs to SpidyVR.
- No invented offsets: this design reads no new game memory. All the numbers below are tunables, and each is
  marked as reusing an existing constant or as a new proposal.

---

## 1. History: every attempt to limit the head against the body

The commit bodies are empty, so the evidence below comes from CHANGELOG.md (the line numbers are CHANGELOG's), the
code and the session analyses quoted in it.

| # | Attempt (commit, date) | What it did | What broke, and why | In the code now? Enabled? |
|---|---|---|---|---|
| 1 | **REAR SNAP TURN** in HYBRID (efec47a, Nov 12) and HYBRID v2 (c2230cb, Nov 13) | Pushing the left stick into its rear half snapped the **heading and the view** to the stick's direction past 100°. It re-armed under 80° or at neutral, settled for 60 ms, and v2 eased the snap over 200 ms (`rear_snap_turn_ms`). v2 also added a 30° head-steer cone and an anchored heading. | It turned the **view**, which the player didn't do. The hold time-out (5061b4a) rejoined the head bone and gave 118–158° swings, so v2 changed it to "timed out on his feet: the heading stays". With headset-first it was the main "imposed turn" the direction audit counted (about 880°/min, CHANGELOG 465). ec981d4 capped sidestep at 100° so a flick could not both snap and sidestep. | The code is still there (`hybrid_movement::Gate`, `rearSnapMs=200`). It only runs with **HEADSET FIRST off**. Headset first (default on) maps the stick from the view basis instead: "pushing the stick back ... runs you backward, the body turns round, the view stays" (CHANGELOG 467). |
| 2 | **THE 90-DEGREE RULE**, the "±90° view limit" (f081406, Nov 13; shipped in the build tested as 5c681de) | `view_yaw_lock::ViewLimit`: the view (shown + headset) was never more than 90° off the hero's facing. The excess came off the **published anchor yaw** each frame (`d = unwrap(shown+hmd-hero)`, `c = clamp(d,±L) - d`, yaw += c). It was unwrapped against the previous frame. | Session game-vr-20261113-145500 (5c681de, "a very hitchy time ... landings and perches"): the rule held the view on 12,354 frames, and **35 of its 80 windows had an excess of 180–270°**. "It unwrapped the raw gap and ran away" (CHANGELOG 540). Two causes: (a) it **clamped the player's own head**, so turning past 90° moved the world with you; (b) the hero's facing jumps at landings and perches (the view sat 55° off the head bone on median after landings, p90 126°), so the unwrapped gap crossed 180° and the clamp locked onto the wrong side. | **Removed from use.** The `ViewLimit` struct is still in `view_yaw_lock.hpp:638`, but `game_xr.cpp` never calls it. |
| 3 | **SHOULDER LIMIT** (c6a8279, Nov 13; replaced #2) | `camera_mode::ShoulderLimit`: the view stays within 90° of the animation's chest bone (or the hero's facing in SpidyVR's air). One clamp on the published yaw (`lock.limit`), unwrapped against the last shown gap, at most 180° of correction. | It still **wrote view yaw**. d508537 (Nov 14) added the VIEW GUARD, which takes back any view turn the player didn't make, so the two **fought**. In the b9b2196 session, saved inis that still had `shoulder_limit=1` showed **35% of 1-second windows imposing more than 1000°/s of view turn**, 1,027,780° in all, worst step 180°. Players felt this as "inverting" in combat (CHANGELOG 442). | Code present (`game_xr.cpp` ~13468). **Off by default** (d508537, `shoulderLimit=false`). It also stands down under HYBRID + headset first whatever the ini says (9114452; the `limitOn` gate ~13482). |
| 4 | **ANIM HEAD RIDE** (c6a8279) | In a game animation (a landing, a perch, standing) the view's yaw rode the head bone (`lock.ride`). | Same fight with the view guard: 46% thrash windows during a ride against 30% outside one. At a landing with the headset straight ahead, the view slewed from -143° to +143° in a few frames (CHANGELOG 442). | Present. **Off by default** (d508537) and stands down under headset first (9114452). The facing check and dodge re-face treat `headRide.active()` as "the view is his head". |
| 5 | **FACING CHECK, view fix** (2f867a8, Nov 12) | After a landing, point launch, jump handoff or anim re-entry, it put the **view** back onto where it was expected. | It wrote view yaw. With headset first it "put back 118 landings and 26 takeovers" that the player had not asked for. | Present. Under headset first it only measures: `off, kept (the view is yours)` (CHANGELOG 469). |
| 6 | **FACING CHECK, hero turn** (the landing turn; 2f867a8 and the polish pass) | The **body** is turned onto the view by the game's own walk-stick turn: `facingHeroPending`, then the `TurnInPlace` force, then `walk.right/forward`. There is no facing write. | It fixed the facing but the turn **spins him round** at the game's walk-turn pace, about 142°/s (0.78 s for 90°+). In b9b2196, 83 of 265 landings turned more than 90° (median 61°, p90 142°). The pace cannot be eased because no facing write exists (CHANGELOG 443). | Present and on. |
| 7 | **Calm rear landing kept** (2700850, Nov 14) | A calm landing with the view more than 120° behind left the body as it was, and the stick or turn-in-place brought him round later. | This **left you looking behind the body**, which is the owner's complaint. | Superseded by #8. The `rearTurns` gate is still in `facing_check.hpp`. |
| 8 | **LANDING REAR TURN** (4c2173b, Nov 15) | A calm landing with the view behind turns him round as well (`landingRearTurn=true`, `fs.rearTurns`). | Fine as an event, but it is one-shot (see the gaps below). | Present and on. |
| 9 | **LANDING BODY TO VIEW** (d591229 Nov 15, e26a10c Nov 16) | While the walk stick brings the hero round after a landing, the **drawn body** is turned about the head onto the view (`landing_body::Ease` → `native_body::setYieldTilt`). This is pose-only: no game write, and the camera stays. It eases out as he arrives. e26a10c raised `turn_push_pct` from 35 to 55 and holds until he really arrives. | No breakage recorded. It is only for landings, and it is cancelled in the VR domain, under the air spin, under the head ride and when the hero is missing. | Present and on (`landingBodyToView`, 500 ms, `landingBodyHoldTurn`). |
| 10 | **DODGE RE-FACE** and **SNAP BODY TURN** (Nov 15) | After a dodge or a realign tap, the hero is turned onto the view by the walk stick, fights included. The view is not written. | None recorded. | Present and on. |
| 11 | **Headset-first realign** (SNAP REALIGN c6a8279, headset first d508537) | A right-stick tap snaps the heading from where you look, zeroes the headset's turn on it, and brings the hero onto it (the snap hold, `hybridHeroTurn`). | It is player-initiated, so the view guard treats it as a discontinuity and doesn't count it as imposed. | Present and on. |
| 12 | **VIEW GUARD and direction audit** (fc65b2d, d508537, 9114452) | `direction_report::ViewGuard::correct` takes any imposed view turn back on `viewLock.yaw` and `hybridHeading.yaw` (~13610). | This is what made #3 and #4 thrash. Anything new that turns the view will be fought by it. | Present and on (headset first + hybrid lock). |
| 13 | **TURN-IN-PLACE**, unforced (319e734, Nov 12) | Standing with the stick idle, the walk stick turns him onto the lock's heading once the gap passes `turn_in_place_deg` (35). This is the only body-follows-head mechanism that ever ran continuously. | None recorded, but `tin.allowed` needs `viewLockSteer`, which is **STABLE movement + FULL head only** (~5033). | Present, but **dead in the default HYBRID mode**. Only its forced path runs there. |

### What actually leaves you looking behind today (beta3p, default HYBRID + headset first)
1. Every body turn in HYBRID is **event-driven**: landing, re-entry, dodge, realign, punch track, R-stick hold.
   Nothing turns the body when you simply look around, and the old continuous turn-in-place is STABLE-only (#13).
2. Every forced turn **gives up**. `TurnInPlace` drops a pending force after waiting about 2.5 s on a blocker (fight
   tail, dodge, zip, legs, airborne, stale, owner), and a `Heading` hold times out at `giveUpSeconds = 2.5` and is
   "kept". After that, nothing retries until you push the stick.
3. Some places have **no lever on the actor**: midair game animations, walls (`motion.onSurface`) and locked
   animations (`!yieldingPose`). The air facing sync proved the game does not turn its actor from the walk stick in
   SpidyVR's air (170 syncs, median 0°).
4. Baseline numbers (pre-beta3p logs on the box; beta3p logs were not available): the share of direction samples
   (all in the animation domain) with the view more than 90° off the hero was **21% (1119b), 22% (1119a) and 20%
   (1115)**. Episodes had a median of 0.3 s and a p90 of 1.1–1.6 s, with a long tail. The largest buckets were
   within 1.5 s of a `turn`, `land`, `dodge` or `jump`, followed by "no action for 1.5 s or more", which is the
   gave-up / look-around case.

**The one-line lesson:** every attempt that broke **moved the view** (#1–#5). Every attempt that held up **moved
the body**, either the actor through the game's own walk-stick turn (#6, #8, #10, #11) or the drawn pose only (#9).
The "never behind" goal has to be met by the body: a gap-driven, retrying, ground-paced follow, plus a drawn-body
catch where the game can't turn him.

---

## 2. Linkage map

### 2.1 The quantities
- **Headset yaw (`hmdNow`)**: the player's head since the latch. This is the authority.
- **View anchor yaw (`viewLock.yaw`, published `lock.yaw`)**: the rig's turn. It changes only from the R-stick,
  a realign tap, a recenter or handoff continuity, and the view guard's put-back. Under headset first, `sway = 0`,
  `ride = 0` and `limit = 0`, so the shown yaw is `lock.yaw`, and **the view `hsViewNow` = shown + hmd** (computed
  ~5146).
- **Heading (`hybridHeading.yaw`)**: equal to the lock under headset first (`viewOwn`). Holds
  (`turn/snap/facing`) mean "bring the hero onto it", and they give up after 2.5 s.
- **Game model facing (root/actor yaw, `heroYawNow` = `actorLookYaw(body[8..10])`)**: moved only by the game.
  We influence it only through the **walk stick** (`TurnInPlace` → `walk.right/forward` → `game_pad::fromControllers`
  ~10193 → game input). Its pace is the game's (~142°/s at the old push, faster since `turn_push_pct 55`).
- **SpidyVR physics body facing (VR domain)**: `body_ik` turns the drawn body with the headset past `yawDeadZone .6`
  rad at `yawSpeed 6` rad/s, drifting at `.5` (body_ik.hpp ~320). **In SpidyVR's air the body already follows the
  head.** `turnState` handles the actor turning under it.
- **Drawn-pose yaw in animation**: `native_body::setYieldTilt` (shared by ANIMATED AIR SPIN and LANDING BODY). The
  armsOnly chest overlay twists toward the player up to `overlayTorsoYawMax` ~80°.
- **level_head_lock (beta3p)**: LEVEL joins the lock when `levelHeadLock && LEVEL && HYBRID && headsetFirst`. The view
  is lock + headset with a level frame, and `game_fp::frameLevel` uses the lock yaw (SRWLOCK latch on the render
  side). In LEVEL the body-turn systems are the only thing that keeps him with you, which is why LEVEL "looked
  backwards" before beta3p.
- **Stick steering basis (`hybrid_steer::Basis`)**: the live view at rest, latched at the press, and moved while held
  only by your head and the R-stick. It **never reads the hero**, so turning the body cannot move the stick's meaning.
- **Hands and wrist anchors**: the hand map and arm IK use the **published lock yaw** (`noteUse 1/2`). The hands'
  level frame is `Quat::yaw(sceneYaw(level))` (~13902). The hero's facing doesn't enter.
- **Web aim** (`web_aim::ForearmAim`): from the controllers in the world. Turning the body moves the shoulders, not
  the aim.
- **Kick and punch aim**: `legStickActive` (~4741) owns the R-stick for legs and blocks turns. Punch track
  (~5968) forces the hero onto the enemy for 0.6 s (`punchTrackHold`), which has priority over every other forced
  turn, and snaps the view only with PUNCH VIEW SNAP (off).
- **Showtime**: the camera goes outside (~3029–3150). The view is then not the headset's, and the body is drawn per
  `showtime::Body`.
- **Recenter and snap turn**: a recenter starts the head reference afresh without moving the view (the heading takes
  the headset's old turn). A snap or realign is player-initiated, so it counts as a discontinuity to the guard.
- **Animation takeover / hybrid owner (`hybridOwner.domain` anim/vr)**: the handoff edges (~11916) drive the facing
  check events, `landingBody.begin` (~11957) and the stick basis re-take (`bigResync`).

### 2.2 Diagram
```mermaid
flowchart LR
  HMD[Headset yaw<br/>AUTHORITY] --> VIEW[hsViewNow = lock + hmd]
  RS[R-stick / realign tap / recenter] --> LOCK[viewLock.yaw = heading<br/>published lock]
  LOCK --> VIEW
  GUARD[VIEW GUARD<br/>puts back imposed turns] --> LOCK
  VIEW --> BASIS[Stick basis<br/>hybrid_steer]
  BASIS --> WALK[walk stick<br/>game_pad]
  VIEW --> FC[Facing check<br/>landing / re-entry / dodge]
  FC -->|facingHeroPending| TIP[TurnInPlace force<br/>~10033]
  HOLD[Heading holds<br/>hybridHeroTurn] --> TIP
  PUNCH[Punch track 0.6s] --> TIP
  TIP --> WALK
  WALK -->|game thread, game pace| HERO[Game actor facing<br/>root yaw]
  HERO --> FC
  HERO --> LB[Landing body ease<br/>setYieldTilt pose only]
  VIEW --> LB
  LB --> POSE[Drawn body<br/>native_body pose job]
  HERO --> POSE
  VRB[SpidyVR body_ik<br/>VR domain: follows HMD] --> POSE
  LOCK --> HANDS[Hand map / arm IK<br/>published lock]
  LOCK --> EYES[Eyes / game_fp frame / frameLevel]
  LVL[level_head_lock] --> EYES
  SR[Shoulder limit / head ride<br/>OFF, stand down] -.x.-> LOCK
  NEW[[BODY FOLLOWS VIEW<br/>proposed]] --> TIP
  NEW --> LB
  VIEW --> NEW
  HERO --> NEW
```
Note the shape: every arrow into LOCK is the player's input or the guard. The proposal adds arrows only into TIP
(the actor, through the walk stick) and into the pose. There is **no new arrow into LOCK or VIEW**, so there is no
loop through the guard.

### 2.3 Threads and per-frame order
**XR worker (`game_xr.cpp`, one pass per XR frame, the only writer of the lock seqlock):**
1. ~2991 fight tail (`fightLately`, 3 s). ~3029–3150 Showtime chord and machine.
2. ~4741 `legStickActive` (kicks and legs own the R-stick).
3. ~5033–5200 steering: `viewLockSteer` (STABLE+FULL), LEVEL's own turn (5062), **`hsViewNow`** (5146), stick
   basis press (5154), hybrid stick (5199).
4. ~5909–6100 punch track (5968 sets `facingHeroPending`), snap realign, `viewLock.turn`, `hybridHeading.update`
   (6041, `hybridHeroTurn`).
5. ~8937–9300 `game_pad::Walk` built (hybrid steering).
6. ~9804 `yieldingPose`, ~9933 `midairAnimation`, **~10033–10150 TURN-IN-PLACE**: forced yaw = punch > hybrid hold
   (→ `hsViewNow`) > facing-check pending. It writes `walk.right/forward`.
7. ~10193 `game_pad::fromControllers`: the pad goes to the game.
8. ~11916 handoff edges, ~11957 `landingBody.begin`, ~12038 facing-check events.
9. ~13004 air spin `setYieldTilt`, ~13032 landing body `setYieldTilt`.
10. ~13200 `followLevelLock` → `game_fp::levelHeadLock`. ~13300–13390 facing check sample and dodge re-face. These set
    `facingHeroPending`, which is **consumed by step 6 on the next frame** (one frame late, by design).
11. ~13466–13495 head ride and shoulder limit (stand down).
12. ~13560–13625 direction report, `publish(lock)`, **view guard**.
13. ~13658 `view yaw:` log, ~13698 eyes `animated_view::relative`, ~13902 hands level frame.

**Render thread:** `stereo_probe.cpp` resolveScene → `game_fp::frame`/`frameLevel` reads `view_yaw_lock::live()`
(seqlock; one step per frameIndex, QPC clock since beta3p) → `camera_motion::stabilize` → parentSmooth.

**Game thread:** it reads the virtual pad and turns the actor at its own pace. It runs pose jobs (`native_body`:
`body_ik` with `yieldTilt`, the arm overlay, `heroChestYaw`) and publishes punch-track events. The actor's turn
shows up in `body[8..10]` on a later XR frame. **Every body lever therefore has at least one game tick of latency and
a pace we don't control.**

---

## 3. Design: the body follows the head

### 3.1 Principle
Measure `gap = wrap(hsViewNow - heroYawNow)` each frame. Close it **only** by turning the body:
- on the ground in a yielding animation, through the game's walk-stick turn (the existing `TurnInPlace` force path);
- where the game won't turn him, by drawing the body round (the pose-only path LANDING BODY already proves);
- in SpidyVR's domain, by nothing new: `body_ik` already follows the headset, and the air is SpidyVR's.

Never touch `viewLock.yaw`, `hybridHeading.yaw`, `lock.limit`, `lock.ride` or the sway.

### 3.2 The mechanism: `body_follow::Follow` (new pure header `include/spidy/body_follow.hpp`)
**Inputs each frame:** dt, gap, `steerable` (the same as `tin.forceAllowed`'s ground gates), `blocker`
(a `view_yaw_lock::Block`), `stickDriving`, `otherForced` (a facing check, hold, punch or dodge re-face is pending or
turning), `domainVr`, `showtime`, `airSpin`.

**Zones (all tunables):**
- **Soft zone:** |gap| above `softDeg` held for `softDwell`. Proposal: 60° for 0.4 s, so glancing round doesn't swing
  him and looking over a shoulder does. 60° sits between SpidyVR's own body dead zone (0.6 rad, about 34°) and the
  hard line.
- **Hard catch:** |gap| above **100°**, at once. Re-arm under **80°**. This reuses the rear snap's tested 100/80
  hysteresis, which was also the sidestep's cap.
- **Arrive:** under **12°**, reusing `Heading::arriveAngle` and `landing_body::skipAngle`.
- **Side keeping:** once a turn starts, keep its sign until the gap is under 90° the other way, as `landing_body`
  does across ±180°. This is the guard against the 90-degree rule's runaway: the wrong-side unwrap must never pick a
  270° turn.

**Outputs:**
- `force` + `forceYaw = hsViewNow`, retargeted every frame (`TurnInPlace` already retargets a turn under way), and
  only when `!otherForced`, so it has the lowest priority.
- `catchYaw`: the drawn-body offset for 3.3 (Option B).
- A log reason.

**No give-up.** When blocked, it **waits** and re-arms when the blocker clears, unlike the 2.5 s drops in #2 of the
gap list. It logs `body follow: waiting (blocked by <block>) gap N` once a second.

**Wiring (game_xr.cpp, TURN-IN-PLACE block ~10033):** evaluate after the existing forced sources. If no force is set
and `follow.force`, set `tin.force = true` and `tin.forceYaw = hsViewNow`. Reuse `tin.forceAllowed` and
`tin.forceBlock` as they are (stick, fight, dodge, zip, legs, airborne, stale, owner), so every gate that protects the
existing turns protects this one. `hsViewNow` is already valid at that point (step 3).

**Stick:** when the left stick drives, the follow stands down, because the stick already runs him along the view
(the basis). This is the existing `Block::stick` hand-off ("hero turn handed to the left stick").

### 3.3 The pose catch for when the game can't turn him (Option B, part of the recommendation)
Generalise `landing_body::Ease` into a `body_follow::Catch` that runs whenever |gap| is past the hard line **and**
the actor turn is blocked or still in progress: a locked animation (`!yieldingPose`), a midair game animation, a
fight move, a dodge, or the first frames of a walk-stick turn.
- It draws the body round about the head by `catchYaw = sign * (|gap| - 90°)`, eased in over 0.25 s (the head ride's
  old entry ease), so the drawn torso **never sits more than 90° off the view**, hence "never behind". As the actor
  comes round, the offset shrinks with the gap and eases out.
- Path: `native_body::setYieldTilt`, as at ~13032. The camera doesn't move, the hands stay on the controllers, and
  nothing is written to the game.
- **Priority:** the air spin owns `setYieldTilt` when it runs (as today). LANDING BODY keeps its landing window; the
  catch takes over only when LANDING BODY isn't active, so one writer per frame. Better still, implement both in one
  `Ease` and remove the second writer.

### 3.4 Animations
- **Locked animations:** the actor turn is **queued** (it waits, then fires when `yieldingPose` returns, which is the
  handoff to a yielding state). A walk-stick turn during a locked animation does nothing or, worse, could cancel a
  game move. Meanwhile the pose catch (3.3) keeps the drawn torso inside 90°.
- **Rotate the root or only the SpidyVR body?** Both, by domain:
  - in a yielding animation on the ground, **the root** (actor) via the walk stick, because only that makes the
    game's own animations, the run direction and the attacks face the right way;
  - in a locked animation or a midair animation, **the drawn pose only** (the catch);
  - in the VR domain, **nothing new** (`body_ik` already follows).
- **Fights:** `fightBlocks` holds turns off during the 3 s fight tail. Keep that for the soft zone. For the hard
  catch, allow the actor turn once no punch track, dodge or legs are active (the same exception the landing turn and
  dodge re-face already have), and always allow the pose catch. Offer this as a sub-choice (risk R3).

### 3.5 Air, ground, walls, handoffs
- **SpidyVR's air / swing (VR domain):** no change. `body_ik`'s head follow already keeps the body with you. The
  follow and the catch are disabled when `hybridOwner.domain == vr`.
- **Game midair animations (anim domain, airborne):** the actor can't be turned, so the follow queues and the pose
  catch runs. At touchdown the landing facing check runs first, then the follow takes over if that turn drops.
- **Walls (`motion.onSurface`):** the wall sets his facing and the crawl stick owns the walk axes. The follow queues
  and the pose catch is **off** on walls, because a wall-crawl body twisted off the wall would look broken. Off the
  wall, it resumes.
- **Handoffs (vr→anim landing, zip, perch):** the follow stands down while `facingHeroPending`, a forced
  `TurnInPlace`, a `Heading` hold or `landingBody.active()` is live, so the existing landing machinery keeps its
  window and its logs. If any of them drops or gives up, the follow is what keeps trying. **This is the fix for
  "looking backwards after moves".**
- **Showtime:** off while the camera is out, because the view is not the headset's.
- **Recenter and snap turn:** these need no special case. A realign already brings him onto the heading (the gap goes
  to about 0), and a recenter doesn't move the view, so the gap is unchanged and continuous.

### 3.6 How it avoids each earlier failure
| Earlier failure | Cause | How this design avoids it |
|---|---|---|
| 90-degree rule runaway (180–270° excess) | It clamped the view and unwrapped through ±180° against a jumping hero facing | No view clamp. The gap is wrapped each frame, and side keeping with hysteresis only picks the turn direction. A wrong pick costs a longer body turn, never a view swing. |
| Shoulder limit / head ride thrash with the view guard (35% windows over 1000°/s, "inverting") | Two writers on the view | No view write, so the guard sees zero imposed turn. The test plan checks that `imposed view turn` doesn't rise. |
| Rear snap / hold time-out swings (118–158°) | The heading and view were moved to the body or stick | The heading and view are untouched, and the basis never reads the hero. |
| Facing-check view put-back (118 landings) | It wrote the view | Same as above. |
| Landing spin round (142°/s) | The game's pace on a large gap | The soft zone keeps gaps small, so big forced turns are rarer. The pose catch shows the torso with you while the actor comes round. The pace itself still can't be eased (no facing write). |
| 2700850 "kept" leaving you behind | The body turn was skipped | It never skips: it waits and retries. The pose catch covers the wait. |
| Forced turns giving up after 2.5 s | One-shot design | Continuous, gap-driven re-arm. |
| Air facing sync did nothing | The game doesn't turn the actor in SpidyVR air | It doesn't try. The air is SpidyVR's, and `body_ik` already follows. |
| A feedback loop through the heading (the old `following`) | The heading followed the hero | Under headset first `viewOwn` holds the heading still, and the follow only reads the hero. |

### 3.7 Where it meets the handoff-blend study
That study changes how the **view** blends at landings and VR dropouts. This design reads the view (`hsViewNow`) and
never writes it, so the two can't fight. One shared assumption is that `hsViewNow` stays continuous across a blend.
If that pass introduces a view blend, the follow should read the **blended** view (the one the eyes show). One
shared risk: a VR dropout (the headset lost) must freeze the follow (`validTrackedPose` false means `hsViewNow` NAN,
which already stops the forced turn). Test that together.

### 3.8 Options
- **A. Ground follow only** (3.2): small, uses only the proven walk-stick lever. It doesn't help locked or midair
  animations or fights.
- **B. A + pose catch** (3.2 + 3.3), **recommended**: the drawn body is never more than 90° off the view anywhere in
  the animation domain, and the actor catches up when the game lets it.
- **C. A + B + hard-catch actor turn in fights**: closer to "never", with risk R3.
- **D. Re-enable the unforced TURN-IN-PLACE in HYBRID** (`viewLockSteer` gate): the smallest code change, but it
  takes STABLE's heading semantics and a 35° angle that would swing him on every glance, and it has no hard
  catch. Not recommended.
- **Rejected:** any view clamp (a ViewLimit or ShoulderLimit revival), any view-yaw write, any facing write (none
  exists, and an offset would be invented).

### 3.9 Risks
- **R1:** a walk-stick turn on the ground can **step** him (a small run) rather than turn in place. This is mitigated
  by the existing `turn_push_pct` push and `pushTilt`, and it is the same lever the landing turn uses today. Watch
  the `turn in place` logs for `WRONG WAY` and for swept against startGap.
- **R2:** the pose catch twists the drawn torso against the game's animation. Arms and feet could look wrong in a
  mirror or in Showtime (the catch is off there). The hands stay on the controllers via `setYieldTilt`'s hand quat,
  as in LANDING BODY.
- **R3:** an actor turn during the fight tail might redirect the game's next attack or combo. Keep it out of the
  soft zone. The hard catch in fights is a separate sub-toggle, or the pose catch only.
- **R4:** one `setYieldTilt` writer with three users (air spin, landing body, catch). This needs a single owner per
  frame, or the pose pops.
- **R5:** one-frame-late events plus game-tick latency. The soft dwell must be longer than this or it will fire twice.
  The 0.4 s dwell is.
- **R6:** a turn can retarget every frame as the head moves, chasing a moving view. `TurnInPlace` retargets already,
  and the dwell and hysteresis prevent hunting.

### 3.10 Toggle plan
- **Values:** in `include/spidy/vr_settings.hpp`, add `bool bodyFollowsView = true;` (ini `body_follows_view`,
  catalog in `src/vr_settings.cpp`). Optionally add `bool bodyFollowCatch = true;` (`body_follow_catch`, the pose
  catch) and `bool bodyFollowFights = false;` (Option C, off until the owner signs off).
- **Gate:** `values.bodyFollowsView && hybrid && values.headsetFirst && hybridLock && domain == anim && !showtime`.
  This applies in both FULL and LEVEL (it is what LEVEL's cohesion lacked).
- **Migration:** `movementDefaultsRevision` 27 → **28**, setting `bodyFollowsView = true` (and the catch) for files
  below 28, as revision 27 did for `levelHeadLock`.
- **OFF:** beta3p behaviour exactly (no evaluation, no logs except an `off` line).
- **Launcher row:** Camera page, "He turns with you". Wording is for the owner to approve.
- Per t141u, **none of this is built without the owner's sign-off.**

### 3.11 Test plan
**Unit (`tests/body_follow_tests.cpp`, CMake entry, pure):**
- soft dwell;
- hard at 100° and re-arm at 80°;
- arrival at 12°;
- side kept through ±180°;
- waits with no give-up, then fires when unblocked;
- yields to the stick and to `otherForced`;
- off in the VR domain, in Showtime and when off;
- the catch never leaves the torso past 90° and eases out;
- one `setYieldTilt` owner;
- the output never carries a view or heading term (the struct has none).

**Diag:**
- `body follow: start (soft|hard) gap N hero N view N`;
- `body follow: arrived N ms` / `waiting (blocked by X) N ms`;
- `body follow: catch drew the body N deg (why)`;
- a 10 s summary.
- Extend `direction audit:` with `view more than 90 deg off the hero: N% of frames, longest N ms`.

**Log acceptance:** compare against the pre-beta3p baseline (20–22% of animation-domain samples past 90°, p90
episode 1.1–1.6 s) and against beta3p logs once they exist. Target: **drawn body past 90° about 0%**, and actor past
90° only while a turn is under way. `imposed view turn` and `view guard: put back` must not rise.

**Headset session checklist:**
- look over each shoulder while standing;
- turn fully round slowly, then quickly;
- land with the view behind, both calm and in a fight;
- dodge;
- a punch with auto-target;
- kicks and legs;
- a wall crawl and leaving it;
- a perch after a zip;
- a game midair animation;
- a point jump and a grip-cancel handoff;
- a recenter, a snap tap, a smooth R-turn;
- Showtime in and out;
- FULL and LEVEL;
- a headset dropout mid-turn;
- the toggle off to confirm beta3p behaviour.

### 3.12 Recommendation
Do **Option B**: `body_follow::Follow` (ground actor follow through the existing `TurnInPlace` force, lowest
priority, never gives up) plus `body_follow::Catch` (the pose-only torso catch through `setYieldTilt`, merged with
LANDING BODY as one writer). Both go behind `body_follows_view` (ON, revision 28, OFF = beta3p). Keep fights to the
pose catch until the owner tries Option C. Don't revive any view limit. Every earlier breakage came from writing the
view, and the view guard will fight anything that does.

**Files to change when signed off:**
- `include/spidy/body_follow.hpp` (new);
- `tests/body_follow_tests.cpp` + `CMakeLists.txt`;
- `src/game_xr.cpp`:
  - TURN-IN-PLACE block ~10033: the force source;
  - the landing body block ~13020–13050: the merged pose writer;
  - the direction audit ~13560;
- `include/spidy/landing_body.hpp` (shared `Ease`);
- `include/spidy/vr_settings.hpp`, `src/vr_settings.cpp`: the values, the catalog and the revision 28 migration;
- the launcher Camera row;
- docs: NA_BETA3, CHANGELOG, HANDOFF_NA.
