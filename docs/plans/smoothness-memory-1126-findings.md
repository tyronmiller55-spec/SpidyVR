# Why official 0.8.8 feels smoother than NA, and why free RAM is low (Nov 26, read-only)

Analyzed Thu Nov 26, 2026, ~9:50–10:30 AM PT. Nothing was changed, built or pushed. Sources were cloned separately to
`/workspace/smooth-analysis/repo` (origin feat/087-next b70e4e4, upstream v0.8.7 c0cd06a, v0.8.8 cf0b279).
Data used:
- **0.8.8:** `/workspace/drive-1126c/game-vr-20261126-094136-{console,diag,game}.log`. This is official build d141fdf8d2 on Link, about 50 s, with roughly 45 s of gameplay. **The folder has no `.json` or `-summary.json` for it.**
- **NA beta3l (3baaecf):** `/workspace/drive-1126b/Dev3/` holds 6 sessions plus 3 dumps. None reached more than about 3 gameplay eye pairs (see §5).
- **NA gameplay baseline:** the Nov 18–19 sessions on the same laptop. These are 88cc744 and 966a812 (beta1, 45 min) in `/workspace/drive-1119{a,b}/Dev/`, and fdd7b7f in `/workspace/drive-1118d/`.
- **Dev2 beta3g (`1u9SaL0KgE734pYvyMiDgXppe-kpfsaqw`):** gdown returned **401** (not shared publicly). No beta3g files exist on the box.

## 1. Same machine, same settings, same output size
- **Hardware:** RTX 4070 Laptop (8 GB, driver 621.40), Core Ultra 7 155H (6P+10E), 15.5 GB RAM, Quest 3S.
- **Game settings (`[Settings]` block in game.log):** NA beta3l and 0.8.8 are **byte-identical**: DLSS Quality, textures Low, LOD Lowest, SSAO, SSR Normal, VSync off, frame generation off.
- **Render size:** both render 1664x1680 per eye (80% of 2080x2096), with the scene at 832x840 (50%). SteamVR gives 2032x2048 / 1016x1024. Both use a 512 MB render ring and a 72 Hz display period (13.89 ms).
- **ManhattanSkies.dll sky mod (winmm.dll loader):** present in both runs. NA logs it as `mods:` lines; 0.8.8 prints a console WARNING.
- **Conclusion:** resolution, refresh rate, supersampling and game settings do **not** explain the difference.

## 2. Frame timing: no large gap in submitted frames
All windows are the 5 s `perf:` lines in diag.log.

| Build (gameplay windows) | fps | windows with a frame over 33 ms | frames over 33 ms per 5 s | mod input work, mean |
|---|---|---|---|---|
| 0.8.8 (7 windows, t 20–50 s) | 71.0–72.0 | 2/7 (29%) | 0.3 | 0.26–0.42 ms (longest 13–21 ms) |
| NA beta1 966a812 (575 windows) | median 71.6 | 284 (49%) | 0.86 | median 0.51 ms |
| NA 88cc744 17:12 (667 windows) | median 72.0 | 75 (11%) | 0.17 | 0.46 ms |
| NA beta3l, game-screen phase only | 55–58 in the first window, then 72 | 24–36 frames over 33 ms in the first window | — | 0.12–0.16 ms |

- **XR thread (NA beta1 timing):** frame 13.99 ms, of which wait_frame is 11.22 ms. Prepare is 0.61, hand_overlay 0.41, end_frame 1.05 and copy_wait 0.24 ms. So the XR loop has about 2 ms of work and keeps up with 72 Hz.
- **Game thread:** NA's hitch_guard `game thread cost:` lines give a **mean of 17–36 µs per game step** (longest window 2.9–7.1 ms).
- **Body solve:** 0.25 ms per solve, about 4% of one core.
- **Where NA is slow is the game's own rate, not the mod's CPU time:**
  - NA's `game frame:` lines show **46–51 game steps a second**. The 10th-percentile window is 39–44 and single spikes reach 0.5–1.9 s, mostly at cutscene and loading changes.
  - The beta1 summary shows **47 new eye pairs a second against 24 reused (submitted 71.4)**. So one displayed frame in three repeats an old image.
  - The same numbers for 0.8.8 are **unknown**, because its summary json isn't in Drive. Since the GPU settings and sizes are identical, the game rate is probably similar.
- **Start phase:** NA's first window has 24–36 frames over 33 ms against 3 for 0.8.8. That window covers boot and loading screens (presentation `game_screen`/`none`). The per-frame `vr start` traces, which do a durable fflush plus FlushFileBuffers, stop at the first submit, so they don't explain it either. This doesn't affect gameplay feel.

## 3. Ranked causes of "0.8.8 is so much smoother"

