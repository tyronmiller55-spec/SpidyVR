# HEAD = LEVEL: keeping the body with the view, plus a kicks status audit (Nov 26, read-only)

Written Thu Nov 26, 2026, about 12:30–1:15 PM PST. This was read-only. Nothing was committed, pushed, built or changed.
Code: `/workspace/SpidyVR` on feat/087-next at 7a68938 (beta3o). Repo rule: no feature, setting or behavior without
the owner's sign-off (AGENTS.md, HANDOFF_NA.md §2). **Everything below is a proposal. Each option is a feel change
and needs the owner's OK first.**

Owner, t151u: OFF removes all the choppiness but loses the animation. LEVEL "felt like something that should be
default, felt great". But with LEVEL, dodges don't roll and "the body and the head had no cohesion, so you'd
frequently be looking backwards after moves". He wants it locked better while staying fairly level.

---------------------------------------------------------------------------------------------------------------------
## Part 1: what LEVEL does today

### 1.1 How LEVEL's view is built
- **Setting:** `animated_head` = 0 OFF, 1 LEVEL, 2 FULL. It is `vr_settings.hpp:397` (default 2) and the in-game row
  `vr_settings.cpp:1630`. It maps to `animated_moves::HeadFollow` (`animated_moves.hpp:107-115`).
- **Anchor:** while the animation owns the body (`yieldAnim`), the XR thread sets `eyes.anchored = followFull ? 2 : 4`
  (`game_xr.cpp:13202`). LEVEL and the midair softlock both use **anchored 4**.
- **Render thread:** `stereo_probe.cpp:754` `resolveScene` calls `game_fp::frameLevel()` for anchored 4
  (`frame()` for 2). Then `camera_motion::stabilize` and `headset_smoothing::Filter::update` run, and the eyes are
  put on that head (`native_eyes::resolvedOnHead`).
- **`game_fp::frameLevel` (`game_fp.cpp:2041-2081`) is the heart of it:**
  - The **position** is the head bone's, live, at the game's step rate.
  - The **axes** are a level frame: no pitch and no roll. **Its yaw is latched once and then frozen.**
  - It latches only when `cutCount` changes. Nothing else turns it.
- **What bumps `cutCount`:**
  1. `followHero(true)`, the start of each animation yield (`game_fp.cpp:1715-1722`).
  2. `relatchHeadFrame()`, called only on softlock edges, which never happen in HYBRID (`game_xr.cpp:12205-12213`).
  3. In `heroHead()` (`game_fp.cpp:1913-1923`): a new source skeleton, or **the head moving more than 1 m between two
     samples**.
- **At a latch:** the yaw is the head bone's forward, flattened. If the head points steeply up or down (forward
  within about 17° of vertical), it uses the crown instead, which the code comments as "ahead looking down, **behind
  looking up**" (`game_fp.cpp:2056-2062`).
- **What the player sees:** shown yaw = the latched yaw + the headset's turn since the head reference
  (`animHeadRef`) + `animHeadTurn` (LEVEL's own right-stick turn, `game_xr.cpp:5868-5883`).
  - The hands use the same frame: `handView.levelWorld = Quat::yaw(sceneYaw(level))` (`game_xr.cpp:13884-13887`).
  - Steering also reads `frameLevel` (`game_xr.cpp:5060`, `:11365`), so the stick matches the view.

### 1.2 Why you end up looking backwards (root cause)
**1. LEVEL is cut off from the machinery that keeps FULL coherent.**
- With HEADSET FIRST on (the default, `vr_settings.hpp:708`; CHANGELOG items 3-5 of the polish pass), FULL never lets
  animation turn the view. Instead the **hero is turned back onto your view** after moves:
  - landing hero turn to `hsViewNow`
  - the facing check
  - the stick basis taking the view again after a jump, landing, dodge or handoff
  - the view guard
- All of that hangs off the view yaw lock / HYBRID heading. **LEVEL is explicitly excluded** from it:
  - `lockWanted` needs `followFull || followSoftlock` (`game_xr.cpp:13216-13224`). So in HYBRID with LEVEL,
    `viewLockActive` stays false.
  - `fullLockGate` is FULL only (`:13277`).
  - The HYBRID heading and head-lock steering skip `levelHead` (`:5073`, `:5080`).
  - HEADSET FIRST's stick basis skips LEVEL (`:5124-5128`).
- **Result:** in LEVEL nothing turns the hero back toward where you look. A dodge, roll, turn-around, landing on the
  game's stored facing, or a combat move turns him, and the frozen frame does not follow. You end up facing his
  back or his side, with your stick and hands in the old frame. **This is the "no cohesion".**

**2. The latch itself can land facing backwards or pop mid-move.**
- **The crown rule:** if a latch happens while the head bone looks steeply up (a backflip, a wall run up, a dodge
  flip), the frozen yaw is **behind** him.
- **The 1 m cut rule:** this fires at speed. At 46–51 game steps a second, more than 1 m per step is about 46–51 m/s.
  Dives and swings get there (the Nov 19 log shows vy −32 m/s on its own, plus horizontal speed). In HYBRID, LEVEL
  also runs in the air (no softlock, `game_xr.cpp:12135`). So a fast dive or swing can re-latch the yaw to wherever
  the head bone faces at that instant. That is a sudden yaw pop, and possibly a backwards one if the head is pitched
  then.
- **Every new yield re-latches** to the head bone's facing at that moment. In a landing animation that is often the
  game's old stored facing, not yours (the same problem HYBRID's landing hold fixes for FULL).

