# SpidyVR Native Animation handoff (as of 2026-12-14, Pacific time)

Updated Saturday, December 5, 2026 (America/Los_Angeles), after Native Animation Beta 4.5 (0.8.8-na-beta4.5)
was built to become CURRENT (the owner, t79u), so a fresh assistant — a copy of the
previous one, with no chat memory — can resume this work cold. Section 0 is the whole current
state. Sections 1-10 are the detailed reference and earlier history (some of it, like the beta3l crash plan, is
resolved and kept for history). Also read [NA_BETA4.5.md](NA_BETA4.5.md), [NA_BETA4.md](NA_BETA4.md), [NA_BETA3.md](NA_BETA3.md), [NA_VS_SPIDYVR.md](NA_VS_SPIDYVR.md),
[CRIME_RUN.md](CRIME_RUN.md), [HANDOFF_CRIME_RUN.md](HANDOFF_CRIME_RUN.md), [REFERENCE.md](REFERENCE.md),
[VALIDATION.md](VALIDATION.md), [CHANGELOG.md](CHANGELOG.md), [NA_HELP.md](NA_HELP.md), [AGENTS.md](../AGENTS.md),
and the committed plans in [plans/](plans/).

**Box files can vanish.** A box replacement loses `/workspace/plans/` and `/workspace/drive-*`. Anything needed to
continue this work lives in this file and in `docs/plans/`. The box copy of this handoff is
`/workspace/plans/HANDOFF-1128.md` when the box is still this one.

---

## 0.0 Latest state (Monday, December 14, 2026, Pacific)

- **Handoff for the next copy (Dec 15):** [plans/handoff-1215.md](plans/handoff-1215.md) explains the beta4.6
  changes, the Dec 8 findings, the owner decisions, the rules, build issues and open items.

- **CURRENT is unchanged: 0.8.8-na-beta4.5.** Nothing was released, tagged or published.
- **0.8.8-na-beta4.6** (local test zip, branch **`feat/088-na-walls`**, on 4.5.2 `a77b6d4`). The
  owner approved three changes, each with its own switch (on by default, off = 4.5.2), settings
  revision **36**: Head follow in animations (`head_follow_animations`), Wall contact
  (`wall_contact` plus `wall_run_catch_hold_ms` / `wall_run_catch_speed_cms` sliders, both 0), and
  Point-jump perch (`point_jump_perch`; takeoff wait 300 ms). Checklist and diag lines:
  [NA_BETA4.6.md](NA_BETA4.6.md). Wall design: [plans/walls-1214.md](plans/walls-1214.md) (rebuilt
  on Dec 14 from the task brief and `/workspace/plans/logs-1214-analysis.md`; the original
  `wall-system-plan.md` and the Dec 10 handoff attachment were not readable on the box).
- Commits: `6bef8d5` head follow, `2ee306c` point-jump perch, `5da9ba5` wall contact, `186b745`
  docs, then this handoff commit.
- **Linux tests:** 61/61 suites pass (`/workspace/spidy-linux-tests`).
- **Builds (local, no GitHub Actions):**

  | Build | Commit | Zip | Bytes | Files | SHA-256 |
  |---|---|---|---|---|---|
  | 0.8.8-na-beta4.6 | `186b745` | `/workspace/spidyvr-tests/Spidy-0.8.8-na-beta4.6-win64-186b745.zip` | 19571350 | 91 | `649978E730AF2100A8247E5BB9B243881EE87F17817356261DA897F413292ED9` |
  | 0.8.8-na-beta4.5.2 | `a77b6d4` (docs) | Drive test folder | | | |

- **How it was built:** `tools/local-build.sh` could not run as-is on the Dec 14 box (the
  `third_party` folders are not git checkouts, so its pin step fails, and
  `casemap-winrt-headers.py` was missing). The same steps were run by hand: clang-cl + xwin
  (`/workspace/wintoolchain/splat`, MSVC 14.44, SDK 10.0.26100, `winkit` symlink for `llvm-rc`),
  static CRT, then `/workspace/wintoolchain/package_windows_zip.py` (mirrors `tools/package.ps1`,
  pinned Python embed, `SPIDY_NOTES=docs/NA_BETA4.6.md`) and `tools/check_pe_manifests.py --zip`
  (OK). The packaged-Python import check needs Windows and was skipped.
- **Next:** a headset session on 4.6 (checklist in NA_BETA4.6.md). The owner should review the NA
  HELP wording (two new rows, the GRIP TO STICK row) and confirm that "Wall run catch speed" is a
  minimum slide speed.

## 0.0a Previous state (Monday, December 7, 2026, Pacific)

- **CURRENT is unchanged: 0.8.8-na-beta4.5** (`161985f`, `feat/088-na-polish`). Do not touch
  CURRENT, releases or PRs for the right-stick work unless the owner asks.
- **Right stick, the bug.** The right stick was dead in every Native Animation stint from Beta 4a
  (`e2b695b`) through 4.5. The last good build is **Beta 4 (`4155d10`)**. Beta 4a's "eyes on the
  headset while UNIFIED HANDOFF is on" term (the 4.2 m point-jump fix) also gated the whole head
  lock. Under HYBRID, the rig hands the stick to that lock while the animation owns
  (`GameTrackingRig::animatedYawOwner`).
- **Beta 4.5.1** (`b614405` fix, `22b7cd7` docs) narrowed the term to a stint. Under HYBRID that
  changed nothing: the head lock only runs while the animation owns, which is a stint. The Drive
  test folder (`1u9SaL0KgE734pYvyMiDgXppe-kpfsaqw`) held only the 4.5.1 zip and no session
  reports, so the latest headset evidence is still the Dec 5 Beta 4.5 session.
- **0.8.8-na-beta4.5.2** (local test zip, branch **`fix/088-na-right-stick`**, on `22b7cd7`).
  The owner approved committing the fix and asked that the stick also turn during mid-air
  animations, with the point-jump fix kept.
  - The eyes' place and the head lock are separate gates (`unified_handoff::headFollowGates`).
    The eyes stay on the headset for the whole stint, as in 4.5. The lock runs as in Beta 4.
  - On tracked eyes, the lock's turn goes to the tracking rig about the head
    (`trackedStickTurn` → `GameTrackingRig::turnView`).
  - The rig's own turn yields (`rigYieldsStick`). A held flick across a switch is one snap
    (`SnapRealign::heldThrough`, `GameTrackingRig::holdSnapTurn`).
  - There is no new toggle and the revision stays 35. Off of UNIFIED HANDOFF is Beta 4.
  - Checklist and log lines: [NA_BETA4.5.2.md](NA_BETA4.5.2.md). New diag lines start
    `tracked turn:`.
  - The zip is `Spidy-0.8.8-na-beta4.5.2-win64-<sha7 of the docs commit>.zip`. It was built with
    `tools/local-build.sh` and uploaded to the Drive test folder.
- **Linux tests:** all 58 suites build and pass with
  `cmake -S . -B <dir> -G Ninja && cmake --build <dir> && ctest --test-dir <dir>`. That now
  includes `core_tests` (DXGI format stub in `hud_capture.hpp`, `snprintf` for `strncpy_s`).
- **Box toolchain:** `/workspace/wintoolchain/` was recreated on Dec 7:
  - `clang-cl-xwin.cmake`, `casemap-winrt-headers.py`, `package_windows_zip.py`;
  - the `winkit` symlink, so `llvm-rc` gets an include path with no space;
  - xwin 0.10.0, MSVC 14.29, SDK 10.0.22621.
  
  The packager adds extra notes from `SPIDY_NOTES` (for example
  `SPIDY_NOTES=docs/NA_BETA4.5.2.md` → `NA_BETA4.5.2.txt` in the zip).
- **Next:** a headset session on 4.5.2 (checklist steps 1–8). If it passes, ask the owner
  whether 4.5.2 should become CURRENT. Do not publish without his words.

## 0. Start here (Nov 28)

**Where things stand.** Work branch **`feat/088-na-polish`** on the fork `tyronmiller55-spec/SpidyVR`, created
from **`feat/088-na-beta4`** (`ce83bb1` / pack tip `4155d10`). Do not rewrite `feat/088-na-beta4` or
`feat/087-next` (`24c98e9` at the Dec 4 tip; do not rebase it onto 0.8.8). **CURRENT** is
**0.8.8-na-beta4.5** (the owner, Dec 5 t79u: "Let's update Native Animation CURRENT to beta 4.5/8.8 rebase"),
on official 0.8.8 plus Beta 4, beta4a/4b, and the features ported from 0.8.7-na-beta3y–aa. The version
label is `0.8.8-na-beta4.5`: `parseVersion` stops at the hyphen, so this compares as official 0.8.8 and
the Update button will not offer 0.8.8 over it; official 0.8.9+ still would. Settings revisions 30–35
(`handstand_land_touch`, `handstand_catch_loose`, `kick_finish`, `turn_off_asw`, `side_flip_hold`,
`unified_feet_lock`). Off of 30–32 plays as beta4a; off of 33–35 plays as beta4b. Off of UNIFIED HANDOFF
is unchanged (beta3r, except a web already out no longer predicts a landing mid-swing). Off of ROPE
PHYSICS ON THE SWING still applies no pull. Option 3 (kick playtest near thugs) is still a play session,
not new feel code. A 0.8.7-na-beta3aa ini used 30/31 for the later keys; `from087aa` keeps those
choices and still applies the beta4b defaults if those keys are missing. Restore: [plans/spidy_vr-beta4b-restore.ini](plans/spidy_vr-beta4b-restore.ini).
Checklist: [NA_BETA4.5.md](NA_BETA4.5.md).