### 1. Most likely, a play-feel change: NA's gameplay camera rides the animated head bone
- **Owner's ini (diag `settings at start`):** animated_head=2 (FULL), animated_hybrid=1, animated_only=1, anim_head_ride=1, anim_yaw_sway_pct=20, camera_pitch_pct=75, camera_roll_pct=50, camera_bob_vertical_pct=75, camera_bob_side_pct=75, camera_stabilization=3 (STEADY, 200/200/200 ms), animated_headset_smooth=4 (MAX, an angle floor of 300 ms). Official 0.8.8 has none of these keys. Its gameplay eyes are the hero's position plus the headset, and no bone rotation reaches the view.
- **How it works in code:**
  - `src/stereo_probe.cpp:754-790` `resolveScene` puts gameplay eyes on `game_fp::frame` / `frameLevel` (anchored 2/4) whenever ANIMATED HEAD carries the view.
  - `include/spidy/camera_motion.hpp` and `headset_smoothing.hpp` then scale and filter that bone pose.
  - The XR thread does the same for the hands' anchor at `src/game_xr.cpp:13580-13597`, and publishes its parameters at `src/game_xr.cpp:12934-12974`.
- **Why it would read as "not smooth":**
  - The bone pose only changes when the game steps, at about 46–51 Hz.
  - The headset shows 72 Hz, and a third of those frames are reused images.
  - The runtime can reproject a reused frame for the player's own head motion. It **cannot** reproject the bone's pitch, roll, bob and yaw sway, so that motion arrives in uneven 20–40 ms stairs.
  - STEADY plus MAX smoothing adds 200–300 ms of lag and catch-up on top.
  - In 0.8.8 the only animation-driven motion is the hero's travel.
- **This is consistent with §2:** the submitted frame rate and hitch counts are close between the two builds, but the felt difference is "insane".
- **Owner A/B test, no code needed:** set ANIMATED HEAD OFF, or CAMERA MOTION COMFORT / PITCH, ROLL and BOB at 0% with STABILIZATION OFF. Then compare one swing route against 0.8.8.
- **Code options (all feel changes, need approval):**
  - Render the eyes from root plus headset, and apply only a low-pass filtered bone offset that is extrapolated to display time.
  - Or default to ANIMATED HEAD LEVEL with motion at 0%.

### 2. Likely contributor, a pure bug with no intended feel change: the render-thread smoothing clock is coarse and runs twice per frame
- **Coarse clock:** `src/stereo_probe.cpp:759-763` takes the filter's dt from `GetTickCount64()`, which moves in 15.6 ms steps. At a 20 ms game frame, dt comes out as 15.6 ms or 31.2 ms instead of 20. With STEADY's 200 ms response, the per-frame blend factor swings between about 0.39 and 0.62, so the smoothed camera speeds up and slows down from frame to frame.
- **Two updates per frame:** `resolveScene` runs at the latch (`stereo_probe.cpp:792`) and again in the render path (`:1792`, because `frameHead.scene` is true for anchored 2/4). Both calls share one static filter and clock. When a tick boundary falls between the two calls, the filter steps twice in one frame.
- **Two filters out of step:** the XR thread runs its own filter (`game_xr.cpp:13595`) at 72 Hz with the real `frame.seconds`, on a target that only changes at game rate. The eyes (render thread) and the hands' anchor (XR thread) can therefore drift apart frame to frame.
- **Fix:** take dt from QueryPerformanceCounter or the game step's own stamp (hitch_guard already reads one). Filter once per game frame, keyed by frameIndex, and reuse that result in the render path. Optionally have the XR thread read the render thread's filtered head instead of filtering again.
- This is intended as a bug fix, but it does change how the camera moves, so it needs a headset check.

### 3. System memory pressure: affects both builds and does not explain the difference (see §4)

### 4. Minor, pure performance: diagnostics volume
- The owner's ini has **head_probe=1 and sound_trace=1** (both default off) and log_level=1.
- NA beta1 wrote 162,674 diag lines in 45 min, about 60 a second, and the same 24 MB went to the console log too. Most were head probe (28k), shooter lock, spherical aim and forearm sign. 0.8.8 writes about 1.3 lines a second.
- In process, each line costs an SRW lock and a snprintf into a ring (`src/diag_log.cpp:64-85`), so it's cheap. The file I/O happens in the launcher, which used 8–14% of a core, with keep-alive peaks up to 1.27 s.
- **Fix:** set head_probe=0 and sound_trace=0 in the owner's ini (no feel effect), and optionally log_level=0.