**3. A thread-safety bug in the latch.**
- `frameLevel()` runs on the render thread (`stereo_probe.cpp:757`, twice a frame) and on the XR thread
  (`game_xr.cpp:5060`, `:11365`, `:13713`).
- `levelAxes`, `levelSet`, `levelCut` and `prevPos` are plain globals (`game_fp.cpp:1672-1680`) shared by both threads.
  They can latch at different moments, or tear.
- The 1 m test also measures the distance between whichever two calls came last, from either thread.
- Eyes and hands can therefore disagree after a latch.

**"Dodges don't roll"** is by design: anchored 4 is level, so no pitch or roll from the bone ever reaches the view.

### 1.3 Why LEVEL is smooth and FULL is choppy (it matters for the options)
- **Images arrive at game rate:** a new eye image comes only when the game steps. Beta1 had 47 new and 24 reused
  per second; beta3m had 35 new and 31 reused (`smoothness-memory-1126-findings.md` §2 and the addendum).
- **The runtime only corrects for your own head:** on a reused image it reprojects for the headset's rotation, not for
  any rotation **we add** to the eye pose.
- **FULL:** adds the bone's pitch, roll and sway, so they arrive in 20–40 ms stairs.
- **LEVEL:** adds no rotation at all; only the position steps. That is why it feels as smooth as OFF.
- **Rule for any fix:** anything that rotates the view from animation brings the stairs back unless it is (a) avoided,
  (b) slow and small, or (c) carried on reused frames by layer-pose reprojection. **FLIP REPROJECTION already does
  (c) for the rig's turn** (`flip_reprojection.hpp:8-27`, `game_xr.cpp:14500-14520`; experimental, off,
  `vr_settings.hpp:247`).

### 1.4 The smoothing bug and LEVEL
- **Coarse clock:** `stereo_probe.cpp:759-763` takes dt from `GetTickCount64()` in 15.6 ms steps. At a 20 ms game
  frame, dt reads 15.6 or 31.2 ms, so the filter's blend swings about 0.39 to 0.62 a frame.
- **Two updates a frame:** `resolveScene` runs at the latch (`:792`) and in the render path (`:1792`). Both share one
  static filter and clock, so the filter double-steps when a tick boundary falls between the calls.
- **Two filters out of step:** the XR thread runs its own copy (`animHeadSmooth` at `game_xr.cpp:13725`, real
  `frame.seconds` at 72 Hz) for the hands' anchor, so hands and eyes can drift apart.
- **Effect on LEVEL today:** small. Its rotation is constant, so only the position, bob and stabilization filters are
  affected (uneven position glide). It is worth fixing before or with any option that moves LEVEL's yaw or roll.
- **Fix (bug fix, still needs a headset check):**
  - Take dt from QueryPerformanceCounter or the game step's own stamp.
  - Filter once per game frame, keyed by `frameIndex`, and reuse that result in the render path.
  - Optionally, have the XR thread read the render thread's filtered head instead of filtering again.

### 1.5 Data available (no new offsets needed)
- **Head bone world pose:** `game_fp::heroHead()`, from `headWorld` and the rest-pose axes via `setHeadAxes`, or
  `native_body::authoredHead`.
- **Actor facing:** the body matrix `body[8..10]`, read as `heroYawNow` (`game_xr.cpp:13228`). Already used by the
  lock.
- **Already published to all consumers (eyes, hands, arms; `direction_report`):** the view yaw lock / HYBRID heading,
  `hsViewNow`, and `animHeadRef`/`animHeadTurn`.
