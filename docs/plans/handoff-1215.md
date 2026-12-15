# Handoff, Tuesday Dec 15, 2026 (Pacific): 0.8.8-na-beta4.6, head follow, wall contact, point-jump perch

For the next copy of this assistant, which has no chat memory. It follows the shape of the Dec 10 handoff.
The Dec 10 handoff was a private attachment the build agent could not read, so this file was laid out from
the parent's summary of it, not copied. Times are America/Los_Angeles.

## 1. Environment, repos and standing rules

**Repos and branches**
- Work repo: `origin` = `tyronmiller55-spec/SpidyVR`, local checkout `/workspace/SpidyVR`.
- Current work branch: **`feat/088-na-walls`**, cut from `origin/fix/088-na-right-stick` at `a77b6d4`
  (0.8.8-na-beta4.5.2, settings revision 35). Tip after beta4.6: `596c5a4` (plus this handoff's docs commit).
- **CURRENT release: 0.8.8-na-beta4.5** (`161985f`, `feat/088-na-polish`). Unchanged.
- Never push to `IlyaMez/SpidyVR` or `SpidyVR-builds`. Never touch the release repo
  `SpidyVR-NativeAnimation` or CURRENT unless the owner asks.

**Box paths** (a box replacement can wipe `/workspace`; keep anything needed in the repo under `docs/` or `docs/plans/`)
- `/workspace/SpidyVR`: the repo.
- `/workspace/spidy-linux-tests`: the Linux build tree used for the unit tests.
- `/workspace/wintoolchain`: the Windows cross-build toolchain and `package_windows_zip.py`.
- `/workspace/spidyvr-tests/`: local test zips (`Spidy-0.8.8-na-beta4.6-win64-186b745.zip`).
- `/workspace/logs-1214/`: the owner's Dec 8 session (beta4.5.2): diag log, launcher console, game log, session json, start log.
- `/workspace/plans/logs-1214-analysis.md`: the analysis of that session; not committed to the repo.
- `/workspace/na-beta46/`: the beta4.6 edit scripts, `winbuild.sh`, build and ctest logs.

**Drive**
- Folder `1u9SaL0KgE734pYvyMiDgXppe-kpfsaqw`: for docs and logs only. **Never put zips there.**

**Hardware (owner's test machine)**
- Meta Quest 3S over Quest Link (Wi-Fi in the Dec 8 session), Oculus runtime 1.210.
- NVIDIA RTX 4070 Laptop GPU (the Opera/ANGLE path has enforced a 16 texture unit limit in other work).
- Game build 4.630.0.0 (Marvel's Spider-Man Remastered), 15.5 GB RAM.

**Non-negotiable rules**
1. **Owner sign-off before any feature or feel change.** Add nothing he did not ask for: no visuals, settings,
   menu rows or behaviour. A 👍 is not approval; he has to say yes in words to the specific change.
2. **Push only to `tyronmiller55-spec/SpidyVR`.** Never push to IlyaMez or SpidyVR-builds.
3. No force-push, no history rewrite, no workflow edits, no tags or releases, no GitHub Actions. Build locally.
4. **CURRENT only when the owner asks.**
5. **Discord posts are drafts only.** Never post.
6. **Never touch the game folder** (the Spider-Man Remastered install). Players extract into a new folder outside it.
7. Commit author: `Spidy contributor <contributor@example.invalid>`. One feature per commit, plus docs commits.
8. Leave fork PRs **#1 and #2** alone.
9. **Each new feature gets its own toggle, ON by default, and OFF must equal the previous build**, with a
   settings revision migration (`movementDefaultsRevision`) so it turns on once and a later 0 stays.
10. **Zips go to the owner only as chat attachments** (the parent handles that). Never upload them to Drive or anywhere else.
11. **Warn about the launcher Update button:** NA labels still compare as official 0.8.8, so pressing Update
    installs official 0.8.8 over Native Animation.
12. **Prefer evidence:** log lines, counts, code lines. Label proven / likely / guess. Never invent offsets;
    cite `docs/REFERENCE.md`, `docs/VALIDATION.md` and code lines.
13. The headset heading is the only direction authority. Never write view yaw.
14. **The owner's usage is limited, so be lean.** Run the full ctest suite once at the end, targeted tests while iterating.

Also read `AGENTS.md`, `docs/HANDOFF_NA.md`, `docs/REFERENCE.md`, `docs/VALIDATION.md`.

## 2. The Dec 8 log findings (session on 0.8.8-na-beta4.5.2, a77b6d4)

Source: `/workspace/plans/logs-1214-analysis.md`, logs in `/workspace/logs-1214/`. Session: Mon Dec 8, 11:46 AM PST,
about 9 min of VR, revision 35, unified_handoff=1, hand_climb=1, stand_on_walls on, animated_head=2 (Full) for most of it.
44 point-jump launches, 43 SpidyVR wall contacts, 83 animation/VR switch pairs.

- **A1, head follow (Plan A): confirmed.** Under unified handoff the eyes stayed on the headset in 83/83
  `T->G` swaps, although the mod still asked for head follow (`animated moves: head follow full` x82).
  At landings the worst gap between the view and the animated head had a median of 0.84 m (p90 1.4 m);
  65 of 79 were 0.5 m or more, so a 0.5 m step guard is relevant. 6 of 79 were 1.5 m or more (3 of them
  outliers of 3.1 to 14 m), so a 1.5 m fallback would trip in about 8% of landings.
- **Right stick (4.5.2 fix): works.** 65 `right stick turned the headset view` lines, all on the
  tracked-eyes head-lock path.
- **A2, swing flips upside down.** The camera tilt reached 101 to 169° nine times. The double-tap A flip fired
  only 3 times. `controlled_flips=0` is ruled out, and the 4.5.2 head lock is not involved (all 87 head locks
  were in animation stints, none near a flip). Likely driver: `realistic_flips=1` + `handstand=1`, with 14
  mid-air handstand catches followed by absurd tumble spikes (62 to 129 rad/s). Not proven. Suggested
  discriminator: test with `realistic_flips=0` (it also turns handstand off). Open: camera or body.
- **B1.1, wall run catch: unproven.** There were no run or stick log lines. Likely cause: WALL RUN PUSH blends
  on the part of the stick pushed into the wall, but stand_on_walls turns the stick into the wall's plane first,
  so that part is about 0 and the run never catches.
- **B1.2, slide pose "never activates": ruled out as stated.** It activated 29 times but only flickered
  (median 0.22 s; 22 of 29 under 0.5 s; mostly at or under 10% blend).
- **B1.3, wall bodies missing with hand_climb off:** hand_climb was 1 here, so not his cause. The game's own
  wall crawl/run (Surface::game) happened 0 times; all wall contacts were SpidyVR's own walls.
- **B1.4, the 80 ms point-jump wait eats ground jumps: confirmed.** 33/33 ground launches logged
  `point jump: still on the surface 80 ms after the launch`; the game left the ground at +156 to +234 ms
  (median 203). 0/11 wall launches did (they left at 14 to 69 ms). Likely, not proven: about half the ground
  point jumps came out weak (no sign of the commanded 20+ m/s afterwards).
- **Float above the point after point jumps:** no game perch played after any point jump (the only 2 game
  perches were at the start spot in the first 20 s). Not a feet-lock or unified-handoff offset: height
  +0.00 m in 33/33 landings. Likely SpidyVR's own surface hold (wall hold / swing-driven landing).
- **Floating (older):** unified feet lock is logging only; no systematic offset (height 0.00 m in 119 of 124).
- Other: ASW off ran; 71.2 fps average; memory grew +26 MB/min in the second half; exit code 0xC0000409,
  likely a normal exit; no disconnects.

Note: `logs-1214-analysis.md` lives only in `/workspace/plans/`, which can be wiped; it is not in the repo.

## 3. The owner's decisions (Dec 14, 2026)

**Plan B feel answers (the wall system):**
1. The wall run catches on the left stick in **any direction** (in the wall's plane).
2. **Any stick hold** catches the run, **at any speed**.
3. **Nothing sticks him mid-slide.** A squeeze, palm or grip is **only a brake**; he sticks **only when stopped**.
4. The **slide pose on all slides, with a lean**, holding steady.
5. The **wall run and crawl bodies show with hand_climb off**.
6. **SpidyVR's own run stride**, not the game's native wall run.
7. Point jumps: he **floats above the point**; the **only perch he wants is the game's animation perch**.

**Approvals (in words):**
- The toggle for each change: approved.
- The two wall-run catch sliders: approved ("Sliders are go").
- Plan A (head follow in animations): approved.
- One build with the walls plus the point-jump fix: approved ("Yes, build both").

## 4. What beta4.6 changed

Branch `feat/088-na-walls` on `a77b6d4`. Settings revision **35 -> 36** (bumped once). Each feature has its own
switch, ON by default; OFF plays exactly like beta4.5.2. Revision 36 turns the three switches on once.
The version label is `0.8.8-na-beta4.6` (CMakeLists), which still compares as official 0.8.8.

### A. Head follow in animations (commit `6bef8d5`)
- **Setting:** `head_follow_animations`, default on. Launcher row "Head follow in animations" (Native Animation,
  before "Pin feet at a switch").
- **How it works:** with unified handoff, during an animation stint the eyes ride Spider-Man's animated head
  again (ANIMATED HEAD's Full or Level on the ground; Beta 4's softlock, level, in the air), behind a guarded offset:
  - on entry the offset starts at the view shown minus the animated head, and eases to zero over 250 ms,
    at most 5 cm a frame (`head_follow_anim.hpp`: easeSeconds .25, easeMostPerFrame .05);
  - a head step over 0.5 m in one frame goes into the offset instead of moving the view (stepGuard .5);
  - if the gap between his head and the view is over 1.5 m, that stint drops to the headset's eyes (gapDrop 1.5);
  - point jumps stay on the headset's eyes (keeps the 4.17 m teleport fixed);
  - on head-follow eyes the right stick takes Beta 4's lock path; on the headset's eyes it takes 4.5.2's
    tracked-eyes path (`unified_handoff::headFollowGates`, new defaulted `animHeadEyes`);
  - a mid-stint exit puts the rig on the view shown (`GameTrackingRig::preserveShownHead`, via `Rig::preserveHead`);
    the hands' arm anchor gets the offset added;
  - view yaw is never written.
- **Approximations / open points:**
  - the offset goes into the eyes on the main thread using that thread's view of his head, while the render
    thread places the eyes on its own copy, so they can differ a little while the offset eases out;
  - on the one frame a clip first refuses a far gap, the stick may take the head-lock path for that frame;
  - the rig preserve's placement extras are approximate.
- **Diag lines:**
  - `head follow: on the animation head (gap X m)`
  - `head follow: guard dropped (step X m) -> headset eyes`
  - `head follow: off the animation head, the rig put on the view shown (X m)`
- **Tests:** `tests/head_follow_anim_tests.cpp` (suite `head_follow_anim`); `unified_handoff` updated.

### B. Wall contact (commit `5da9ba5`)
- **Settings:** `wall_contact`, default on; `wall_run_catch_hold_ms` 0 (0 to 500); `wall_run_catch_speed_cms` 0 (0 to 1000).
  Launcher rows in Legs, "Walls (beta3e)": "Wall contact", "Wall run catch hold" (step 10 ms, 0 shows "At once"),
  "Wall run catch speed" (step 50 cm/s, shown in m/s, 0 shows "Any speed").
- **How it works** (SpidyVR's own walls, GRIP TO STICK; design in `docs/plans/walls-1214.md`):
  - one state machine `wall_contact::Machine`: none / slide / run / stuck;
  - the run catches on the left stick in any direction in the wall's plane (`stickPlane`, deadzone 0.2), which
    fixes B1.1; a catch needs the stick held for catch hold ms (0 = at once) and a slide at least as fast as
    catch speed (0 = any);
  - on stick release the run holds 250 ms, then drops to a slide; slide and run crossfade over 250 ms;
  - a squeeze, an open palm or a grip only brakes. The four frictions add up, capped at the WALL BRAKE's
    32 m/s² (`grip::Config::aTotal`). He sticks (`stickWall`) when the slide is under 0.5 m/s (`grip` stopSpeed)
    with a hand brake on, or the wall's own friction stopped it;
  - the slide pose shows on every slide (contact slide, held through a gap under 250 ms), with a slight torso
    lean (0.12 rad, `leg_layers::wallSlideTorso`), fading over 0.25 s;
  - WallRunBody / WallCrawlBody show when hand_climb OR wall_contact is on; the run uses SpidyVR's own stride;
    the game's own wall crawl is untouched;
  - IPC: WallStickAsk v3 (40 bytes, flag bit 4, catchHoldMs, catchSpeedCms); WallStickLive v2 (56 bytes: contact,
    catches, drops, runBlend, stickPlane, friction).
- **Approximations / open points:**
  - **"Wall run catch speed" is read as a minimum slide speed (0 = any). Confirm with the owner.**
  - one still open palm alone does not stop a vertical slide (it settles near 1.2 m/s), so it never sticks him by itself;
  - once stuck, he stays stuck until he leaves the wall, as before;
  - the bodies' crossfade is approximate.
- **Diag lines:**
  - `wall contact: on|off (catch hold N ms, catch speed X m/s)`
  - `wall contact: run caught (stick X in the wall plane, X m/s along), #N`
  - `wall contact: run dropped to a slide (stick let go 250 ms, X m/s along), #N`
  - `wall contact: stuck, the slide came to a stop (X m/s, friction X m/s2)`
  - `wall contact: stick in the wall plane X (slide|run, run blend X, friction X m/s2, X m/s along)` (1/s)
- **Tests:** `tests/wall_contact_tests.cpp` (448 checks); wall_feel 523.

### C. Point-jump perch (commit `2ee306c`)
- **Setting:** `point_jump_perch`, default on. Launcher row "Point-jump perch" (Point jump group).
- **How it works:**
  - the takeoff wait for a point jump is **300 ms** (was 80 ms; 0.4 s without unified handoff)
    (`point_jump_perch::surfaceWait`). Why 300: the slowest measured game takeoff was +234 ms, plus about four
    72 Hz frames; it stays under Beta 4's 400 ms. A launch that leaves sooner (every wall launch) ends the wait at once;
  - a `Watch` (armed at launch, 3 s window) sees him end the point jump standing still (PerchWatch: under
    0.4 m/s, 0.25 s) on something SpidyVR holds him on. If it is not a wall face (wall normal y above 0.7071),
    he is handed to the animation as a landing via `hybrid_owner::Frame::perchHandBack`, so the game's own perch
    can take him. A hold on a wall face (his own wall cling) is left alone. With the setting off it reports SpidyVR hold;
  - one diag line per point jump names who took him.
- **Open points:** the hand-back happens only when SpidyVR is still holding him at the end; whether the game then
  plays its perch is up to the game, and is untested in the headset. The weak ground point-jump delivery from
  section 2 was not addressed.
- **Diag lines:**
  - `point jump perch: still on SpidyVR's hold 250 ms after the launch (...) -> the game's perch (hand back)`
  - `point jump perch: landed, owner <game perch | game landing | SpidyVR wall hold | SpidyVR hold | web | nothing seen>, N ms after the launch (point_jump_perch 1, wait 300 ms)`
  - `point jump: still on the surface 300 ms after the launch (the game kept him there)` (the old 80 ms line, now 300)
- **Tests:** `tests/point_jump_perch_tests.cpp`; a new row in `hybrid_owner_table`.

### Docs commit `186b745`
- `docs/plans/walls-1214.md` (the rebuilt wall design), `docs/NA_BETA4.6.md` (player note and checklist),
  CHANGELOG, README and PLAYERS top lines, NA_HELP, the restore ini, the version label.
- **NA_HELP** (from `include/spidy/na_help.hpp`): two new rows, "(5) PERCH" (POINT-JUMP PERCH) and "(3) HEAD FOLLOW"
  (HEAD FOLLOW IN ANIMATIONS); the GRIP TO STICK (5) text now says "WALL CONTACT: a squeeze or palm only brakes;
  you stick once stopped. 50%." **Wording is pending the owner's review.**

### Docs commit `596c5a4`
- `docs/HANDOFF_NA.md` section 0.0 for beta4.6, with the builds table and zip hash.

### Build, tests, zip
- **Linux tests:** 61/61 suites pass (`/workspace/spidy-linux-tests`, one full ctest run).
- **Windows:** cross-built by hand (see section 5), packaged with `SPIDY_NOTES=docs/NA_BETA4.6.md`;
  `tools/check_pe_manifests.py --zip` OK. The packaged-Python import check needs Windows and was skipped.
- **Zip:** `/workspace/spidyvr-tests/Spidy-0.8.8-na-beta4.6-win64-186b745.zip`
  - 19,571,350 bytes, 91 files
  - SHA-256 `649978E730AF2100A8247E5BB9B243881EE87F17817356261DA897F413292ED9`
  - folder inside `Spidy-0.8.8-player-torso-186b745`, includes `NA_BETA4.6.txt`
  - Delivered to the owner as a chat attachment only.
- **Layout check:** no beta4.5.2 zip was on the box, so the layout was checked against `tools/package.ps1`.
- **Restore ini:** `docs/plans/spidy_vr-beta4b-restore.ini`, now revision 36, with `head_follow_animations=0`,
  `point_jump_perch=0`, `wall_contact=0` and `movement_defaults=36` (the slider keys stay at their 0 defaults).
  It plays like beta4.5.2 / beta4b.

## 5. Known build-tooling issues

- `tools/local-build.sh` could not run as-is on the Dec 14 box: the `third_party` folders are not git
  checkouts, so its `clone_pin` step fails.
- `casemap-winrt-headers.py` (listed in HANDOFF_NA 0.0a for the Dec 7 toolchain) was missing.
- Built by hand instead (`/workspace/na-beta46/winbuild.sh`):
  - cmake with the clang-cl + xwin toolchain, `SPIDY_XWIN=/workspace/wintoolchain/splat` (MSVC 14.44, SDK 10.0.26100);
  - `/workspace/wintoolchain/winkit`, a symlink to `splat/Windows Kits/10/Include/10.0.26100`, so llvm-rc finds
    `winres.h` without a path with spaces; `CMAKE_RC_FLAGS` points at it and the MSVC includes;
  - the `-MD` -> `/MT` (static CRT) rewrite and the `lld-link-uac-no` wrapper rewrite;
  - `cmake --build` until BUILD_OK.
- Packaged with `/workspace/wintoolchain/package_windows_zip.py` (mirrors `tools/package.ps1`; checks the pinned
  Python embed SHA-256; adds `..\\tools` to `python312._pth`; writes `ACTION_FRAME_BUILD.txt`).
- Linux tests: `cmake -S . -B . -G Ninja && ninja && ctest -j8` in `/workspace/spidy-linux-tests`.
  `core_tests` compiles slowly with zig c++.

## 6. Status and what is open

**Status:** 0.8.8-na-beta4.6 has been delivered to the owner and is **awaiting his headset test and logs**.
Nothing in it has been tried in a headset yet; the logic is covered by unit tests only.

**Check first in his logs:**
1. **Does the game's perch play after point jumps?** Look for `point jump perch: landed, owner ...` (game perch
   vs SpidyVR hold), the hand-back line, `perch: still 250 ms` / `beam: perch`, and whether
   `point jump: still on the surface 300 ms` still fires on ground launches (it should not if the takeoff is
   before 300 ms). Also whether ground point jumps now launch at the commanded speed.
2. **Wall run catches and drops:** counts of `wall contact: run caught` / `run dropped`, `stuck`, and the
   1/s `stick in the wall plane` lines (stick, run blend, friction).
3. **Head-follow guard drops:** `head follow: on the animation head (gap ...)` vs
   `head follow: guard dropped` and the exit line; compare gaps with the Dec 8 landing gaps (median 0.84 m worst).
4. **Do the swing flips persist?** The `realistic_flips=0` test was suggested (it turns handstand off too).
   Look at `handstand: catch` lines and `vr stabilization: tilt` over 96°.
5. **NA_HELP wording review** is pending with the owner. Also confirm the "Wall run catch speed" = minimum
   slide speed reading.

**Still-open older items (none started unless the owner asks):**
- The flips question: is it the camera or the body that goes upside down during swings?
- SMPG-17, floating: the beta3aa feet pin, now superseded by 4.5's unified feet lock, which is still logging only.
  The Dec 8 feet-lock lines show no systematic offset; the float the owner sees is likely SpidyVR's own hold.
- Older backlog: kicks test on real thugs; jump grunt (game sound `dab33491`); memory vs 0.8.8 (SMPG-2);
  handstand point jump (no brief on file; ask him); wrist option C (held by the owner); audio clips (11 owner
  sounds waiting on him); Crime Run headset test; OVRServer disconnect logs.