### 5. Not suspects (checked)
- **NativeEyeHistory:** `history.remember()` copies one 3,224 B frame per eye pair (`native_eye_history.hpp:98`), and `clear()` runs only on resets. That's negligible for speed. It matters only for the 867 KB stack frame, which beta3m fixes.
- **Overlays:** the thick swing line, kick ring, Crime Run HUD and web grip all run inside the measured XR-thread prepare/hand_overlay time (mean under 1 ms) or the game-thread cost (under 40 µs a step). GPU time per overlay is not logged.
- **Upstream v0.8.7 to v0.8.8:** no frame-pacing, swapchain, resolution or start-path change. It adds menus, first-time setup and texts, a comfort vignette (one full-screen pass, only when comfort_vignette > 0, which is 0 here) and a `vignette` float in NativeEyeFrame. The perf-relevant diff is `src/d3d12_renderer.cpp` (+109, vignette pass) and `src/game_xr.cpp` (+139, settings and setup). So official's smoothness is 0.8.7's, not something new in 0.8.8.

## 4. Low free RAM: the system was already short, and the game process isn't leaking
- **Avail RAM at game start (game.log `[Startup]`):** NA 5.5, 5.3, 4.5, 5.1 and 4.2 GB; **0.8.8 3.4 GB**. So 10–12 GB of the 15.5 GB was in use before the game loaded.
- **Game process at the crash (minidump ProcessVmCounters, stream 22):**

| Dump | Working set | Private commit | Page faults | Job private commit |
|---|---|---|---|---|
| 07-38-41 (Link) | 4,388 MB | 11,363 MB | 2.22 M | 17,160 MB |
| 07-39-38 (Link) | 4,797 MB | 11,802 MB | 2.42 M | 17,146 MB |
| 09-35-28 (SteamVR) | 5,066 MB | 11,905 MB | 2.52 M | 20,233 MB |

- **The arithmetic matches:** avail at start minus game working set equals avail at the crash. 4.6 − 4.4 gives 0.6 GB (logged 0.586), 5.1 − 4.8 gives 0.5 (logged 0.494), and 4.2 − 5.1 gives about 0.1 with paging (logged 0.091).
- **No leak:** the 45-min NA beta1 run's `game_memory` shows working set 4.9 → 5.5 GB and commit 11.76 → 12.24 GB, about +4% and flat after about 10 min. VRAM use is 4.15–4.31 GB against a 4.6–5.4 GB budget.
- **The game's job object holds about 5.8 GB (Link) or 8.3 GB (SteamVR) of commit beyond the game itself.** Which processes those are isn't visible in the dump; Steam, steamwebhelper and the SteamVR processes are likely.
- **Low points:** Avail page file at the crash was 7.9, 8.0 and 3.1 GB. On Nov 19 free commit fell as low as 247 MB.
- **Effect:** this shortage can cause paging hitches in **both** builds, and 0.8.8 started with even less. It isn't why NA feels worse. It did not cause the stack overflow.
- **Advice to the owner:** close browsers and Discord overlays before VR, and check Task Manager for what holds the 10 GB before launch.

## 5. A side finding that supports beta3m
- In both crashing beta3l sessions where the frame counter can be followed, the XR frame counter **froze at the switch to `immersive`**:
  - 073903: frames stuck at 844 after only 3 unique and 5 reused eye pairs.
  - 093423: stuck at 916 after 2 unique.
- So the overflow comes on the first gameplay frames. That fits the deep gameplay-only call chain sitting on top of the 867 KB frame.
- It also means **beta3l produced no gameplay frame-time data at all**.

## Missing and next data to get
1. The 0.8.8 session's `game-vr-20261126-094136.json` / `-summary.json` from `C:\Games\Spidy-0.8.8\reports\`. These give new_scene_fps against reused_fps, the timing block and game_memory, for a like-for-like comparison with NA beta1's 47/24.
2. A beta3m session of at least 3–5 minutes of gameplay (the same swing route as on 0.8.8), plus the same route with the camera A/B from §3.1.
3. Access to Dev2 (beta3g), which currently returns a 401.
4. Task Manager or Resource Monitor numbers (top memory users) before launch.

---
# Addendum, 10:30 AM PT: the beta3m session and where the camera settings live
**Data:** `/workspace/drive-1126d/game-vr-20261126-100519-*` and `spidy-vr-start.log`. Still no 0.8.8 json in Drive.