- **Dodge state:** `head_probe::StateInputs::dodging` (`animState.dodging`, used at `game_xr.cpp:12220`). It comes
  from the HeroDodgeManager hooks documented in REFERENCE.md (rows at lines 177-199: dodge start `0x92a040`, kind at
  manager +0xcd8; dodge end `0x929ef0`) and VALIDATION.md "Dodging on a web" (line ~190).
- **Clocks:** `frame.predictedDisplayTime` and `frame.seconds` (XR thread); QPC is already used in `stereo_probe.cpp`
  (`:833`, `:2309`).
- **Rule check:** none of the options needs a game address that isn't already in REFERENCE.md.

---------------------------------------------------------------------------------------------------------------------
## Part 1 options (each its own toggle, ON by default, OFF = beta3o exactly, one `movementDefaultsRevision`)

The current revision is **26** (`vr_settings.hpp:1581`; the last block is `vr_settings.cpp:3695`). New ones would be 27+.

### Option A (recommended): "LEVEL keeps him with you" (`level_head_lock`)
**What it does:** LEVEL joins the same HEADSET FIRST / HYBRID system FULL uses, but keeps the level frame.
- **The view's yaw:** it is the published lock's yaw (your right stick, snap realign, recenter) plus your headset.
  Animation still never turns it, which keeps the "never write view yaw" rule.
- **The body:** the hero is brought onto your view after moves by the game's own turn, as FULL does today:
  - landing hero turn
  - facing check
  - turn-in-place
  - the stick basis re-taking the view after a dodge, jump or landing
- **No more frozen-latch problems:** no latch at yield start, no 1 m cut re-latch, no crown-behind latch.
- **Pitch and roll:** still none (LEVEL).

**Code:**
- `game_xr.cpp:13216-13224`: `lockWanted` also accepts LEVEL (`followFull || followSoftlock || (followLevel &&
  values.levelHeadLock)`). `fullLockGate` (`:13277`) does the same, so the right stick turns the lock, and
  `levelTurnGate` (`:13207`, `:5868`) is off when the option is on, so the stick doesn't turn twice.
- `:5073`, `:5080` and `:5124-5128`: drop the `!levelHead` / `!= level` exclusions when the option is on, so the
  HYBRID heading, steering and HEADSET FIRST stick basis apply.
- `game_fp::frameLevel` (`game_fp.cpp:2041`): when the lock is live (`view_yaw_lock::live`), build the level axes
  from the lock's yaw every call instead of the latched `levelAxes`. `levelYaw`/`sceneYaw(true)` then report it, so
  the hands follow automatically (`game_xr.cpp:13884`). This also makes the eyes and hands read one published value,
  which removes the thread race in practice.
- **Sway:** the lock's yaw sway must be 0 for LEVEL. It already is with HEADSET FIRST (`game_xr.cpp:13226`).

**What it would feel like:**
- As smooth as LEVEL today: the view never rotates on its own, so no new stairs.
- After a dodge, roll or landing, Spider-Man turns back under you within the game's turn time (about 250°/s
  standing). The direction audit's "landing ... within 12°" applies.
- You no longer end up staring at his back. The stick and hands always match what you see.

**Risks:**
- His body visibly turns under you after moves. That is the intended cohesion, but it's new for LEVEL.
- The facing check and landing turn were tuned with FULL. LEVEL without bone sway may expose small settle wobbles.
- The view guard and direction audit now also run in LEVEL, so check the logs for "imposed view turn".
- **Effort:** about 1 day plus tests (`hybrid_movement`, `facing_check`, `direction_report` cases for LEVEL).
- **OFF:** exactly beta3o's frozen-latch LEVEL.

### Option B (opt-in feel, needs the owner's taste): "Dodge tilt in LEVEL" (`level_dodge_roll`, plus a % row)
**What it does:** only while `animState.dodging` (and optionally flips), a capped, low-passed share of the head bone's
roll (and optionally pitch) is let into the level frame. It fades in over about 80 ms and back out over about 150 ms
after the dodge ends.
- **Suggested starting point:** the existing CAMERA MOTION roll %, `camera_roll_pct`, capped at about 25–30°. That is
  my own value and needs a headset check. A full 360° barrel roll is too much for most people in VR, so a capped tilt
  is the realistic version.
- **Code:** in `frameLevel`, or as a post-step in `resolveScene` (`stereo_probe.cpp:754-790`) and the XR-thread twin
  (`game_xr.cpp:13712-13730`): `levelAxes` × roll(clamped, smoothed bone roll). The dodge flag is published from the
  XR thread with the camera_motion amounts (`camera_motion::publish`, `game_xr.cpp:13104`).
