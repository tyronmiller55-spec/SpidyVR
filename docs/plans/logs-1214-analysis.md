# SpidyVR logs analysis — session of Dec 8, 2026 (build 0.8.8-na-beta4.5.2)

Report only. No code, commits, pushes, builds or uploads. Source checked against `origin/fix/088-na-right-stick` @ a77b6d4.
Raw copies: /workspace/logs-1214/. Evidence levels: **proven** (log line or count says it), **likely** (log fits, one step inferred), **guess**.

## 0. File identities

| File | What it is |
|---|---|
| 34c1468d…log (5.2 MB) | Launcher console output of the run: runtime check, ASW line, then a copy of the whole diag stream, then the exit summary |
| c00a446b…log (5.2 MB) | The diag log itself, `game-vr-20261208-114641-diag.log`; 37,770 lines, 0.0 to 551.5 s |
| de795e7e…log (39 KB) | The game's own log (Nixxes), 11:46:48 to 11:56:17 |
| 2c91842a….json (7.6 MB) | Full session report `game-vr-20261208-114641.json` (counters, last 600 samples, final summary) |
| f37107c8…log (20 KB) | `spidy-vr-start.log`: the flushed OpenXR startup/shutdown steps, not an ini |

- **Build:** all say `Spidy 0.8.8-na-beta4.5.2 (commit a77b6d4fc5)`, folder `C:\Games\Spidy-0.8.8-player-torso-a77b6d4`. Confirmed 4.5.2.
- **Date:** Monday **Dec 8, 2026**, launcher start 11:46:41 AM PST, game start 11:46:48, VR diag t=0 ≈ 11:47:06, game closed 11:56:17 AM PST. About 9 min 11 s of VR. These are **not** a new session: they are 6 days old.
- **Hardware:** Meta Quest 3S over Quest Link, Wi-Fi (`wifi: ftr320`, `cable: false`), Oculus runtime 1.210, RTX 4070 Laptop, game 4.630.0.0, 15.5 GB RAM.
- **Settings revision:** `movement_defaults=35`. `turn_off_asw=1`.
- **Ini values at start (diag "settings at start"):** `air_flip_double_tap=1` (300 ms), `realistic_flips=1`, `controlled_flips=0`, `directional_flips=1`, `side_flip_hold=1`, `handstand=1` (catch deg 60, tip-in on 60), `animated_head=1`, `animated_headset_smooth=4`, `unified_handoff=1`, `unified_feet_lock=1` (mode 1, **logging only**), `hand_climb=1`, `stand_on_walls=true` (json), `wall_grip_to_stick=1`, `wall_slide_friction=50`, `wall_run_push=1`, `wall_run_blend_ms=250`, `wall_fling_any_way=1`, `sticky_palms=1`, `wall_slide_pose=1`, `wall_grip_jump_lock=1`, `point_jump=1`, `point_jump_wall_cancel=1`, `level_head_lock=1`, `smooth_view_handoff=1`.
- **The owner changed settings live in the launcher** (43 "settings changed" blocks, diffed against the start values):
  - camera pitch/roll/bob sliders cycled at 53–58 s, 84–87 s, 104–109 s
  - `camera_head_angle_deg` and `camera_stabilization` toggled at 95–98 s
  - `animated_head`: 1 → 2 at 58.4 s; 0/2/0 flips at 116–118 s; 0 until 137.8 s; 1 → **2 (Full) at 138.4 s to the end**; `animated_headset_smooth` 4 → 0 at 134.9–136.1 s
  - `run_curve` 0 → 1 at 190.9 s; `handstand_sticky` 1 → 0 at 302.1 s; `flips_in_combat` 0 → 1 at 411.7 s; `dodge_tumble` 1 → 2 → 0 → 2 at 417–420 s
- **What was played:** ~0–200 s ground, combat and a couple of vent/crawl bits; ~200–551 s swinging, wall contacts, point jumps, fights. 59 web attaches (webbed 0→1), 83 anim↔VR switch pairs, 44 point-jump launches, 43 SpidyVR wall contacts, 32 dodges.

## 1. Swing flips upside down (Plan A2)