## beta3m session
- **Build and folder:** `Spidy 0.8.7-na-beta3m (commit 19bebecdf4)`, folder `C:\Games\Spidy-0.8.7-player-torso-19bebec`.
- **Stack:** the start log has `VR thread stack 16384 KB reserved (0x23df300000-0x23e0300000), 5 KB in use at start`.
- **Runtime:** Meta Quest Link only. Game log 10:05:45 to 10:09:12 PT, about 3.5 min; launcher 184.5 s; 35 perf windows. Closed normally, with no [Crash] block and no dump.
- **Whole session:** submitted 59.3 fps, new scene 24.7/s, reused 17.2/s. 480 frames dropped.
- **Gameplay (immersive, last 40 s of samples):** **34.9 new and 31.4 reused eye pairs a second** out of 66.3 submitted. NA beta1 on Nov 19 was 47 new and 24 reused out of 71.4.
- **perf windows:** median 70.6 fps, minimum 27.0. **27 of 35 windows had frames over 33 ms, 244 in all (7.0 per window).** 0.8.8 had 2 of 7 windows (0.3 per window), and beta1 had 0.86 per window.
- **Game steps:** 27.9–49.3 a second, median about 40. Beta1 was 46–51. 104 steps took over 50 ms, with spikes of 1,322 ms and 1,624 ms.
- **Mod's game-thread cost:** 9–60 µs a step, longest 11.8 ms. Body solve 0.32 ms.
- **XR thread:** frame 15.19 ms mean, of which wait_frame 11.26 ms.
- **Headset stream:** 13 stalls of 0.1 s each (1.3 s in all). The console says the PC was on Wi-Fi.
- **Memory:** avail RAM at start was 4.6 GB. The game's working set went 4.59 → 4.88 → 4.97 GB and its commit 11.76 → 12.16 GB (10:07–10:09). Free commit fell from 8,625 MB to a lowest 6,502 MB.
- **VRAM:** the budget dropped to 4,388 MB at 10:08, with **529 MB of textures demoted**. The game's own fps went 105 → 53 → 37.
- **Conclusion:** beta3m's game step rate and hitches are clearly worse than beta1's and 0.8.8's. The mod's CPU cost is not the cause. The suspects are VRAM pressure, memory pressure or game content; this needs a like-for-like 0.8.8 json.

## Where ANIMATED HEAD and the camera rows live
- **In game:** Settings > SPIDY VR > tab **`NA · CORE`**, row **"HEAD"** (OFF / LEVEL / FULL), with help "FULL follows the animated head; LEVEL keeps the horizon level." The name "ANIMATED HEAD" appears nowhere in the game menu.
  - Code: `src/vr_settings.cpp:1630` (row), `:2251-2257` (tab list), `:2347` (tab name).
  - Next row: "SMOOTHING" (`animated_headset_smooth`, OFF/LOW/MEDIUM/HIGH/MAX, `:1632`).
- **Launcher:** Native Animation tab, row "Head" (`apps/launcher/ui.cpp:1814`).
- **Tab `NA · CAMERA`** (`vr_settings.cpp:2261-2274`, `:2348`) has CAMERA MOTION (`:1722`), PITCH, ROLL, BOB UP/DOWN, BOB SIDE, HEAD ANGLE, STABILIZATION (`:1680`), ANIM YAW SWAY (`:1775`) and more. ANIM HEAD RIDE (`:1919`), the STEADY rows, HORIZON LEVEL and VR STABILIZATION are launcher-only (`Place::launcher`).
- **History:**

| Key | Commit | Date | Note |
|---|---|---|---|
| animated_head | 4bad50f | Nov 05 03:42 | Added, default OFF |
| animated_head | 5ee7894 | Nov 06 10:38 ("Bring Native Animation into its own launcher tab") | Default changed to FULL (2) |
| animated_headset_smooth | d14b40f | Nov 06 | Added |
| camera_stabilization | 8cce51d | Nov 11 | Added; STEADY bank and VR stabilization in ab4d60d, Nov 14 |
| camera_pitch / roll / bob | 80573da | Nov 12 | Added |
| anim_yaw_sway_pct | 319e734 | Nov 12 | Added |
| anim_head_ride | c6a8279 | Nov 13 | Added |

- **The owner's values:**
  - **Default:** animated_head=2 (current default).
  - **Saved choices, not defaults and not set by any settings migration (revisions 1–24, `vr_settings.cpp:3455-3680`):** camera_stabilization=3 (STEADY), animated_headset_smooth=4 (MAX), pitch/roll/bob 75/50/75/75 (exactly CAMERA MOTION "LIGHT"), anim_head_ride=1, camera_vertical/horizontal/angle 75 ms.
- **Diagnostics turned on after the migrations turned them off:** sound_trace=1 (forced off at revision 13), head_probe=1 and run_logs=1 (revision 14 said they stay off).
- **Switched on for everyone by migration ("all features on for testing"):**
  - revision 16: swing_line_full_length
  - revision 24 (Nov 25, ba3ef8a): thick_swing_line, a 2.4 cm bright overlay on the swing line. This is probably the "secondary white line". Also animated_web_grip, animated_punch_fists and web_hold_in_hand.
  - revisions 14–23: physical tethers, the kicks set, rope physics and others.
- **Full non-default list:** computed against `Values{}` with `/tmp/defs` (built from `src/vr_settings.cpp` tabOnlyText). About 95 keys; see the report.