The Nov 25-26 Link 1.210 stack-overflow (`0xC00000FD` in `nvwgf2umx.dll`) was fixed in **beta3m** (16 MB VR-thread
stack; the owner: "No MDMP, game ran fine"). On Nov 28 the owner also reported that **play is smooth when
Asynchronous Spacewarp (ASW) is off in Meta Quest Link**. Logs from Drive Dev3 (`1mbsV8vQkAPf2R80pZolysPyB1MJXvmLA`)
do **not** mention ASW (we have no automatic detection), but they confirm long, healthy sessions after the beta3m
fix: **beta3q** `a4bc15c` on Nov 27 (~12 min, median ~71 fps) and **beta3r** `8d09dce` on Nov 28 (~50 min, median
72 fps), both on **Oculus 1.210.0**. In both, `GPU bridge started` came **before** `begin session`, then FOCUSED
and a first headset submit around 2.3–2.6 s. The Nov 28 close is the known `0xC0000409` window-close, not a crash
(the game log: "Quit request confirmed by user"). How to turn ASW off is in the README Troubleshooting table and
`docs/NA_HELP.md`. beta3s also prints that advice in the launcher, the start log and the start console when the
runtime is Meta's. Advice only: the game never writes the setting, and we still cannot read ASW state from OpenXR
or our logs.

### 0.1 Repo, branch, how to build, CI, and zips