- `air flip: double tap A, turning upside down`: **3** (247.282 #1, 248.828 #2, 460.828 "#0"). Each held for up to 1 s; "A let go, free again" logged after #1 (248.532) and #2 (249.188). **Proven**: double-tap is real but rare (3 in 9 min).
- `landing: inverted NN deg`: **0** lines. Json `landing_inverted: {}`. The log string at game_xr.cpp:5028 never fired. **Proven**.
- `tracked turn: head lock on`: 87 in total, all `owner anim` (ground/landing/fight stints). **None within ±3 s of any flip** except 251.797 (the landing after flips #1/#2). Head lock is off during VR air (83 "off, owner vr"). **Proven: head lock is not involved in the flips.**
- The camera really did go upside down: `vr stabilization: tilt wanted/shown` ≥ 96° at 235.4 (153°), 251.6 (165°), 277.9 (156°), 427.9 (121°, anim), 432.9 (101°), 444.3 (133°, anim), 454.9 (169°), 476.3 (152°), 502.95 (152°). **Proven** (shown ≈ wanted, so the stabilizer did not level it). Direction audit "body tilt ≥100°": 12 windows, 73 frames in total.
- Only **1 of these 9** (251.6) follows a double tap (2–4 s after #2). 8 of 9 have no air-flip line in the preceding 10 s. **Proven: the double tap is not the main cause.**
- Pattern that does match: **14 airborne "handstand: catch (inverted 46–64 …, grip carried)"** events (225.1, 226.8, 234.2, 259.1, 268.2, 275.8, 310.5, 430.7, 443.2, 453.5, 474.4, 501.6, 525.9, 534.4) plus 6 catches ≥90° inverted (228.1: 173°, 249.5: 179°, 453.5: 91°, 474.9: 135°, 501.6: 119°, 526.5: 159°). Each air catch is followed one frame later by `legs: air pose tuck on (tumble 62–129 rad/s …)` (e.g. 225.125: 127.2 rad/s; kinematics spin 2296 deg/s) — absurd values, the same ones every time. 8 kinematics lines show spin ≥1000 deg/s. Handstand is enabled only when `handstand && realistic_flips` (handstand.hpp:177).
- **Verdict:** not code in the head-lock/4.5.2 path. Most likely the ini combination `realistic_flips=1` + `handstand=1` (swing momentum / arm spin plus handstand catch + 0.9 m eye drop). `controlled_flips=0` is ruled out; `air_flip_double_tap` explains only 3 events (**proven**) and about 1 inversion. That realistic_flips/handstand is the cause is **likely** (strong time correlation with catches and the spin spikes), not proven; the discriminator is `realistic_flips=0` (turns handstand off too). The 100+ rad/s tumble spike at every catch is a probable bug in how the catch hands over angular state (**guess**: it is a derived value, not necessarily visible).
- Not logged: whether the owner meant the camera or only the body. The camera tilt above shows at least the camera did.

## 2. Head follow (Plan A)

- Under unified handoff the eyes stay on the headset for the whole animation stint: **83/83** `unified handoff: T->G swap, the shown eyes stay with the headset`. The mod still asks for the head follow each time (`animated moves: head follow full` ×82: combat 52, ground 25, web 5; `level` ×5; `off` ×~86 incl. 4 air, 3 wall, 3 swing), but eyes never ride it. **Proven**, matches handoff A1.
- Size of the animation head vs. headset at landing (`handoff head gap: vr->anim land`, 79 events): worst gap median **0.84 m**, p90 1.4 m; ≥0.5 m in 65, ≥1 m in 30; settled gap median 0.20 m, ≥0.5 m in 46. Outliers: 14.0 m (528.7 s), 7.5 m (520.7), 3.1 m (393.9) — unexplained here. anim→vr (83): worst median 0.68 m, max 2.47 m, settled ≤0.76 m. **Proven.** So the "camera vs animated head" offset is real and large at landings, which is what Plan A's guarded offset would absorb.
- `view jump:` 1,672 lines. 1,438 are individual "not from your head" lines; 1,310 are `anchor jump` while SpidyVR owns him, 45 owner-switch, 41 anchor jump under the animation. **Only one ≥3 m: 24.296 m / 30.7° at 467.688 s** (owner SpidyVR, "11762 ms after last switch (handstand)", then a dodge→fight→T->G handoff 0.1 s later; no log lines for 3.5 s before it and a `head probe: summary cutscene` printed right after). **Likely a scripted game reposition/cutscene**, cause **not proven**. It is the only large jump: 0 held by the comfort cap in all of the session.
- The other ~1,300 "anchor jump" lines are 0.4–1.9 m per frame at 26–50 m/s swing speed (≈ speed ÷ 72 fps) and arrive in the 241 s / 385 s / 523 s swing runs. **Likely a metric artefact of fast flight, not view pops**; handoff residuals are small: `switch_eye_jump_m` max 0.36 m (handstand), median ≤0.04 m for all other reasons. Eye jump at switch: point-jump/web/punch/flip-break ≤0.01 m.
- Head lock / right stick (the 4.5.2 fix): 65 `right stick turned the headset view` lines, 2,759° in total, max 180° in one stint, all `(head lock on tracked eyes, UNIFIED HANDOFF)`. **Proven: the 4.5.2 right-stick fix works** during animations.

## 3. Wall slide / wall run (Plan B)

- 43 SpidyVR wall contacts (`state: wall 0->1`), 37 complete episodes: median 0.56 s, 11 over 1 s, 15 under 0.5 s; 48 `grip to stick: onto a wall sliding` (entry speeds up to 35 m/s), 44 "off the wall still sliding", **1** "stuck to the wall" (259.828).
- **`legs: wall slide pose on`: 29** (off 29). Median **0.22 s**, max 1.76 s, 22 of 29 under 0.5 s, 10.7 s in total. The layer `shown` value at those moments: 7% ×14, 10–93% ×10, 100% ×2. So **B1.2 "never activates" is ruled out**; what the log shows is a short flicker (see below).
  - Gate in code (game_xr.cpp ~12975): `wallSlideWanted(down, across)` needs slide stuck=2, not standing, airborne flag. Pose goes off the moment it is "mostly across": e.g. 241.407 off at 2.3 down / 51.7 across.
  - I cannot tell from the log which gate flipped it off each time (not logged). **Likely** speed-ratio and the 7% start fade (it is switched off again before it is visible).
- **Wall run: the log has no wall-run catch/drop lines** (code has no such log string; only `grip to stick: …` and `legs: wall slide pose`). B1.1 (stand-on-walls re-expresses the stick so the catch can never fire) is **not confirmable and not refuted**: 37 episodes, 11 of them over a second and several with 38–43 m/s across speed held for 1.3 s (256.2 s: 43.4 → 38.2 across), which could be run or just slide momentum. No stick input is logged at walls. Needs a log line (stick in/out of wall plane, run state).
- `wall_to_game: tries 0, handed 0`. Game wall crawl (Surface::game = 2) **never** happened: all 43 wall contacts are SpidyVR's own Surface::wall. The 83 "wall 0->3" are the game's *floor*-crawl flag (3 = vent/duct, 2,136 floor_crawl frames; 7 point jumps logged "allowed on the game's floor-crawl flag with no duct roof"), not wall runs. **Proven.**
- B1.3: `hand_climb=1` in this ini, so "the run/crawl body only renders when hand_climb is on (off by default)" is **not the cause here**. The game's own wall run did not start from mid-air even once. **Proven for this session.**
- 18 `web cancel: refused (combat)`; not a wall issue.

## 4. Point jumps

- Launches: **44** (33 from the ground, 11 from the wall); 11 "denied no contact", 2 "denied takeoff", 2 "charge cancelled (grip)", 10 "cancels the wall grab".
- `point jump: still on the surface 80 ms after the launch`: **34** (33 ground launches, one more at 425.547 that matches the 425.469 launch; every ground launch has one). `off the surface N ms after the launch`: **11**, all from the **wall**, 14–69 ms. **Proven: 100% of ground launches hit the 80 ms ceiling, 0% of wall launches.** That confirms B1.4's discriminator.
- Timing on the ground (33/33): `takeoff 0->1` at +14–16 ms, the game leaves the ground (`grounded 1->0 (takeoff)`) at **+156 to +234 ms (median 203 ms)** with **11.0 m/s up, 0.0 m/s across** (the game's own jump), `owned 0->1 (the swing took the body)` at +172 to +265 ms (median 219 ms) with 10.2 m/s up. Commanded launch median: 16.8 m/s horizontal + 19.9 m/s up. **Proven timing; the takeoff state is the game's plain jump.**
- Is the commanded launch delivered afterwards? State lines only log transitions, so I can only see the first one. Of 24 ground launches with a later state line, ~13 show ≈0 m/s across and ≤11 m/s up (no sign of the launch, e.g. 231.3 s: commanded 24.4 m/s across, then `webbed` at +0.5 s with 1.1 m/s across), ~7 show 10–25 m/s across/up soon after (e.g. 312.97 s: 12.6 across / 26.2 up; 517.45 s: wall hit 14.7 across / 24.7 up at +0.19 s; 478.3, 528.7, 537.5). **Likely** a weak/eaten point jump on roughly half of ground jumps, **not proven**. A log line with the actual speed at +0.5 s would settle it.
- The 80 ms wait comes from Beta 4a (`surfaceWait = unifiedHandoff ? .08f : .4f`, game_xr.cpp:3640). The measured takeoff delay is 2.5× the wait; B1.4's cause is **confirmed**. Takeoff delay is the game's jump windup, not a SpidyVR delay.

### 4b. Owner report: "floats above the point instead of perching; only the animation perch is wanted"

- **Game animation perch:** `perch: still 250 ms off the game's ground …, the animation's` only **2** times (16.078 s, 18.328 s) and `perch: left` 2; `beam: perch` 7 lines — all in the first 20 s at the start spot, before any point jump. **There is no game perch after any point jump in this session.** Proven.
- **After point jumps:** 33 ground-launch point jumps end in 33 `vr->anim land` handoffs. At the swap: `unified feet lock … the rig floor is N m across and **+0.00 m high** of the actor's feet` in **33/33** (across median 0.14 m, max 0.48 m); position lock residual median 0.08 m; `handoff residual … land swap pos` 0.002–0.06 m. Worst vertical value in the whole session for feet lock: +0.41 m / +0.22 m at 432.4 / 532.2 s and −1.78 m at 235.6 s, all three at **handstand switches** (the 0.9 m inverted eye drop), none at a point-jump landing. **Proven: no feet-lock or unified-handoff vertical offset at point-jump landings.** Unified feet lock is `logging only` in this build, so it cannot move him either way.
- Horizontal: `the drawn body stays with the headset (gap N m)` 28 times (0.05–0.61 m, median ~0.1 m for point-jump landings; 0.61 at 447.2). The drawn body is held on the rig until the 3D gap closes, so a 0.4–0.6 m sideways hold for a few frames is the unified handoff, not height. **Likely** at most a brief horizontal offset.
- What the log shows instead: 43 wall contacts and 9 "touchdown, the swing driving" landings (211.4, 232.5, 234.8, 333.5, 502.9, 512.0, 520.2, 524.3, 527.8) where **SpidyVR, not the game, holds him on a surface** (`owned 1`, `webbed 1`). SpidyVR kept ownership for 0.03–4.6 s after touchdown (median 0.36 s, owned 1→0 times: 0.03, 0.36, 0.59, 0.16, 0.62, 4.58, 0.28, 0.03, 0.92 s) and left the ground again 0.05–3.0 s after touchdown. Every wall contact is SpidyVR's own wall body (Surface::wall); the game's own wall perch/crawl (Surface::game) happened **0** times. So the thing hovering "above the point" is most likely SpidyVR's own surface-hold (wall hold / swing-driven landing / stand-on-walls), **likely**, not a feet-lock offset and not the game's perch animation.
- Not answerable from the logs: the visual float height relative to the surface. The logs measure the rig floor against the **game actor's** feet, which can both be above a SpidyVR surface point; nothing logs the SpidyVR body-to-wall offset (`stand_off_m` = 0.0, `head_clearance_m` = −0.594 m in the json surface block, only final values). Needs a repro clip or a log of the wall body height above the contact.

## 5. Floating (older open issue)

- `unified feet lock`: 207 lines, all `mode 1`, all `(logging only)`: 83 "at VR->anim", 41 "1 s into VR", 83 switch lines (point-jump 33, punch 20, grip-cancel 8, web 5, handstand 5, jump-timer 4, flip-break 3, swing 2…).
- Offsets (124 measured): across median 0.08 m, p90 0.24 m, max 0.48 m (503.0 s, a 21 m/s swing touchdown); height **0.00 m in 119 of 124**; the 5 exceptions are handstand-related (+0.41, +0.22 ×2, −1.78 m). **Proven: the feet lock log shows no systematic floating offset.** Position lock residual 0.08 m median, max 0.48 m (json: `position_lock_residual_m` max 0.48, `position_lock_discarded_m` max 0.66, 3 over 0.5 m).
- The log cannot see SpidyVR's own wall/perch/ground hold, so "floating off the wall/perch" (owner report) is **not visible** in the feet-lock lines. See 4b.

## 6. Anything else

- **ASW:** launcher: `ASW: ran OculusDebugToolCLI.exe … (exit 0) … Tool output: server: asw.Off, ASW operation disabled (off)`. diag 0.891 s same. Meta does not report the resulting state; frames ran at 69.6 submitted fps (display period 13.9 ms = 72 Hz). No sign of ASW warping in the log. Proven the tool ran.
- **Performance:** 115 perf blocks, 541.5 s: 38,578 frames = **71.2 fps**, 203 frames >33 ms, worst 819 ms at 17.95 s (startup). Json timing: frame max 1,042 ms, mean 14.1 ms. Game steps ~42–49/s (mean ~20–24 ms), game frames over 50 ms: 107 in the session, worst 1,446 ms. `new_scene_fps` 25.8, `reused_fps` 19.6 of 69.6 submitted (the game renders fewer unique frames than the headset shows). No frame-pacing disasters during swings.
- **Tracking gaps:** 165 frames (0.4%), reasons `unfocused, frame_time, stale_display, no_eyes`; 111 dropped frames. 9 `handstand exit: other (tracking lost)`.
- **Memory:** game commit 11,457 → 11,760 MB, second half **+26 MB/min ("growing")**, system free commit lowest 8,411 MB of ~45 GB page file; the launcher flags it. Over 9 min only.
- **Exit:** session ended `FOCUSED → VISIBLE → STOPPING` at 541.9 s (headset off / session closed, ~9 s before the game exited), game exit code `0xC0000409`, last stage "running (300 frames submitted) - the game's screen". The launcher says this is often just a normal exit after the window closes. Not proven to be a crash.
- **Game log:** 9 `[Save] Request type 3 failed with code 0x00000002`, DLSSG unsupported (`eErrorOSDisabledHWS`) — harmless. No disconnects, no OpenXR errors, no device-lost lines anywhere (`error=0`, `status=3`).
- **Handstand:** 24 catches (18 mid-air, 6 at touchdown); 7 "no catch" handoffs with "palms too far over the floor".
- Perf and memory: nothing blocking. `unified_feet_lock` logging only; `animated_head=2` was on for ~413 of 551 s.
- **Startup:** headset found in Quest Link at 11:46:45; the launcher noted another mod (`winmm.dll`) loads from the game folder and that Spidy runs beside it.

## 7. Handoff root causes: confirmed or ruled out

| Id | Handoff claim (Dec 10) | Verdict from this log |
|---|---|---|
| A1 | Eyes stay on headset under unified handoff, so head no longer follows | **Confirmed** (83/83 swaps; head gap 0.84 m median at landing) |
| A2 | Swing flips: air_flip_double_tap / realistic_flips / controlled_flips; 4.5.2 unlikely | **controlled_flips ruled out; double tap real but only 3 events; realistic_flips + handstand is the likely driver** (8 of 9 large camera tilts and 14 air catches are not from the double tap); 4.5.2 head-lock path not involved |
| A2b | Plan A guard thresholds (0.5 m step / 1.5 m gap) | Landing gaps (worst) ≥1.5 m: 6 of 79 (3 of them are the 3.1–14 m outliers), so a 1.5 m fallback would trip in ~8% of landings; 0.5 m guard: 65 of 79 |
| B1.1 | Wall run can't catch because stand_on_walls flattens the stick | **Unproven**: no run/stick log exists; need new diag lines |
| B1.2 | Slide pose never activates | **Ruled out as stated**: it activates 29 times but only flickers (median 0.22 s, mostly ≤10% blend) |
| B1.3 | Wall bodies/animation missing; hand_climb off | **hand_climb=1 here, so ruled out as a cause for this owner**; the game wall perch/run never started (0 events) |
| B1.4 | Point jump 80 ms wait eats ground jumps | **Confirmed**: 33/33 ground launches "still on the surface", takeoff at +203 ms median; 0/11 wall launches |
| B1.5 | Fragmented friction | Not testable from the log |

## 8. Which owner questions the logs answer, which still need him

Answered by the logs (no need to ask again):
- Does anything in the log blame the right-stick fix / head lock for swing flips? No.
- Does the 80 ms point-jump wait trigger on ground jumps? Yes, every one (B1.4 discriminator done); wall jumps are fine.
- Does the double-tap A flip show up? 3 times in 9 min; it is not what's inverting him most of the time.
- hand_climb is on; stand_on_walls is on; animated_head was 2 (Full) for most of the session.
- Float at point-jump landings is **not** a feet-lock or unified-handoff vertical offset (0.00 m in 33/33).

Still needs the owner (or a new log):
- Camera or body upside down during swings — logs say the camera tilt hit 101–169° nine times, but he should say which moments he means (e.g. 235 s, 251 s, 454 s, 476 s, 502 s timestamps).
- Test with `realistic_flips=0` (turns handstand off too) to confirm.
- Wall run catch (B1.1): needs a build with stick-in-wall-plane and run-state log lines; the owner's replies (any direction, any hold, at any speed) are enough to design it, but nothing here confirms the current behavior.
- Whether the "float above the point" is SpidyVR's wall/touchdown hold (likely) or the point-jump takeoff pose: needs a video or a log line of body height above the contact.
- Ground point-jump delivery (is the commanded 20+ m/s applied after the 200 ms takeoff?): needs a log line with actual speed at +0.5 s, or his feel report ("weak/no launch").
- Q8 (settings and UI of the wall catch thresholds) — he said he didn't understand it; unrelated to these logs.