- **What it would feel like:** a short lean or tilt into each dodge, then level again. The rest of LEVEL is unchanged.
- **Risks:**
  - The tilt arrives at game rate, so it will be a little steppy during dodges only, unless Option C carries it.
  - Some motion-sickness risk; that's why it's capped and has a % row.
  - **Effort:** about 0.5 day.

### Option C (larger, experimental): carry animated rotation on reused frames (`anim_head_reproject`)
**What it does:** extends FLIP REPROJECTION's idea to the animated head.
- On a frame that reuses an old image, the layer pose is turned by how far the animated head's rotation (FULL's
  pitch and roll, Option B's tilt, a lock turn) has moved since that image was rendered.
- That movement is extrapolated from the last two game samples' QPC stamps, capped by `flip_reprojection::maxTurn`.

**Code:**
- `flip_reprojection.hpp` (Turn and held, about the head).
- Its use at `game_xr.cpp:14500-14520`.
- A QPC stamp per game frame, taken in `game_fp::hero()` (`game_fp.cpp:1752-1770`, once per game frame on the render
  thread).

**What it would feel like:** FULL and Option B's tilt as smooth as head turns, so FULL could become usable again.

**Risks:**
- High. This touches presentation, and the overlay counter-turn (`flip_reprojection::world`) must also cover it.
- Extrapolation overshoots when a move reverses.
- FLIP REPROJECTION itself has never been confirmed on the owner's headset.
- **Effort:** 2–3 days plus a headset pass.
- **Do this only if the owner wants FULL-style motion back.** Not needed for A.

### Prerequisite bug fix (no toggle needed, but still a headset check)
- The §1.4 smoothing clock and single-filter fix.
- The `frameLevel`/`heroHead` latch state made per-caller or published once per game frame by the render thread.
  This removes the race and the "1 m between any two calls" test.
- **Option A makes most of the latch moot**, but OFF still uses it.

### Make LEVEL the default?
- **Yes, but only together with Option A.** LEVEL alone has the backwards problem the owner just hit.
- **How:** in one revision (27), set `animated_head` from 2 to 1 once for every saved file still at 2. 2 is both the
  default and the owner's saved value; a saved 0 stays as it is.
- **Also update:**
  - the default in `vr_settings.hpp:397`
  - the in-game help text at `vr_settings.cpp:1630` (today "LEVEL keeps the horizon level")
  - the launcher Native Animation "Head" row (`apps/launcher/ui.cpp:1816`)
  - NA HELP
- **Going back:** "OFF = previous build" for a default change means setting HEAD back to FULL.
- **Stale comment:** `animated_moves.hpp:14` says "default Off". It's 2 since 5ee7894 and should be corrected in the
  same docs commit.

### Suggested owner test once built
1. HEAD LEVEL with Option A: do dodges, rolls, a 180 turn-around, landings from swings and a combat chain. You should
   never be left facing his back, and you should see him turn back under you.
2. A fast dive or swing: no yaw pops.
3. Option B ON then OFF: whether the dodge tilt is worth it.
4. HEAD FULL against LEVEL+A, for the default decision.
5. The logs should show `view yaw lock: HYBRID latched ... level`, the direction audit's imposed view turn near 0,
   and landing hero turns arriving.

**Note:** there are no LEVEL session logs on the box (no `head follow level` line in any downloaded diag). The root
cause above comes from reading the code. A short LEVEL session log on beta3o would confirm the re-latch pops
(the `animated moves: head follow level` lines and yield edges, against the view).

---------------------------------------------------------------------------------------------------------------------
## Part 2: kicks status audit