- **Work repo / fork (push here only):** [tyronmiller55-spec/SpidyVR](https://github.com/tyronmiller55-spec/SpidyVR).
  Current work branch **`feat/088-na-polish`** (from `feat/088-na-beta4`). `feat/087-next` is historical and must not be rewritten. On the box the checkout is `/workspace/SpidyVR` and `origin` is this fork.
- **Release repo (CURRENT only, and only when the owner asks):**
  [tyronmiller55-spec/SpidyVR-NativeAnimation](https://github.com/tyronmiller55-spec/SpidyVR-NativeAnimation).
- **Do not push** to `IlyaMez/SpidyVR` or add/push `tyronmiller55-spec/SpidyVR-builds`. Leave fork PRs **#1** and
  **#2** alone. Never force-push, never rewrite a branch, never edit workflow files.
- **Local tests:** `/workspace/spidy-linux-tests` (`cmake --build . -j16`, then run each `spidy_*tests`). DXGI/MSVC
  stubs are already set up. As of beta3s: 55 test programs, `unified_handoff` 33 checks, `defaults_off` 37,
  `body_follow` 46 checks, `view_step` 48 checks, `rope_pull` 23 checks.
  `src/game_xr.cpp` only builds on Windows CI.
- **Test zips are local, not Actions.** From 28 November 2026 (t70u) do not start GitHub Actions
  for a test build. `/workspace/spidy-local-build.sh <label>` writes the player zip (see
  [DEVELOPMENT-local-build.md](DEVELOPMENT-local-build.md)). The Release workflow starts only on a
  `vX.Y.Z` tag or on `workflow_dispatch`; a push to `feat/087-next` does not start it. Run Actions
  only when publishing CURRENT, and only if the owner asks (`publish=false` still, unless they ask
  to publish).
- **CI (CURRENT only, and only if asked; always `publish=false` unless told otherwise):** `gh` is signed in as `tyronmiller55-spec`.
  ```
  gh workflow run release.yml -R tyronmiller55-spec/SpidyVR --ref feat/088-na-polish -f publish=false
  gh run list -R tyronmiller55-spec/SpidyVR -L 1
  gh run watch <id> -R tyronmiller55-spec/SpidyVR --exit-status
  ```
  The artifact is named `Spidy-0.8.7-win64.zip`. `gh run download <id>` unpacks it to a folder
  `Spidy-0.8.7-player-torso-<sha7>/` (often nested under `Spidy-0.8.7-win64.zip/`). There is no `zip` binary on the
  box; re-zip with Python (`zipfile.ZIP_DEFLATED`, compresslevel 9) walking that player-torso folder, and save as
  `/workspace/animated-hybrid-build/Spidy-0.8.7-na-beta3X-win64-<sha7>.zip`. Confirm 89 files and `testzip()` is
  None, then SHA-256. Zips go to the owner as **chat attachments**. He installs to a folder named after the sha7:
  always confirm the folder sha7 and the console's version label (`0.8.8-na-beta4.5`) before blaming a build.
- **Commit identity:** `Spidy contributor <contributor@example.invalid>` for both author and committer.
- **Time:** the user is in America/Los_Angeles (Pacific, UTC-8 in November). CI timestamps ending in Z are UTC;
  subtract 8 hours.

### 0.2 Builds (all CI runs `publish=false`, Release workflow on `feat/087-next`)

| Build | Commits (feature..docs) | CI run | Zip (box: `/workspace/animated-hybrid-build/`) | Bytes | SHA-256 |
| --- | --- | --- | --- | --- | --- |
| beta3o | `46d3589` wall slide pose, `29996b0` grip jump lock, `bb9796e` line in the fist, `193ea31` rope grip, docs `7a68938` | [45887550836](https://github.com/tyronmiller55-spec/SpidyVR/actions/runs/45887550836) (success) | `Spidy-0.8.7-na-beta3o-win64-7a68938.zip` | 18,638,875 | `f6c6cdeb5e9c9f6d3e0b528317e9539722b19bdb1348eec32c49a3a761a5b8ae` |
| beta3p (previous CURRENT) | `2a8dd95` smoothing clock fix, `186038c` Level keeps him with you, `bbbac4e` HEAD LEVEL default, docs `b426479` | [45896082078](https://github.com/tyronmiller55-spec/SpidyVR/actions/runs/45896082078) (success) | `Spidy-0.8.7-na-beta3p-win64-b426479.zip` | 18,640,598 | `3e725db0fd5f5161f5ea50087dd23c193c6c874c90afcd16326add37a471221f` |
| beta3q | `73ec6d1` Body follows view, `5b6c662` View jump log, `1c0344c` Smooth view handoff, docs `a4bc15c` (later handoff docs `f52027c`) | [46010957792](https://github.com/tyronmiller55-spec/SpidyVR/actions/runs/46010957792) (success, 54/54, Nov 27 5:53-5:56 AM PST); also 46008825506 (`73ec6d1`) and 46009995352 (`5b6c662`), both success | `Spidy-0.8.7-na-beta3q-win64-a4bc15c.zip` | 18,596,138 | `d17439a93d1f386db8f2867c3fadc2cd40e2e40dccbffad83013825a8b67ed80` |
| beta3r | `1787c0a` cap only on a real landing switch, docs `8d09dce` | [46125462282](https://github.com/tyronmiller55-spec/SpidyVR/actions/runs/46125462282) (success, 54/54, Nov 28 12:21-12:27 AM PST) | `Spidy-0.8.7-na-beta3r-win64-8d09dce.zip` | 18,600,019 | `876a18b014bb381d42a14b7218fee535b5b911201ccfe39a6478b2fbaccee2ec` |
| beta3s | `ace33a7` Unified handoff, `6846833` ASW advice, docs `81895d5` | [46197048191](https://github.com/tyronmiller55-spec/SpidyVR/actions/runs/46197048191) (`publish=false`, success) | `Spidy-0.8.7-na-beta3s-win64-81895d5.zip` | 18,600,197 | `765ffc807fa7db6480db35e2c41b5c7d906eae6c6d4847ae6c389b06d3e06ac9` |
| beta3t | `aacd6c8` body stays with the headset, docs `abbe2e2` | [46199177979](https://github.com/tyronmiller55-spec/SpidyVR/actions/runs/46199177979) (`publish=false`, success) | `Spidy-0.8.7-na-beta3t-win64-abbe2e2.zip` | 18,600,293 | `54cba1c59f20c9ec30c866b634a3125fc3d7b3008531aefbdd422724146d6c4b` |
| beta3u | `0748f12` handoff polish, docs `eb2794b` | local `/workspace/spidy-local-build.sh beta3u` (no Actions) | `Spidy-0.8.7-na-beta3u-win64-eb2794b.zip` | 19,439,158 | `197fff0269c24d93efce8389c211686b7cdecb685adc27b83527d0135467759f` |
| beta3v | `55c2618` hanging-line pull stays on the arc, docs `a228ab7` | local `/workspace/spidy-local-build.sh beta3v` (no Actions) | `Spidy-0.8.7-na-beta3v-win64-a228ab7.zip` | 19,440,532 | `015c84bffe7923af59f27804d76776b20258ac96c29921c9bb8ba884eb118b4a` |
| beta3v2 | same game as beta3v (`55c2618`), SxS manifest `dd768a7`, docs `f5604e8` | local `/workspace/spidy-local-build.sh beta3v2` (no Actions) | `Spidy-0.8.7-na-beta3v2-win64-f5604e8.zip` | 19,440,484 | `a4098d2513ff8420c4564162e0548909455ecc7338824a83a57305758036b48a` |
| beta3w | hanging-line pull eases off `cdd42eb`, docs `901b039` | local `/workspace/spidy-local-build.sh beta3w` (no Actions) | `Spidy-0.8.7-na-beta3w-win64-901b039.zip` | 19,440,972 | `2c894812e65fb261f04fb4510f99b717710b39ce3d1d3bd9a645fd042db81a4f` |
| beta3x | mid-air view fights, T→G hold, predicted landing `712188e`, docs `2389c77` | local `/workspace/spidy-local-build.sh beta3x` (no Actions) | `Spidy-0.8.7-na-beta3x-win64-2389c77.zip` | 19,441,056 | `a0508f9d55a427fcfb09e616ffef412fbd6b91d7a545c49939e231b743016112` |
| beta4 (CURRENT) | official 0.8.8 + NA through beta3x, merge `48b6175`, Showtime/comfort vignette split `012cd83`, adopt-after-cut `2d8623e`, pack tip `4155d10` | [46312893113](https://github.com/tyronmiller55-spec/SpidyVR/actions/runs/46312893113) (`publish=false`, success) plus NativeAnimation [PR #9](https://github.com/tyronmiller55-spec/SpidyVR-NativeAnimation/pull/9) | `Spidy-0.8.8-na-beta4-win64-4155d10.zip` | 19,168,019 | `fd13031acb548ff55ee7195ecdb4478f881697cebddb518277c7f71835bbafc6` |
| beta4a (test, not CURRENT) | Unified polish `e2b695b` on `feat/088-na-polish` (point-jump teleport, landing hold, stuck point-jump wait, `beam:` telemetry) | local `/workspace/spidy-local-build.sh beta4a` (no Actions) | `Spidy-0.8.8-na-beta4a-win64-e2b695b.zip` | 19,496,683 | `6858611ac99a7c13c612b63d3a76353e76070e51e344723d2b2d68298e4329a3` |
| beta4b (test, not CURRENT) | Kicks/handstands `2d408b0` land touch, `26cf6aa` looser catch, `d80639f` kicks play out, on `feat/088-na-polish` | local `/workspace/spidy-local-build.sh beta4b` (no Actions) | `Spidy-0.8.8-na-beta4b-win64-d80639f.zip` | 19,499,368 | `116b5ba2b9474dc12cf48b3d73b9f830d2513c376652223350ffec35d19ba8e8` |
| beta4.5 (CURRENT) | Port of beta3y–aa onto beta4b on `feat/088-na-polish` (rev 33–35) plus the 80-char ASW help fix. Pack tip `161985f`. Version `0.8.8-na-beta4.5`. | [47539815828](https://github.com/tyronmiller55-spec/SpidyVR/actions/runs/47539815828) (`publish=false`, success) plus NativeAnimation [PR #10](https://github.com/tyronmiller55-spec/SpidyVR-NativeAnimation/pull/10) and [PR #11](https://github.com/tyronmiller55-spec/SpidyVR-NativeAnimation/pull/11) | `Spidy-0.8.8-na-beta4.5-win64-161985f.zip` | 18,672,971 | `a0fcf5be94809f7faade1b728d09aafb4d75c281f31fb4e33d96308caa233282` |
| beta4.5.1 (local test, not CURRENT) | stint-only eye rule `b614405` (a no-op under HYBRID), docs `22b7cd7`, on `fix/088-na-right-stick` | local (no Actions) | `Spidy-0.8.8-na-beta4.5.1-win64-22b7cd7.zip` (Drive test folder) | — | — |
| beta4.5.2 (local test, not CURRENT) | right-stick turn on tracked eyes (fix commit), docs commit = zip sha7, on `fix/088-na-right-stick` | local `tools/local-build.sh beta4.5.2` (no Actions) | `Spidy-0.8.8-na-beta4.5.2-win64-<sha7>.zip` (Drive test folder; SHA-256 in the session report) | — | — |

### 0.3 CURRENT release state

[tyronmiller55-spec/SpidyVR-NativeAnimation](https://github.com/tyronmiller55-spec/SpidyVR-NativeAnimation):
As of December 5, CURRENT is **0.8.8-na-beta4.5** (`161985f`) on `feat/088-na-polish` (the owner, t79u).
Tag **`CURRENT-NativeAnimationv0.8.8-beta4.5`** on main's merge `85e872c` ([PR #10](https://github.com/tyronmiller55-spec/SpidyVR-NativeAnimation/pull/10), [PR #11](https://github.com/tyronmiller55-spec/SpidyVR-NativeAnimation/pull/11)),
[release](https://github.com/tyronmiller55-spec/SpidyVR-NativeAnimation/releases/tag/CURRENT-NativeAnimationv0.8.8-beta4.5),
asset `Spidy-0.8.8-na-beta4.5-win64-161985f.zip` (SHA-256 `a0fcf5be94809f7faade1b728d09aafb4d75c281f31fb4e33d96308caa233282`,
18,672,971 bytes, CI [47539815828](https://github.com/tyronmiller55-spec/SpidyVR/actions/runs/47539815828)
with `publish=false`). The previous CURRENT was **0.8.8-na-beta4** (`4155d10`), merged by
[PR #9](https://github.com/tyronmiller55-spec/SpidyVR-NativeAnimation/pull/9)
(merge `0d0719d`), tag **`CURRENT-NativeAnimationv0.8.8-beta4`**,
[release](https://github.com/tyronmiller55-spec/SpidyVR-NativeAnimation/releases/tag/CURRENT-NativeAnimationv0.8.8-beta4),
asset `Spidy-0.8.8-na-beta4-win64-4155d10.zip` (SHA-256 `fd13031acb548ff55ee7195ecdb4478f881697cebddb518277c7f71835bbafc6`,
19,168,019 bytes, CI [46312893113](https://github.com/tyronmiller55-spec/SpidyVR/actions/runs/46312893113)
with `publish=false`); that release is retitled OLD and marked pre-release. Before that, **0.8.7-na-beta3p** (`b426479`), merged by
[PR #8](https://github.com/tyronmiller55-spec/SpidyVR-NativeAnimation/pull/8)
(merge `402506c`); that release is retitled OLD and marked pre-release, as is beta2. How it was
done (same as beta3p / beta2): a `publish/native-animation-<sha7>` branch from live main with the exact source tree minus
`.github/workflows/release.yml`, plus the publication README and provenance doc; a normal-merge PR; a release on
the merge commit marked Latest; the old release retitled "OLD — superseded by …" and pre-release; the repo
description names the CURRENT. Update CURRENT **only when the owner asks**. Draft Discord posts for beta4:
[plans/discord-beta4-posts.md](plans/discord-beta4-posts.md); the owner posts them himself.

### 0.4 Standing rules (all of them; break none without the owner's explicit words)

- **Owner sign-off (t141u):** no feature, visual, overlay, setting or behavior he did not explicitly ask for.
  Propose, then build only what he picks. Ask before any play-feel change.
- **A 👍 reaction is NOT approval** (nor a build choice). Only his words or a widget answer are.
- Push only to the fork `tyronmiller55-spec/SpidyVR`, as normal pushes: never force-push, never rewrite a branch.
- Never push to or open a PR on **IlyaMez/SpidyVR** unless asked. Never add or push to **SpidyVR-builds**. Leave
  fork PRs **#1** and **#2** alone.
- Never edit workflow files (the `gh` login lacks the `workflow` scope). CI always `publish=false`. No tags or
  releases unless asked; the release repo only for CURRENT, only when asked.
- Discord and any other message: **draft only**, never send as the owner.
- Each new feature: its own toggle, **ON by default**, **OFF = the previous build**, through one
  `movementDefaultsRevision` migration per build (now **28**). Crime Run is the exception: it ships OFF.
- One feature per commit (player-facing subject), plus one docs commit per build. Commit identity:
  `Spidy contributor <contributor@example.invalid>`. Unit tests for each feature (header + test, as
  `level_head_lock`).
- The headset heading is the only direction authority: **never write view yaw**. **The air belongs to SpidyVR.**
  Leave the wall jump and its sound as they are.
- Never invent offsets or addresses; cite `REFERENCE.md` / `VALIDATION.md`. Never modify the game folder.
- **Tell the owner not to press the launcher's Update button**: it installs official 0.8.8 over NA.
- Do not start until the owner asks: R2 enemy limb zones, trigger-squeeze cancel, tumble-roll, any IlyaMez PR.

### 0.5 The beta3q regression, the restore ini, and beta3r (what just happened)

On Nov 27 the owner tested beta3q (`a4bc15c`) and reported (t161u) that his head took too long to reseat, moved too
slowly to follow the body, and was off the body about half the time; nothing he set could fix it. He asked for his
settings back to last beta (beta3p).

**Logs** (still worth keeping): Drive folder **Dev - SpidyVR**
(`1u9SaL0KgE734pYvyMiDgXppe-kpfsaqw`), not Dev3. The usual listing URL in older notes
(`1nSJCrB69eluLQ5opnSrFoiua5KSBwWkp`) is a parent "Dev" folder of other work; look in **Dev - SpidyVR**. Downloaded
to `/workspace/drive-1127b` (may vanish with the box). Four sessions, all `0.8.7-na-beta3q` `a4bc15c` from
`C:\Games\Spidy-0.8.7-player-torso-a4bc15c`, 27 Nov 2026 Pacific: 17:54 short launch, 17:55 no headset, 17:56 first
play (~70 s), **17:59 the 687 s test** (`game-vr-20261127-175936-diag.log`). No `spidy_vr.ini`, start log, or
OVRServer files were uploaded.

**Cause:** Smooth view handoff's comfort cap (2 cm and 1° per frame, commit `1c0344c`) treated a 0.4 m rig/anchor
step (`anchorCut`) and a head-seat reseat (`seat`) as a handoff, so it also capped swings, zips, SpidyVR's air and
reseats (which already have their own 165 ms glide). What it held back piled up as an offset (up to 2 m). In the
17:59 session: 2,451 frames over 2 cm/1°; 986 detail lines said "the comfort cap held it"; 298 of those were more
than 0.6 s after the last switch, almost all "anchor jump", 259 in SpidyVR's air. Head-seat pull reports averaged
0.49 m off the neck over 10 s, worst 1.51 m. Full write-up: [plans/beta3q-regression-1127.md](plans/beta3q-regression-1127.md).

**Why his sliders did nothing:** he changed settings **142 times** (old Camera / Handoff / Head-seat rows) and they
applied live. He never changed `smooth_view_handoff` or its ini-only tunables (they stayed 1 / 300 / 150 / 20 mm /
1°). Body follows view did not move the view. The jump log only recorded this.

**Restore ini:** [plans/spidy_vr-beta3p-restore.ini](plans/spidy_vr-beta3p-restore.ini) (also
`/workspace/plans/spidy_vr-beta3p-restore.ini` on this box). It is his tab-only settings from the **start** of the
17:56 and 17:59 sessions (identical), before those 142 tweaks, with the three new switches **off** so beta3q/r plays
as beta3p: `body_follows_view=0`, `smooth_view_handoff=0`, `view_jump_log=0`, and `movement_defaults=28` (required,
or the next launch turns the switches back on). `animated_head=2` (FULL) is what both evening launches already had;
beta3p's shipped default is LEVEL.

**Path:** `%APPDATA%\Spidy\spidy_vr.ini`, which is Roaming and hidden by default:
`C:\Users\<you>\AppData\Roaming\Spidy\spidy_vr.ini` (`tabOnlyPath` in `src/game_xr.cpp`,
`apps/launcher/system.cpp`). In Explorer, paste `%APPDATA%\Spidy` into the address bar. If Windows says the folder
does not exist, the launcher has not saved on that Windows account yet: create a `Spidy` folder there and drop the
file in. Quit the game and the launcher first. Back up the existing ini. This is **not** in the game folder; never
edit the game folder. Do not press the launcher's Update button.

**The fix (beta3r, `1787c0a`, docs `8d09dce`):** the owner's widget t162s1012, "Fix it: cap only real landing
switches" (Option A). `view_step::capWindowBits` / `capWindow` include only a real handoff (owner switch, source
change, landing snap or place, blend or its end, latch, guard, or the first 0.6 s after a switch) — not `anchorCut`
or `seat`. Outside that window the view is left as it is and any leftover offset is dropped. The spring is
unchanged. No new setting, no revision bump (still 28). Off still equals beta3p. Checklist:
[NA_BETA3.md](NA_BETA3.md#beta3r-smooth-view-handoff-the-cap-only-on-a-real-landing-switch).

**He tested beta3r with `smooth_view_handoff=1`** (t164u: "I'll give this a whirl"; t66u: play is smooth with ASW off). He was told to flip
that one line in the restore ini (or the launcher row) and to keep `movement_defaults=28`. The other two beta3q
switches stay off unless he turns them on. `view_jump_log=1` helps confirm mid-air jumps are no longer "held by the
comfort cap." He was warned that when a switch ends, a leftover gap closes in one frame (should be a few
centimetres).

### 0.6 What to ask the owner after the beta3r test

Do not build a follow-up until he answers and signs off.

1. **Head on the body.** During swings, zips, wall runs and reseats, does the view stay on his neck? No more half-
   metre lag?
2. **Reseat.** Does the head sit back on the neck in its usual short glide (~165 ms), not a crawl?
3. **A pop after landing.** When a landing or jump switch ends, is there a small one-frame snap? (Known risk of
   dropping leftover offset.)
4. **Landings and jumps.** Does the handoff still glide, with no one-frame hop at the start of the switch?
5. **Body follows view.** Only if he turned that switch on: does he still never look behind the body on the ground,
   and does the left stick win?
6. **Jump log.** If `view_jump_log=1`, mid-swing / mid-zip `view jump:` lines should not say "the comfort cap held
   it" unless a real handoff is under way. Ask him to send the session logs to Drive (**Dev - SpidyVR**).
7. **Headset drops.** If Link drops again, ask for the game-vr logs **and** Oculus OVRServer logs
   (`%LOCALAPPDATA%\Oculus\OVRServer_P*.txt`, `OVRServerMgr*.txt` around each drop, plus the clock times).

### 0.7 beta3q settings (still in the build; revision 28)

Built from t158s981, plans [never-behind-body-1127.md](plans/never-behind-body-1127.md) (Option B) and
[handoff-blend-1127.md](plans/handoff-blend-1127.md) (O1 + O4). With all three switches off it plays as beta3p.
Defaults below are the *shipped* defaults (revision 28 turns each on once). The owner's restore ini has them off.

| `spidy_vr.ini` key | Shipped default | Range | Launcher row (Native Animation) |
| --- | --- | --- | --- |
| `body_follows_view` | 1 | 0/1 | Body follows view |
| `body_follow_fights` | 0 | 0/1 | Body follows in fights |
| `body_follow_soft_deg` | 60 | 20 to the hard line | ini only |
| `body_follow_soft_ms` | 400 | 0-3000 | ini only |
| `body_follow_hard_deg` | 100 | 60-170 | ini only |
| `smooth_view_handoff` | 1 (owner's test ini should be 1; restore file is 0) | 0/1 | Smooth view handoff |
| `smooth_view_handoff_ms` | 300 | 100-1000 | ini only |
| `smooth_view_handoff_speed_cm_s` | 150 | 20-1000 | ini only |
| `smooth_view_cap_mm` | 20 | 5-200 | ini only |
| `smooth_view_cap_cdeg` | 100 (1 degree) | 25-1000 | ini only |
| `view_jump_log` | 1 | 0/1 | ini only (logging only) |

Fixed (not settings): re-arm under 80 degrees, done under 12, drawn-body catch at 90 (eased 0.25 s); the cap's
handoff window is 0.6 s after a switch; a teleport over 3 m / 90 degrees passes through; the offset is held to
2 m / 60 degrees. After beta3r the cap does not apply to an anchor jump or a reseat, and a leftover offset is
dropped outside a real handoff.

Code map: `include/spidy/body_follow.hpp` (Follow, Catch, merged; test 46 checks), `include/spidy/view_step.hpp`
(Measure, Smoother, JumpLog, `capWindowBits` / `capWindow`, appliedNative, offHead; test 48 checks). In
`src/game_xr.cpp`: the Follow sits in the TURN-IN-PLACE block (it forces `view_yaw_lock::TurnInPlace`'s walk-stick
turn; no facing write), the Catch in the landing-body block (`native_body::setYieldTilt`, pose only, not while the
air spin owns it), and the measure + smoother + log just before "Slice C" (`hybridShown`), on the XR thread.

### 0.8 Open items (none started unless noted; each needs the owner's ask)

1. **beta3r headset report** (now): the questions in 0.6. Do not change the cap again until he answers.
2. **Headset disconnects:** still waiting on **Oculus OVRServer logs** around each drop (and game-vr logs if a
   drop happens on beta3r). beta3m showed the runtime's own stop sequence (FOCUSED->VISIBLE->SYNCHRONIZED->STOPPING,
   no LOSS_PENDING): most likely Link/USB/runtime. See [plans/handoff-blend-1127.md](plans/handoff-blend-1127.md)
   section 4. He was asked for beta3p logs earlier; the Nov 27 drop was the beta3q regression session, not a
   disconnect package.
3. **Kicks:** built and on, almost no hit proof (beta3f 0/26, beta3g 0/8, Nov 18 one hit). The owner said he would
   do a **kicks test on real thugs** next. Then proposals **S3** (ground stance), **S4** (wider cone for enemies
   behind), **S5** (animation pass 2) — all held until that test.
4. **Jump grunt:** wire the game sound `dab33491` as the jump grunt once movement is final (and turn the default
   sound trace off).
5. **SMPG-2, memory and 0.8.8 smoothness:** [plans/smoothness-memory-1126-findings.md](plans/smoothness-memory-1126-findings.md).
   Waiting on the 0.8.8 session's `game-vr-20261126-094136.json` / `-summary.json` and a 3-5 min session on the same
   swing route; low free RAM (10-12 of 15.5 GB in use before launch) affects both builds.
6. **Wall slide pose** (beta3o, `wall_slide_pose`): an approximation of the owner's picture; awaiting his headset
   verdict to tune the one pose table.
7. **Handstand point jump:** an open owner request with no build brief on file. Read `docs/HANDSTAND.md` and
   `docs/POINT_JUMP.md` and **ask him what he wants** before building anything.
8. **Wrist option C** (the wrist and elbow along the rope, from [plans/web-in-hand-1126.md](plans/web-in-hand-1126.md)):
   held by the owner; A and B shipped in beta3o.
9. **Audio clips:** 11 owner-made ElevenLabs jump sounds; waiting on him to trim, tag and say where each goes, then
   a bundled-playback build with its own toggle and a revision.
10. **Crime Run:** never played in a headset; checklist in `docs/CRIME_RUN.md`. Ships OFF.
11. **On hold until the owner asks:** R2 enemy limb zones; any IlyaMez PR (leg-control `6028730`, point-jump
    `6d752df` waited on Ilya's yes on Discord); trigger-squeeze cancel; tumble-roll.
12. Not built from the beta3p plan: Option B (dodge tilt) and C (animated-rotation reprojection).

### 0.9 Box paths (may vanish) and in-repo copies

- Repo: `/workspace/SpidyVR`. Linux tests: `/workspace/spidy-linux-tests`. Zips:
  `/workspace/animated-hybrid-build/`.
- Drive downloads of the Nov 27 sessions: `/workspace/drive-1127b`. Older logs: `/workspace/drive-1127a` and
  `drive-1126*`.
- Working plans on the box: `/workspace/plans/`. **In-repo copies (trust these if the box is empty):**
  [docs/plans/](plans/).
- This handoff: `docs/HANDOFF_NA.md` on `feat/087-next`; box mirror `/workspace/plans/HANDOFF-1128.md`.

---

## 1. Project overview

- **What:** the Native Animation (NA) line of SpidyVR (GPL-3.0), Ilya Mezerowsky's fan VR mod for Marvel's Spider-Man Remastered (PC). Insomniac's own animations drive the body on the ground; SpidyVR owns the air. Keep the Spidy launcher's identity and the credits to Ilya and upstream contributors.
- **Tester:** the owner ("SpidyVR Modder") on a **Meta Quest 3S** over **Meta Quest Link**.
- **Work repo:** [tyronmiller55-spec/SpidyVR](https://github.com/tyronmiller55-spec/SpidyVR). Current work branch: **`feat/088-na-polish`** (see section 0; CURRENT is 0.8.8-na-beta4.5). Do not rewrite `feat/087-next` (Dec 4 tip `24c98e9`, still on 0.8.7).
- **Remotes on the work box:** `fork` = `tyronmiller55-spec/SpidyVR` (push here only); `origin` = `IlyaMez/SpidyVR` (**fetch only, never push, never open a PR unless the owner explicitly asks**); `crimerun` = `tyronmiller55-spec/SpidyVR-CrimeRun` (reference only). There is no `SpidyVR-builds` remote in this checkout; **never add or push to `tyronmiller55-spec/SpidyVR-builds`**.
- **Release repo:** [tyronmiller55-spec/SpidyVR-NativeAnimation](https://github.com/tyronmiller55-spec/SpidyVR-NativeAnimation). **CURRENT** is **0.8.8-na-beta4.5** on `feat/088-na-polish` (the owner, Dec 5 t79u). The previous CURRENT was **0.8.8-na-beta4** at **`4155d1019f9e7d4350a76daae4f4929bc3cf9045`** (`4155d10`, Nov 29; the owner, t76u: "That's it. You did it. That's CURRENT, let's rebase to 0.8.8"). Tag `CURRENT-NativeAnimationv0.8.8-beta4` on main's merge `0d0719d` ([PR #9](https://github.com/tyronmiller55-spec/SpidyVR-NativeAnimation/pull/9)), [release](https://github.com/tyronmiller55-spec/SpidyVR-NativeAnimation/releases/tag/CURRENT-NativeAnimationv0.8.8-beta4), asset `Spidy-0.8.8-na-beta4-win64-4155d10.zip` (SHA-256 `fd13031acb548ff55ee7195ecdb4478f881697cebddb518277c7f71835bbafc6`, 19,168,019 bytes, verified from the CI artifact). beta3p (`b426479`, tag `CURRENT-NativeAnimationv0.8.7-beta3p`) is retitled OLD and marked pre-release. How it was done (same as beta3p / beta2): a `publish/native-animation-<sha7>` branch from live main with the exact source tree minus `.github/workflows/release.yml`, plus the publication README and provenance doc; a normal-merge PR; a release on the merge commit marked Latest; the old release retitled "OLD — superseded by …" and pre-release; the repo description names the CURRENT. Update CURRENT **only when the owner asks**.
- **Upstream official:** Ilya released **0.8.8** on Nov 25 at 12:49 AM Pacific time, commit **`cf0b2791bc335a49d17f999c999d61a6a11cf2c2`** (`cf0b279`, tag `v0.8.8`): first-time VR setup and a comfort vignette. It is **not** a known fix for the 1.210 crash and was **not** ported. The launcher's **Update** button is only a notice that 0.8.8 exists (our `kVersion` is still `0.8.7-na-beta3`). **Tell the owner not to press Update** — it would replace the NA folder with official 0.8.8.
- **`gh` on the box** is signed in as `tyronmiller55-spec`. The GitHub login lacks the `workflow` scope, so **never edit workflow files**.

---

## 2. Standing rules

Follow these unless the owner explicitly overrides one.

- **No additions without the owner's signoff (Nov 26, t141u).** Do not add any feature, visual, overlay, setting or behavior the owner did not explicitly ask for. Propose it and get the owner's signoff first. Example: the owner said the webs were hard to see, and a bot added THICK SWING LINE, a second bright white line along the swing web that he never asked for and found garish. It was removed in beta3n. See also [AGENTS.md](../AGENTS.md).
- Never push to upstream IlyaMez or open PRs there without an explicit ask.
- Never send Discord or other messages as the user. Draft them only.
- Never force-push or rewrite existing branches.
- Never change workflow files (the GitHub login lacks the `workflow` scope).
- Always run CI with `publish=false`.
- Push only to the fork (`tyronmiller55-spec/SpidyVR`). Never push to `SpidyVR-builds`.
- Update CURRENT only when the owner asks.
- Leave fork PRs **#1** ("Keep Native Animation preferences with 0.8.5 presets and pages", branch `native-animation-085-compat`) and **#2** ("Diagnostic: distinguish web-ball dispatch from projectile observations", branch `diagnostic/web-ball-outcomes`) alone.
- Ask before play-feel changes. Say what would change and that it is a feel change; the owner has been approving those freely when told.
- New features get their own toggle, **ON by default**, and **OFF must equal the previous build**. Every new default goes through a settings migration revision (`movementDefaultsRevision`). **Crime Run is the documented exception: it ships OFF by default**, per its own handoff. Ask the owner if they want that changed.
- The headset heading is the only direction authority; **never write view yaw**.
- The air belongs to SpidyVR.
- Leave the wall jump and its sound as they are.
- Never invent offsets or addresses; cite `REFERENCE.md` and `VALIDATION.md`.
- Never modify the game folder; reversible hooks only.
- One feature per commit, with player-facing subjects, and a docs commit per build.
- Zips go to the owner as chat attachments.
- Do-not-start until the owner asks: **R2** (enemy limb zones), **trigger-squeeze cancel**, **tumble-roll**, any **IlyaMez PR**, touching fork PRs #1 and #2, and updating CURRENT.
- Tell the user **not to press the launcher's Update button**.

---

## 3. Branches and tips

All of these are on `tyronmiller55-spec/SpidyVR`. Do not rewrite them.

| Branch | Tip | What it is |
| --- | --- | --- |
| **`feat/087-next`** (work branch) | `3baaecff595b30116e2c44243d7e1328de776363` (`3baaecf`) | Crime Run + polish + beta3i features + start-log diagnostics + GPU-start workarounds through beta3l |
| `feat/087-polish` | `5c1c74949644926864c44db51b16420ca9acff64` (`5c1c749`) | beta3h-polish. Never headset-tested before the Nov 25 crash wave |
| `feat/087-crime-run` | `70f3f8a3f7b0e3c6643e8a4c5c4f90df5ac71502` (`70f3f8a`) | Crime Run port onto beta3g. Packaged zip is from `1236723` (docs tip is one commit later) |
| `feat/087-beta3` | `1bb2aa612e36b35e24119c39f75e594d832df96a` (`1bb2aa6`) | Official 0.8.7 + NA beta3 through **beta3g** (`c488634`) plus the Nov 22 handoff docs |
| `community-build` | `fe981278c1ce52dfcb0e1ca3cf4532d30f707496` (`fe98127`) | Player-facing README. The Nov 24 docs fix names CURRENT as 0.8.7-na-beta2, not 0.8.6 |

**Last confirmed good headset play:** **beta3g** `c488634d48ca8e7b55cafb789298f5106591e758` on **Oculus 1.208.0** (36 extensions), before the morning of Nov 25.

### 3.1 Commits on `feat/087-crime-run` (`1bb2aa6..70f3f8a`)

| Sha | Subject |
| --- | --- |
| `3a83b3a` | Crime Run rules (core and tests) |
| `d5c3617` | Crime Run mode (off by default), phone app, pillars, HUD, launcher card |
| `e37ddb3` | Docs: how to play Crime Run |
| `1236723` | Docs: Crime Run port handoff |
| `70f3f8a` | Docs: port notes, CI, test zip |

### 3.2 Commits on `feat/087-polish` (`70f3f8a..5c1c749`)

| Sha | Subject |
| --- | --- |
| `d484a78` | A failed save of the SPIDY VR tab is tried again, not treated as saved |
| `5fdd221` | Crime Run's quit confirm no longer lapses during a pause or load |
| `bf041b3` | Crime Run does not ask the swing for enemies or ground while the game is paused |
| `85c8fc5` | The overlay keeps its aim marks and translucent vertices from frame to frame |
| `1c38d36` | Crime Run's score HUD is drawn without a heap allocation each eye |
| `a377618` | Tests: Crime Run stays off and a later 0 stays, matching the previous build |
| `5c1c749` | Docs: 0.8.7-na-beta3h-polish, missing beta3 banners, and Crime Run help |

### 3.3 Commits on `feat/087-next` after polish (`5c1c749..3baaecf`)

| Sha | Subject |
| --- | --- |
| `9198c87` | Closing the game window is no longer reported as a 0xC0000409 crash |
| `016f983` | A swing-kick flick that starts an air kick no longer looks like a missed kick in the log |
| `c302bf1` | A hand on its web closes on the line while the animation has the body |
| `095c6f5` | A punching hand closes into a fist while the animation has the body |
| `965ab55` | A held web leaves from inside the closed hand |
| `ba3ef8a` | A thicker swing line is easier to see in the headset |
| `02bd1e2` | Docs: 0.8.7-na-beta3i, web in hand, thick swing line, grip and fists |
| plus catalog/tab-layout commits `1181e45`, `3f27fe3`, `3c7bb41` | WEB GRIP / line rows on the in-game tab |
| `ef0696d` | VR start leaves a flushed step log if the headset session crashes |
| `e512fb7` | Docs: 0.8.7-na-beta3j-diag |
| `6fa2418` | The start log looks up its folder from a unique function address (MSVC fix) |
| `9967f31` | The GPU bridge starts before the headset goes focused (beta3k) |
| `990d384` | Docs: 0.8.7-na-beta3k |
| `c8e4fda` | The GPU bridge starts before the OpenXR session begins (beta3l) |
| `3baaecf` | Docs: 0.8.7-na-beta3l |
| `f141fab` | The VR thread gets a 16 MB stack (beta3m, the 0xC00000FD fix) |
| `9790ed0` | The eye-frame history lives on the heap (beta3m) |
| `41c8b27` | The VR start log names the VR thread's stack size (beta3m) |
| `19bebec` | Docs: 0.8.7-na-beta3m |
| `bbf763d` | The extra white line along the swing web is gone (beta3n) |
| `912988a` | Docs: no feature, visual or setting without the owner's signoff |
| `e11f17b` | Wall running is back: the stick at the wall runs a slide (beta3n) |
| `52a3c72` | A grip fling throws you off a wall in any direction (beta3n) |
| `c544f24` | Sticky palms (beta3n) |
| `51915aa` | Docs: 0.8.7-na-beta3n |
| `6250345` | Grip holds the handstand (beta3n) |
| `bd2065b` | Launcher: a stalled picture no longer blames Wi-Fi |
| `61f3c80` | Docs: beta3n's handstand and launcher text |
| `46d3589` | Wall slide pose (beta3o) |
| `29996b0` | Grip locks the wall jump; point jumps go through the grip (beta3o) |
| `bb9796e` | Web in hand: the held line starts in the fist's channel (beta3o) |
| `193ea31` | Rope grip (beta3o) |
| `7a68938` | Docs: 0.8.7-na-beta3o |
| `2a8dd95` | Smoothing clock fix (beta3p) |
| `186038c` | Level keeps him with you (beta3p) |
| `bbbac4e` | HEAD LEVEL is the default (beta3p) |
| `b426479` | Docs: 0.8.7-na-beta3p |
| `73ec6d1` | Body follows view (beta3q) |
| `5b6c662` | View jump log (beta3q) |
| `1c0344c` | Smooth view handoff (beta3q) |
| `a4bc15c` | Docs: 0.8.7-na-beta3q |
| (next) | Docs: handoff, Nov 27 |

---

## 4. Settings revision and toggles

`movementDefaultsRevision` is **28** (set at beta3q). It was 27 at beta3p, 26 at beta3o, 25 at beta3n, 24 at beta3i, 23 at beta3g / Crime Run / polish.

beta3q (revision 28), each **ON by default**, OFF = beta3p: `body_follows_view` (`body_follow.hpp`; tunables
`body_follow_soft_deg` 60, `body_follow_soft_ms` 400, `body_follow_hard_deg` 100; `body_follow_fights` ships OFF),
`smooth_view_handoff` (`view_step.hpp`; `smooth_view_handoff_ms` 300, `smooth_view_handoff_speed_cm_s` 150,
`smooth_view_cap_mm` 20, `smooth_view_cap_cdeg` 100) and `view_jump_log` (logging only, ini only). See
[NA_BETA3.md](NA_BETA3.md#beta3q-body-follows-view-smooth-view-handoff-the-view-jump-log).

beta3p (revision 27): `level_head_lock` — LEVEL KEEPS HIM WITH YOU (`level_head_lock.hpp`; game_xr's lockWanted /
fullLockGate / levelTurnGate, the HYBRID steering and HEADSET FIRST basis, `game_fp::levelHeadLock` and frameLevel;
launcher Native Animation group), **ON by default**, OFF = beta3o's LEVEL. `animated_head` defaults to 1 (LEVEL);
revision 27 turns a saved 2 (FULL) into 1 once. The smoothing clock fix (stereo_probe resolveScene: QPC, one step a
frame; game_fp's latch under an SRW lock) has no setting.

beta3o's switches, **ON by default** (revision 26 turns them on once). OFF plays like beta3n:

- `wall_slide_pose` — WALL SLIDE POSE (`leg_layers::wallSlidePose`, `Layer::wallSlide`; launcher Walls group). Visual. The pose is an approximation of the owner's picture (unreadable to the build): tune the one table.
- `wall_grip_jump_lock` — GRIP LOCKS THE WALL JUMP (`grip_jump.hpp`, game_xr before the controller frame; launcher Walls group). Point jumps go through (their chord is read first).
- `web_rope_grip` — ROPE GRIP (`HandPoseInput::ropeGrip`, `Targets::Hand::rope`, `native_body::setRopeGrip`; launcher Combat group). Fingers only.
- WEB IN HAND's held line now starts at `body::solvedFistChannel` (published as `OverlayTracking::holdLocal`, carried in `NativeEyeFrame::fistHold`), else the grip point; `webHoldPoint` (the knuckles) is no longer used for held lines. Option C (wrist/elbow along the rope) is held by the owner.

beta3n's switches, **ON by default** (revision 25 turns them on once), in the launcher's **Walls** group (Legs
page). OFF plays like beta3m. SpidyVR's own walls only (`include/spidy/wall_feel.hpp`):

- `wall_run_push` / `wall_run_blend_ms` (250) — WALL RUN PUSH. On a slide, the stick toward the wall blends into the stick's wall run. Root cause of the beta3e break: GRIP TO STICK's slide returned before the run in `Swing::wallMotion`.
- `wall_fling_any_way` — a grip fling off a wall leaves along the whole fling with 0.3 m/s out of the wall (was 2 m/s).
- `sticky_palms` / `sticky_palms_pct` (100) — open palms on the wall drag a slide, or stroke the body the other way of their sweep (1.3x).
- `handstand_grip_hold` — GRIP HOLDS THE HANDSTAND (`handstand.hpp` Params::gripHold, launcher Handstand group). A grip is the catch's intent (no arms-over-head test, tip-in reach 2.0 m) and locks the stance while held; release to push, leap or step out.
- The wall pieces reach the swing on `WallStickAsk` version 2 (flags bits 1-3, `runBlendMs`, `stickyPct`); version 1 is still taken.

beta3i's switches, **ON by default**, on the **NA · WEB SHOOTERS** tab and the Movement tab. OFF plays like beta3h / pre-beta3i:

- `animated_web_grip` — WEB GRIP. A hand closes on its attached web while the game's animation drives the body.
- `animated_punch_fists` — PUNCH FISTS. A punching hand balls into a fist (pose measured from the game's own model; no verified clip IDs).
- `web_hold_in_hand` — WEB IN HAND. A held web leaves from the closed fist (~15.5 cm ahead of `webShooter` / `webStart`, `fistAhead` in `game_punch.cpp`). A new shot still fires from the wrist shooter.
- `thick_swing_line` — THICK SWING LINE. **Removed in beta3n** (the owner: unasked, garish). Do not bring it back.

**Crime Run** stays **off by default**. Turn it on under Kicks & Combat; start a run from the fifth app on the phone (the siren). With it off, play should match the parent build.

AIR FISTS is an older setting and was not changed for the empty-fist / wrist-shooter issue.

---

## 5. Build, CI, and packaging

Work tree on the current box: **`/workspace/SpidyVR`** (not the older `/workspace/SpidyVR-NativeRun` path from the Nov 22 handoff; that tree is not the one in use here). Linux test binaries live in `/workspace/build-linux` and `/tmp/spidy-build`. Zig compilers are under `/workspace/zigcc`. CMake may need `-DCMAKE_MAKE_PROGRAM=/tmp/buildvenv/bin/ninja`. `zip` may be missing; package with Python `zipfile`.

```sh
# Always publish=false. Always -R the fork. Never the IlyaMez remote.
git push fork feat/087-next
gh workflow run Release --ref feat/087-next -f publish=false -R tyronmiller55-spec/SpidyVR
gh run list --workflow=Release --branch=feat/087-next -R tyronmiller55-spec/SpidyVR --limit 3
# Download the artifact, then re-zip the inner player folder:
#   Spidy-0.8.7-win64.zip/Spidy-0.8.7-player-torso-<sha7>/
# to /workspace/animated-hybrid-build/Spidy-0.8.7-na-<build>-win64-<sha7>.zip
# Archive root must be Spidy-0.8.7-player-torso-<sha7>/ (includes Spidy Launcher.exe).
```

CMake label: `SPIDY_VERSION_LABEL` in `CMakeLists.txt` (currently `${PROJECT_VERSION}-na-beta4.5`).

One feature per commit, then a docs commit for the build (usually a section in `docs/NA_BETA3.md`). Attach the zip in chat. Do not tag, publish, or announce on Discord (`publish=false` skips those steps).

---

## 6. Test zips (not CURRENT)

All under `/workspace/animated-hybrid-build/`. Send as chat attachments. Sizes are bytes.

| Zip | Commit | Bytes | SHA-256 | CI (`publish=false`) |
| --- | --- | --- | --- | --- |
| `Spidy-0.8.7-na-beta3g-crimerun-win64-1236723.zip` | `12367231e043a1b90ae0a65825773dbe2b159573` | 18,624,819 | `8c0e50bc1dfbd14f5acc40d2e6fd59b4b1d8bc1c53ac0fda7ba6503264ba94d3` | [45267015225](https://github.com/tyronmiller55-spec/SpidyVR/actions/runs/45267015225) |
| `Spidy-0.8.7-na-beta3h-polish-win64-5c1c749.zip` | `5c1c74949644926864c44db51b16420ca9acff64` | 18,623,413 | `576c6d805bc8238326f2fe177874fb44b903d2fe8a8be7d79b0c2e4c6f7027f1` | [45363229372](https://github.com/tyronmiller55-spec/SpidyVR/actions/runs/45363229372) |
| `Spidy-0.8.7-na-beta3i-win64-3c7bb41.zip` | `3c7bb41a359420c56a48c45ce0410df9bc9a23f7` | 18,568,121 | `7a060079b7f69409cc6b010bee83e5a695d8575099103427accfdb52799d4e2a` | [45667725953](https://github.com/tyronmiller55-spec/SpidyVR/actions/runs/45667725953) |
| `Spidy-0.8.7-na-beta3j-diag-win64-6fa2418.zip` | `6fa24188a08dcb001a1ba5b4908356e3cdf21cf0` | 18,571,153 | `56b42969e7d6b34eaa0eb65376df6a518e6f86375a701882491879da6f0ddc17` | [45692331969](https://github.com/tyronmiller55-spec/SpidyVR/actions/runs/45692331969) (earlier run [45691545896](https://github.com/tyronmiller55-spec/SpidyVR/actions/runs/45691545896) failed MSVC: `durableBegin` overload; fixed in `6fa2418`) |
| `Spidy-0.8.7-na-beta3k-win64-990d384.zip` | `990d38424ced73e7cbb8f9fbe8f052a4f1c548aa` | 18,630,515 | `8739baddfcd852e494bb30e3b89cfccd0bd57c22a3d5a43b8945d8a91b544b0f` | [45702108786](https://github.com/tyronmiller55-spec/SpidyVR/actions/runs/45702108786) |
| `Spidy-0.8.7-na-beta3l-win64-3baaecf.zip` | `3baaecff595b30116e2c44243d7e1328de776363` | 18,630,535 | `ed932f2c5cbc899e2760504f53366facbe12dbc96edbc4d8d657dcf43cd8c554` | [45716813398](https://github.com/tyronmiller55-spec/SpidyVR/actions/runs/45716813398) |

Install by extracting to a **new folder**. The player folder name is `Spidy-0.8.7-player-torso-<sha7>/`. Confirm the console line `build Spidy 0.8.7-na-beta3l (commit 3baaecf…)` and that path, not an older `…-990d384` folder.

Packaging notes also live at `/workspace/beta3i-notes.md` through `/workspace/beta3l-notes.md` and `/workspace/crime-run-port-notes.md`.

---

## 7. Key files and architecture

C++20 OpenXR / D3D12 mod, DLL injection, MinHook hooks. Do not invent addresses.

| Area | Where |
| --- | --- |
| VR session / frame loop / GPU-bridge start | `src/game_xr.cpp` (`run()`, `prepare()`), `src/xr_session.cpp` |
| Native GPU bridge (eye copies, Present hooks, throwaway 64px DXGI swapchain, command-list hooks) | `src/native_eye_gpu.cpp`, `include/spidy/native_eye_gpu.hpp` |
| Flushed VR-start log | `include/spidy/diag_log.hpp` (and its `.cpp`). Writes `spidy-vr-start.log` beside the stereo module: `reports\stereo-modules\<hash>\spidy-vr-start.log` |
| Hand poses (VR-owned body). Fist bend 83/95/63 from the game's own fist (`docs/VALIDATION.md`, `probe_game_body.py --fists`). No verified native grab/punch clip IDs | `include/spidy/hand_pose.hpp` |
| Punch / `fistAhead` (~15.5 cm) | `src/game_punch.cpp` |
| Swing rope layout | `include/spidy/swing_line.hpp` |
| Drawing the game's web mesh | `include/spidy/native_webs.hpp` |
| Walls: slide (GRIP TO STICK), wall run push, fling any way, sticky palms | `include/spidy/wall_slide.hpp`, `include/spidy/wall_feel.hpp`, `src/swing.cpp` (`wallMotion`, `wallRun`, `palmInputs`), `tests/wall_feel_tests.cpp` |
| Settings, revision, catalog | `include/spidy/vr_settings.hpp`, `src/vr_settings.cpp` |
| Launcher, exit-code wording, Update banner | `tools/run_game_vr.py` (around `crash_advice`; force-close `0xC0000409` is a non-bug, fixed in `9198c87`) |
| Minidump inspector (candidates, not an unwound stack) | `tools/inspect_minidump.py` |
| Crime Run | `docs/CRIME_RUN.md`, `docs/HANDOFF_CRIME_RUN.md` |

`native_gpu::start()` creates a command allocator, command list, Close, fence, then MinHook on Barrier / Reset / ExecuteCommandLists / EndQuery, then a throwaway swapchain to find DXGI Present/Present1. `wantScreen` stays gated on viewing. `submitCommands` calls `originalExecute` directly (not the hook). Present hooks have a `thread_local presenting` guard. `CreateThread` calls use stack size 0 (Windows default). The `submission` mutex is not recursive.

beta3k started this from `prepare()` after the first `xrBeginFrame` (even on `shouldRender=0`). That overflowed during **CreateCommandAllocator / CreateCommandList / Close / CreateFence**, before hooks were enabled. beta3l moved `native_gpu::start()` to just after `overlay.initialize()`, **before `xrBeginSession` and the first `xrWaitFrame`**. The start log now names each create call. Play is unchanged if the session starts. There is **no playable fallback that skips the GPU bridge** (the headset would get no eye images). A separate D3D12 device cannot copy the game's eye textures.

---

## 8. VR-start crash investigation (Nov 25–26)

All times below are **Pacific time (America/Los_Angeles)** on **Wednesday, November 25, 2026**, unless noted.

### 8.1 What changed in the environment

- **Meta Quest Link OpenXR** updated from **Oculus 1.208.0** (36 extensions) to **Oculus 1.210.0** (37 extensions) on the morning of Nov 25, between the last good session and the first crash. Runtime JSON: `C:\Program Files\Oculus\Support\oculus-runtime\oculus_openxr_64.json`. We enable only `XR_KHR_D3D12_enable`. The 37th *offered* extension is `XR_LOGITECH_mx_ink_stylus_interaction` (not enabled, not treated as the cause). `openxr-oculus-compatibility.dll` from Virtual Desktop Streamer is often loaded; we are not using VD as the runtime in these sessions.
- **NVIDIA** `nvwgf2umx.dll`: current driver dated **Nov 20, 2026, 4:26:03 PM PT**, size 92,958,720, checksum `0x5881b94`, `nvdmi.inf_amd64_7453e343317ef197`. A rollback to the previous driver (the 11:38 session) **still crashed**. The owner is back on the current Nov 20 driver; that is fine.
- Official Spidy **0.8.8** appeared overnight. The Update button is a notice only.

### 8.2 The crash family

- Exception **`0xC00000FD`** (`STATUS_STACK_OVERFLOW`) in **`nvwgf2umx.dll`**.
- Fault offsets seen on the same driver binary: **`+0x315331`** (morning sessions and the 2:41 / 2:43 PM beta3k dumps) and **`+0x396e7e`** (1:03 PM beta3j-diag dump). RIP/base vary with ASLR; e.g. afternoon beta3k dumps: RIP `0x7ffbac175331`, base `0x7ffbabe60000`.
- Typically ~3 seconds in, **0 headset submits**. RSP is often off the captured stack, so `inspect_minidump.py` returns **0 walk candidates** — no Spidy, OpenXR, or LibOVR frames. Do not invent a stack.
- A different older dump (Nov 21, beta3b, 22 minutes in) was a null-pointer read in the game, not this family. Force-close `0xC0000409` at exit is a **non-bug** (launcher wording).

### 8.3 Timeline of tests and builds

1. **beta3i** (`3c7bb41`) and then earlier NA builds all died the same way once 1.210 was in. First crashes ~10:57–11:02 AM, dumps in Drive **Dev3**. Not the new hand/line code: no web was out, no punch thrown, death before the first submitted frame.
2. NVIDIA rollback: **still crashed** (11:38 AM, same overflow, older driver).
3. A "beta3g" check was actually the **Crime Run port** `1236723` (same OpenXR start path as `c488634` with Crime Run off). Same death. That **clears later NA commits** as the unique cause.
4. **beta3j-diag** (`6fa2418`): same features as beta3i, plus a flushed start log. 1:03 PM session: frames 1–33 empty `xrEndFrame` ok; FOCUSED; frame 34 `xrBeginFrame` ok on first `shouldRender=1`; **no "Headset active"**; died in `native_gpu::start()` during `prepare()`. Dump: `+0x396e7e`.
5. **beta3k** (`990d384`): move GPU start to an earlier unfocused frame. **Failed.** Start log last line: **`GPU creating D3D12 lists`** after `xrBeginFrame` on frame 1 (`shouldRender=0`). No hook enable, no throwaway swapchain, no `GPU bridge started`, no FOCUSED. Sessions at 2:41:38 and 2:43:07 PM (folder `C:\Games\Spidy-0.8.7-player-torso-990d384`, stereo hash `838fc174…`). Dumps 2:41:56 and 2:43:22 PM, both `+0x315331`, threads 37628 and 35036. Consoles end "Game closed" with no exit-code line. The owner later attached these thinking they might be beta3l; they are not — they predate the beta3l zip (~3:00 PM).
6. **beta3l** (`3baaecf`): start the GPU bridge after the overlay is created, **before `xrBeginSession`**. Start log should show `GPU bridge started` *before* `begin session`. Shipped Nov 25 ~3:00 PM. On Nov 26 the owner said **"beta3l still breaks."** **No beta3l start log, session logs, or `.mdmp` have been received.** Confirm the install path is `…-player-torso-3baaecf`, not `…-990d384`, before treating that report as a failed workaround.

Public search did not turn up a matching Meta 1.210 / OpenXR / D3D12 / NVIDIA stack-overflow note.

### 8.4 Hypotheses not yet tried (or not yet evidenced)

- **beta3l actually failed after the pre-session move** — unknown until a start log names the last step (a later create call, hook enable, throwaway swapchain, first `xrBeginFrame`, first submit, etc.).
- Hook re-entrancy or a small `CreateThread` stack — **ruled out for the beta3k death** (hooks never enabled). Could matter if beta3l dies later.
- Mid-frame `CreateCommandList` was the whole story — beta3l tests that; we do not have the result on disk.
- Official 0.8.7 / 0.8.8 also crash on Link 1.210 (our GPU bridge vs Ilya's start path).
- Link 1.210 only; VD or SteamVR as the OpenXR runtime would work.
- A Meta PTC / 1.208 rollback would restore play without a code change.

---

### 8.5 Status, Nov 28: smooth play, and ASW off

The owner (t66u): "I got it working smoothly, it seems like ASW needs to be off in Meta Link." Logs pulled from
Dev3 into `/workspace/logs-asw/` (newest files dated Nov 27–28; the Nov 25 crash dumps were not re-downloaded).

| Session (Pacific) | Build | Result |
| --- | --- | --- |
| Nov 27, 5:54 PM | beta3q `a4bc15c` | Link dropped before VR (`XR_ERROR_FORM_FACTOR_UNAVAILABLE`) |
| Nov 27, 5:55 PM | (no session) | No headset found |
| Nov 27, 5:56 PM | beta3q `a4bc15c` | ~70 s, FOCUSED, first submit, up to 90 fps, Game closed |
| Nov 27, 5:59 PM | beta3q `a4bc15c` | ~12.1 min, GPU bridge before begin session, first submit at 2.64 s, median ~71 fps, clean "Stopping VR" close |
| Nov 28, 11:58 AM | **beta3r `8d09dce`** (folder `…-player-torso-8d09dce`, not beta3l `3baaecf`) | ~50.2 min, Oculus 1.210.0, 16 MB VR-thread stack in the start log, `GPU bridge started` at 0.86 s **before** `begin session` at 1.23 s, FOCUSED at 1.40 s, first submit at 2.33 s, then later focus/submit cycles (menus/loads). Median **72.0 fps** (mean 71.6, min 48.7 on a 5 s sample). Game log: user quit. Launcher: `0xC0000409` (non-crash). |

**ASW is not visible in any of these logs** (console, diag, game, start log). We cannot prove from the files that
ASW-on caused the Nov 25 `0xC00000FD` crashes, and those crash logs also never mentioned ASW. Treat the owner's
report as the evidence that ASW should be **Disabled** for smooth Link 1.210 play. The official switch is Oculus
Debug Tool, Service → **(PC) Asynchronous Spacewarp** = `Disabled` (Meta's PC debug-tool docs, updated Sep 28
2026). Typical install path on this machine's runtime layout: `C:\Program Files\Oculus\Support\oculus-diagnostics\OculusDebugTool.exe`; Meta also documents `C:\Program Files\Meta Horizon\Support\oculus-diagnostics\OculusDebugTool.exe`. Restart the Oculus service after changing it if the setting does not take. There is no verified OpenXR query or registry read in this project for ASW state — do not invent one.

## 9. Ranked next steps

**Status, Dec 5:** **0.8.8-na-beta4.5** is CURRENT (the owner, t79u). Details are in [NA_BETA4.5.md](NA_BETA4.5.md). The kick playtest near thugs (option 3) is still a play session, not new feel code. Discord drafts only: [plans/discord-beta4.5-posts.md](plans/discord-beta4.5-posts.md).

**Status, Nov 28 (later evening):** **beta3s** is the t67u Unified handoff rework (revision 29, on; off equals
beta3r) plus the approved ASW advice line (launcher, start log, start console, NA HELP; advice only). CURRENT is
unchanged. Next: the owner tests the zip (checklist in [NA_BETA3.md](NA_BETA3.md#beta3s-unified-handoff-and-asw-advice));
send residual log lines from a jump, a swing, a landing and a mid-air move.

**Status, Nov 28 (evening):** the owner (t66u) played **beta3r `8d09dce`** for ~50 minutes on Link 1.210 and closed
normally. He reports play is smooth when **ASW is off** in Meta Quest Link. Logs are in `/workspace/logs-asw/`
and section 8.5. There is no ASW state in the files; do not invent a detector. Player docs now tell Link users
how to disable ASW in Oculus Debug Tool. The launcher / start-log advice line shipped in beta3s.

**Status, Nov 28 (afternoon):** this handoff. The owner (t164u) is testing beta3r with `smooth_view_handoff=1`. Wait
for further play-feel reports (section 0.6) before any feel change.

**Status, Nov 28 (early morning):** beta3r is the owner's t162s1012 fix: the smooth view handoff cap holds only a real landing
switch, never a swing, zip, reseat or SpidyVR's air (test zip, CI publish=false). No new setting.

**Status, Nov 27:** beta3q builds the owner's t158s981 answer: body follows view, smooth view handoff with the
comfort cap, and the view jump log, as a test zip (CI publish=false).

**Status, Nov 26 (evening):** beta3p builds the owner's t151u answer: Option A of
[plans/level-head-cohesion-1126.md](plans/level-head-cohesion-1126.md) (Level keeps him with you), HEAD LEVEL as the default and the smoothing clock
fix, as a test zip (CI publish=false). Options B (dodge tilt) and C (animated-rotation reprojection) are not built.

**Status, Nov 26 (later):** beta3o adds the owner's t147u-t149u (above): the wall slide pose, the grip jump lock,
the held line in the fist and the rope grip, built as a test zip (CI publish=false).

**Status, Nov 26:** beta3m fixed the crash (the owner: "No MDMP, game ran fine"). beta3n adds the owner's t141u and
t146u requests (above) and is built as a test zip (CI publish=false). The numbered list below is the **Nov 26 crash plan, kept for history only.**
Do not ask for a beta3l (`3baaecf`) retest: later builds already played on 1.210 (beta3m+, and the Nov 27–28
sessions in section 8.5).

1. **Get beta3l evidence first.** Ask the owner to install `Spidy-0.8.7-na-beta3l-win64-3baaecf.zip`, launch the **`3baaecf`** folder, not press Update, and if it dies, send the usual logs, `spidy-vr-start.log` from `reports\stereo-modules\<hash>\`, and a new `.mdmp`. Confirm the console build line. The last start-log line decides the next code change. Do not guess a beta3m without that.
2. **Bisect the runtime vs our code.** Ask the owner to run **official 0.8.7** and/or **official 0.8.8** once on the same Link 1.210 + current NVIDIA driver (in a separate folder; do not use Update to overwrite NA). If official also dies, this is a Meta 1.210 / NVIDIA interop bug and a workaround or a runtime rollback is the path. If official runs, diff Ilya's start path (`cf0b279`) against ours and match the safe parts.
3. **Try Virtual Desktop or SteamVR** as the OpenXR runtime (leave Link installed). If those play, that confirms Link 1.210 as the trigger and gives the owner a way to play NA in the meantime.
4. **Meta Link 1.208 rollback or PTC opt-out**, if the owner is willing. Last known-good combination was beta3g + 1.208.
5. **Only after a beta3l start log names the dying call**, consider code changes such as:
   - creating the command lists on a dedicated thread with a large stack;
   - deferring remaining start steps (hook enable, throwaway swapchain) until after `xrEndFrame` of N empty frames, never mid-`xrBeginFrame`;
   - skipping only the throwaway Present-hook swapchain if that is the last line (headset copies do not require it);
   - matching any safer official 0.8.8 start-order difference.
   Creating lists on a **separate D3D12 device** is probably not viable for eye copies (wrong device). There is no playable "skip the whole GPU bridge" mode.

---

## 10. Pending, deferred, and Drive

### Pending

- **Audio:** 11 ElevenLabs jump sounds, owner-made on a paid account, to ship with the mod. Waiting on the owner to trim, tag, and say where each goes. Then design playback (bundled files), with a toggle ON by default and a new migration revision.
- **beta3l crash evidence:** stale. The Nov 25 overflow was treated as fixed in beta3m; Nov 27–28 logs show long
  healthy beta3q/r sessions on Link 1.210 (section 8.5). No `.mdmp` in that batch.
- **Crime Run** has not been played in a headset yet. A checklist is in `docs/CRIME_RUN.md`. Hold Crime Run play-feel and death/mission/load policy until that happens.
- **Launcher ASW advice** (shipped in beta3s, the owner approved in t67u): when the OpenXR runtime is Oculus, print one start-log / console
  line telling Link players to set (PC) Asynchronous Spacewarp to Disabled in Oculus Debug Tool if VR crashes at
  start or the picture warps. No auto-disable, no new setting, no play-feel change.
- **beta4.5 CURRENT:** see section 0 and [NA_BETA4.5.md](NA_BETA4.5.md). The beta4b playtest (option 3, kicks near thugs) is still open.
  unless he asks. Option 3 (kick playtest near thugs) is for that session; no further kick feel code until
  he reports hits and misses.

### Feel proposals (ask first; several were held for kick-on-thug logs)

- **S4.** Wider kick lock-on cone when the target is behind the player. Held: Dev2 had 8 kicks, 0 hits, no enemy in range.
- **S5.** Kick animation pass 2. Held for the same reason.
- **S6.** Double-tap A while upside down: 11 worked in Dev2, a few looked off. Needs a headset report.

Airborne kick flicks while not swinging already start an air kick; the old "refused" log line was wording only (`016f983`). No play-feel change required there.

### Google Drive (connector is connected)

The owner uploads logs here. Listing/download may need the Drive tools; some folders needed sign-in until the owner connected Drive.

| Folder | Id | What |
| --- | --- | --- |
| **Dev - SpidyVR** (use this) | `1u9SaL0KgE734pYvyMiDgXppe-kpfsaqw` | Current log drop. Nov 27 beta3q sessions (`game-vr-20261127-175936` and earlier that evening) landed here. Also older Dev2-era logs. Search by folder id, not the name "Dev". |
| Dev3 | `1mbsV8vQkAPf2R80pZolysPyB1MJXvmLA` | Nov 25 morning crash logs and dumps (beta3i / Crime Run port). The Nov 26 100519 beta3m session was here (`/workspace/drive-1127a`). On Nov 28 the owner also dropped the beta3r (`8d09dce`) ~50 min session and earlier Nov 27 beta3q files here (`/workspace/logs-asw/`). |
| "Dev" (parent, mixed) | `1nSJCrB69eluLQ5opnSrFoiua5KSBwWkp` | Older handoff listing URL. As of Nov 27 this folder also holds unrelated art (DOTH etc.), not the latest SpidyVR logs. Do not assume new `game-vr-` files are here. |

Attachments on this box sometimes appear late; `Path.exists()` on the exact hash path can succeed before `iterdir()` lists them. Copy into `/workspace` and parse. Chat dumps: `/home/box/agent-data/agents/<agent-id>/attachments/`.

### Notes for the new assistant

- Confirm every headset test's **folder sha7 and version label** before attributing a crash to a build. The 2:41–2:43 PM "How about now?" batch was still beta3k `990d384`.
- Do not push to `origin` (IlyaMez). Do not force-push. Do not touch CURRENT. Do not edit workflows.
- Discord: draft only.
- This document's box copy is `/workspace/plans/HANDOFF-1128.md` (older: `/workspace/plans/HANDOFF-1127.md`, `/workspace/SPIDYVR_NA_HANDOFF.md`). The in-repo copy is `docs/HANDOFF_NA.md` on `feat/087-next`.