### Done and in the current build (all ancestors of 7a68938, all ON by default)
| What | Commit(s) | Default |
|---|---|---|
| Air kicks K2 (dive, double dive, roundhouse, free), Y+X chord plus a right-stick flick | e8b6938 | `kicks=1` |
| Swing kick K1 manual (swinging, Y+X, flick up) and auto | b82e0cf, 966a812 | on |
| Ground kicks K3 (front, side, sweep), inside the animation (one leg solved onto it) | 3788fae, dd7fd42 (on Nov 18) | `ground_kicks=1` |
| Flick 0.35→0.75 within 150 ms (was 0.3/0.8/80 ms); docs updated | 19c212f, 22df2bf | — |
| Kicks break a jump animation; Y+X or a kick gesture breaks a midair animation at once (S0/S1) | 3b82207, 8e69f1c | — |
| Faster ground kicks (side kick 0.2 s; up to 3 m/s, then 4.5 m/s) | c70b84b, 6c6600c | `kick_ground_speed_cms=450` |
| Aim cone 25→40°, nearest enemy in front, then the punch lock as a fallback; aim logged | bcca79e, 24ef2e5 | `kick_gaze_cone_deg=40` |
| Missed-flick log reasons (the "too slow" label bug R2 is fixed: `air_kick.hpp:263-266`) | c05843d | — |
| Kick lunge in the air (up to 2.5 m past reach, 12 m/s) and kick feel (controller ticks, rush thump) — beta3f | 9663157, e8b036d | on |
| Kick chamber, lean (torso channel), momentum — beta3g | d67e992 | on |
| Target ring, ground lunge, rebound off landed air kicks, rope assist on a web — beta3g | 6c6600c | on |
| Kick blows Heavy, flying kick Extreme in the game's impact sound | 0dc43e5 | — |
| A swing-kick flick that starts an air kick no longer logs as a miss (wording only) | 016f983 (Nov 24, 2:16 PM PST) | — |
| Kicks don't close the hands (fist work is punches only) | 095c6f5 notes | — |

### What the logs say (the big open issue: no proof kicks land on enemies)
- **Nov 18 overnight (beta polish table, `plans/beta-polish-log-table.txt`):**
  - 25, 7, 2 and 3 kick starts across the sessions, **all target=0** (no enemy in a fight); hits 0, 1, 0, 0.
  - This drove the 40° cone and the nearest-enemy fallback.
- **Nov 19 (`plans/log-1119b-findings.md`):**
  - Starts / hits / target=0 were 2/0/2, 3/0/3 and 4/0/4.
  - **An enemy at 1.9 m was seen by the swing-kick path (164° off, i.e. behind) while the air kick still started
    with target=0.**
  - The R2 label bug reproduced (since fixed).
- **beta3f (Nov 22):** 26 starts, 37 misses, **0 hits**. 24 of 26 starts had no enemy in a fight; one had an enemy
  1.1 m behind (no target); one lunged 0.5 m.
- **Dev2 (beta3g, Nov 23-24):** 8 kicks, 0 hits, no enemy in range (HANDOFF_NA.md §10).
- **Nov 26 beta3m session and the beta3l crash logs:** no kick lines (no kicks tried).
- **Bottom line:** kicks fire and animate, but a **kick landing on a thug has essentially never been logged** (one hit
  on Nov 18). Kick audio is untested on hits for the same reason (`beta-polish-pass.md:259`).
- **Not found:** "7 Y+X holds without a gesture" from the brief is not in any repo doc, plan or downloaded log on the
  box. I couldn't verify that number.

### Lingering, open, or held (nothing started; all need the owner's ask)
1. **A kick-on-thugs test session (the blocker for everything else).** Y+X near 2–3 thugs, in the air and standing,
   with logs. It checks lunge, ground lunge, ring, rebound, hits, sounds and the nearest-enemy pick.
2. **S4: wider kick cone when the enemy is behind** (feel, proposed; held for those logs). This is the Nov 19 case.
3. **S5: kick animation pass 2** (the owner on beta3f, t100u: "lots of animation work there"; held for those logs).
4. **S3: ground kicks in the SpidyVR body** (VR ground stance with a planted foot, sweep lean). Not built; about 2
   days. J1 (the torso channel) now exists, but the VR ground stance doesn't. Today ground kicks run inside the
   animation. **S4 of the ground-moves plan (moves from the ground) depends on S3.**
5. **The kick torso and pelvis:** pelvis drop and hand plant for the sweep, pelvis yaw. There is no verified pelvis
   writer (AIR_KICKS.md and GROUND_KICKS.md "Not built"). kick_lean uses the torso channel in the air only.
6. **Kick and punch sound IDs never captured (A0 capture session).** Kick blows use the web strike's sound; A3 (kick
   events, the native kick hit) waits on that capture.
7. **Legs mode without the Y+X chord:** approved "if cheap", not done; it needs the input map reworked (backlog).
8. **R2 enemy limb zones:** do-not-start until the owner asks. ENEMY JOINTS exists, experimental and off.
9. **Smaller items from the docs:** whether the 0.25 s roundhouse wait or the 0.6 s ground side wait is too long, the
   spin vignette (no vignette to drive), kicking off an enemy beyond the rebound, enemy classes (heavies), and the
   jump grunt wiring (`dab33491`, pending).
10. **Docs nit:** AIR_KICKS.md "Not built" still says "the kicks do not drive [the torso channel] yet", but beta3g's
    `kick_lean` does. Fix in the next docs commit.
