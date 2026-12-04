# Deep polish report, Dec 4 2026 (feat/087-next at 0e0f64d, beta3y)

The owner (t168u): "while I test, do a deep polish report, then pass to clean things up across the app."
This began as the **report only**. The class-A cleanup and the five signed-off class-B items (t168s1053)
landed in **0.8.7-na-beta3z**. The original findings are kept below; the cleanup status follows the A/B split.

**Classes**

- **A**: safe hygiene. No change to play, look, settings or behavior.
- **B**: changes play-feel, visuals, settings or behavior. Needs the owner's sign-off before it is done.

**Summary.** 23 findings: **15 A**, **8 B**. The two that matter most are both B, because they touch the
owner's own settings and view:

1. **The beta3p restore ini is out of date.** It still says `movement_defaults=28`. On beta3y the migration
   then runs revisions 29 and 30, which turn **Unified handoff** and **Turn off ASW** on. It also has no
   `unified_handoff` key, and that key defaults to on. So if SeatDev2 uses the file as written, he does not get
   beta3p play back.
2. **The view_step test fails, and the code disagrees with its own test.** After a 1 m anchor jump the travel
   reference adopts the jump (1 m), so the next ordinary 2 cm frame reads as another jump of about 0.98 m. Under
   Unified handoff, the tracked-eye hold acts on that leftover, so this can move the drawn eyes.

The rest is documentation drift (revision 28 vs 30, build lists that stop at beta3u/beta3x), stale 0.8.5 text in the
player zip, ASW wording that still says "advice only", a few duplicated checks, and small repo/packaging strays.

## Prioritized findings

| # | Pri | Class | Where | What's wrong | Proposed cleanup | Effort |
| --- | --- | --- | --- | --- | --- | --- |
| 1 | P1 | **B** | `docs/plans/spidy_vr-beta3p-restore.ini:7,381`; `src/vr_settings.cpp:3757,3764` | Restore ini keeps `movement_defaults=28` and has no `unified_handoff` / `turn_off_asw`. Seen 28 → revision 29 sets `unifiedHandoff = true`, revision 30 sets `turnOffAsw = true`; the missing `unified_handoff` key also defaults to on. The owner's beta3p settings are not restored. | Refresh the restore ini: add `unified_handoff=0`, `turn_off_asw=0`, set `movement_defaults=30`, fix the header comment. Or replace it with a "current restore" file. | S |
| 2 | P1 | **B** | `include/spidy/view_step.hpp:159-205`; `tests/view_step_tests.cpp:122-126`; used at `src/game_xr.cpp:14143` | Pre-existing failure (same on beta3x `2389c77`): "the frame after a 1 m cut is ordinary travel, not another jump". The beta3x change (712188e) adopts the anchor step that actually happened, jump included, so the next 2 cm step differs from a 1 m reference by ~0.98 m > `anchorCutM` 0.4 m: another cut, ~0.98 m leftover. Unified handoff's tracked-eye hold subtracts that leftover from the shown eyes. The test was added in the same commit and expects the opposite. | Decide with the owner which is intended: the pendulum case (keep adopting the real step) or the one-frame teleport case (the test). If the test: adopt only when the step continues, or cap the reference. Add a pendulum-swing test either way. | M |
| 3 | P1 | A | `docs/HANDOFF_NA.md:164,183` | The handoff tells the next assistant to keep `movement_defaults=28` in the restore ini, which now causes finding 1. | Say revision **30**, and that the restore ini needs the two later switches written as 0. | S |
| 4 | P2 | A | `tools/run_game_vr.py:494-497,503`; `src/game_xr.cpp:1267-1272`; `apps/launcher/ui.cpp:3625` | Start console and `spidy-vr-start.log` still print "This is advice only; the game does not change that setting" before (console) or beside (start log) the beta3y step that runs OculusDebugToolCLI. The owner may read that as "ASW was not touched". | Make the advice line depend on the switch: when on, say "Turn off ASW (Quest Link) is on; see the ASW: line". Keep today's text when off. Log text only. | S |
| 5 | P2 | A | `docs/HANDOFF_NA.md:31,126,403` and builds table `84-98`; `docs/HANDOFF_NA.md:188` (0.6) | Section 0 opens with the Dec 4 beta3y update, then "The newest build is 0.8.7-na-beta3x". Standing rules and section 4 say `movementDefaultsRevision` is **28** (it is 30). Builds table ends at beta3x. 0.6 still asks the beta3r questions. | Update to beta3y / revision 30, add beta3y to the table, mark 0.6 as history. | S |
| 6 | P2 | A | `README.md:58` | README's build list stops at **beta3u**; beta3v, v2, w, x, y are missing (only the troubleshooting ASW row names beta3y). | Add short beta3v–beta3y entries, newest first, as the earlier ones are written. | S |
| 7 | P2 | A | `docs/NA_VS_SPIDYVR.md:27-29`; `include/spidy/na_help.hpp:140-141` | Players' comparison says **Smooth view handoff** "glides out what's left, never more than 2 cm or 1 degree a frame", with no word that Unified handoff (on by default since beta3s) idles it, or that beta3r limits the cap to real landing switches. NA HELP has two ASW lines, (3) manual and (4) the switch. | Reword to say Unified handoff is the default and Smooth view handoff works when it is off. Merge the two ASW lines if they fit the 80-char column. In-game help text is player-visible: show the owner the wording. | S |
| 8 | P2 | A | `docs/PLAYERS.md:171-178` (zip `README.txt`) | The UPDATES section explains "Update now" with no warning that it installs official Spidy (0.8.8) over NA. The launcher's About page has the warning (`apps/launcher/ui.cpp:4369`). | Add the same warning to the UPDATES section. Text only. | S |
| 9 | P3 | A | `docs/PLAYERS.md:1-14` (zip `README.txt`); `tools/package.ps1:61-75` | The player zip's `README.txt` opens with three 0.8.5 banners ("NEW FEEDBACK + CANCEL FOLLOW-UP PLAYTEST", "0.8.5 compatibility playtest"). `ACTION_FRAME_BUILD.txt`, written by `package.ps1`, is titled "ARM FEEDBACK CONSUMERS PLAYTEST". Four 0.8.5 playtest files ship in the zip root. | Move the 0.8.5 banners under a "History" heading; retitle `ACTION_FRAME_BUILD.txt` to the NA beta label. Dropping the old playtest files changes the zip layout: ask first. | S |
| 10 | P3 | A | `docs/HANDOFF_NA.md:77`; `docs/DEVELOPMENT-local-build.md:7,39` | Both say the player zip has **89 files**; beta3y has **90** (`tools/asw_off.py` added). | Say "89 before beta3y, 90 from beta3y". | S |
| 11 | P3 | A | `/workspace/spidy-local-build.sh` (outside the repo) | The local build driver lives only on the box and was already lost once when the box was replaced. `docs/DEVELOPMENT-local-build.md` describes it but does not contain it, nor the Dec 4 pitfalls (WinRT/weakreference.h case symlinks, `INCLUDE` for llvm-rc, re-applying the `-MD`→`-MT` patch after every configure). | Commit the script as `tools/local-build.sh` and list those pitfalls in the doc. | M |
| 12 | P3 | **B** | `apps/launcher/ui.cpp:3599-3607`; `tools/asw_off.py:42-44`; `include/spidy/xr_connect.hpp:155-159` | Three "is this Meta?" checks disagree. Launcher: name or manifest contains "oculus"/"meta" (any case). Python: "oculus"/"meta quest"/"meta horizon" in name or manifest. C++: name contains "Oculus"/"Meta" (**case-sensitive**, no manifest). A runtime named e.g. "meta xr" could get the launcher advice but not the tool, or the reverse. | Unify on one rule per language, with tests. Could change when the ASW step or advice runs. | S |
| 13 | P3 | **B** | `tools/asw_off.py:207-215`; `src/game_xr.cpp:1275-1294` | `%APPDATA%\Spidy\asw-launch.txt` has no time stamp. It is deleted only for non-Meta sessions. If the session script dies before the ASW step, the stereo module logs the **previous** launch's ASW result as this launch's. | Write the time (or the launch id) into the sidecar and have the log say it is from an earlier launch, or delete it at the start of the session. Changes log content. | S |
| 14 | P3 | A | `docs/HANDOFF_NA.md`, `docs/NA_BETA3.md` | The known `view_step` failure is not written down anywhere, so the next assistant may chase it as new. | Record it: which check, that it predates beta3y, and that the fix is finding 2 (needs sign-off). | S |
| 15 | P3 | **B** | `src/vr_settings.cpp:3169`; `include/spidy/vr_settings.hpp:489`; `docs/LEG_HOLD.md:28` | `leg_double_tap_ms` is read, clamped and saved, but unused since the November 10 double tap was removed. | Keep reading it (old files) but mark it "unused" in the settings comment; or drop it. Dropping a key the owner may have in his ini is a settings change. | S |
| 16 | P3 | A | `src/game_xr.cpp:3330,4027,4145` | Three copies of the "blockedBy" gate chain (point jump, sidestep, flip/spin). The shared prefix is the same; later reasons differ (crawl flags, web held). | Pull the shared prefix into one helper that returns the reason. Behavior identical only if the order and reasons stay the same; add a test. | M |
| 17 | P4 | A | `src/game_xr.cpp:4015,4103,4887` | Three `TODO` comments for sidestep and handstand sounds and the jump grunt; these are open items (handoff 0.8 #4), not code to do. | Leave, or point each to the open-item list. | S |
| 18 | P4 | A | `src/game_xr.cpp` (120 lines with decimal float literals, 1 mention of REFERENCE.md); `include/spidy/view_step.hpp:34,229-231` | Many tuning numbers carry no REFERENCE.md / VALIDATION.md citation (e.g. `anchorCutM = .4f`, `teleportM = 3.f` in two headers, `windowSeconds = .6f`). Values unchanged. | Add citations where a doc records the number; list the uncited ones. Do not change values. | M |
| 19 | P4 | A | `test logs/` (4 files, 84 KB; added in `eacd754`, Oct 8) | Committed lock file `vr-launcher.lock`, `desktop-view-before-vr.json` and two probe DLLs; nothing in the repo references them. | Remove from the repo and ignore `*.lock` (deleting repo files: confirm). | S |
| 20 | P4 | A | `include/spidy/view_step.hpp:229`, `include/spidy/unified_handoff.hpp:35` | The same 3 m teleport threshold is defined twice. | Share one constant. | S |
| 21 | P4 | **B** | `apps/launcher/ui.cpp:2016-2025` | "Retired (no effect in Hybrid)" folds four legacy rows (Air, Only, Steering, Air spin). The label says Hybrid only, so outside Hybrid they may still do something, which is unclear to the player. | Clarify the label, or hide the rows. A label/visibility change in the launcher: ask. | S |
| 22 | P4 | **B** | `tools/asw_off.py:168-170` | On a 10 s timeout the tool is reported "stopped", but `subprocess.run` kills only the CLI process; a child Oculus Debug Tool process could be left running. Not verified. | Check, and if so kill the process tree on timeout. Behavior of the launch step. | S |
| 23 | P4 | **B** | `apps/launcher/ui.cpp:1331-1332` (Play tab update bar); `docs/PLAYERS.md:174` | The update bar offers "Update now" with no warning beside it; the warning is only on About. | Add a short warning next to the button. The launcher look changes, so ask. | S |

## A vs B split

**A: safe hygiene (15):** 3, 4, 5, 6, 7, 8, 9, 10, 11, 14, 16, 17, 18, 19, 20.

**B: needs the owner's sign-off (8):** 1, 2, 12, 13, 15, 21, 22, 23.

### Top A (safe hygiene)

- **3** Handoff still says keep `movement_defaults=28` for the restore ini (`docs/HANDOFF_NA.md:164,183`).
- **4** "Advice only; the game does not change that setting" still printed on the console and start log (`tools/run_game_vr.py:496`, `src/game_xr.cpp:1271`).
- **5** Handoff: newest build "beta3x", revision "28", builds table ends at beta3x (`docs/HANDOFF_NA.md:31,126,403,84-98`).
- **6** README build list stops at beta3u (`README.md:58`).
- **8** PLAYERS UPDATES section lacks the warning that Update installs official Spidy over NA (`docs/PLAYERS.md:171-178`).

### Top B (needs sign-off)

- **1** Restore ini at revision 28 turns Unified handoff and Turn off ASW back on (`docs/plans/spidy_vr-beta3p-restore.ini:381`).
- **2** view_step: frame after a 1 m anchor jump is read as another jump; tracked-eye hold can move the eyes (`include/spidy/view_step.hpp:204-205`, `tests/view_step_tests.cpp:126`).
- **12** Three different "is this Meta?" checks (`apps/launcher/ui.cpp:3599`, `tools/asw_off.py:42`, `include/spidy/xr_connect.hpp:155`).
- **13** ASW sidecar can carry a previous launch's result (`tools/asw_off.py:207-215`).
- **15** `leg_double_tap_ms` read but unused (`src/vr_settings.cpp:3169`).


## Cleanup status (Dec 4, beta3z)

The owner signed off on B#1, B#2, B#12, B#13 and B#15 (widget t168s1053) and asked for a build (t169u).
Those five and the class-A pass are in 0.8.7-na-beta3z. Settings revision is still 30.

**A done:** 3, 4, 5, 6, 8, 9, 10, 11, 14, 17, 18, 19, 20, and the `docs/NA_VS_SPIDYVR.md` part of 7.
#9 moved the 0.8.5 banners under History and retitled `ACTION_FRAME_BUILD.txt`; the old playtest files were kept (dropping them would change the zip layout).

**A skipped:**
- **#7 (in-game NA HELP):** `include/spidy/na_help.hpp` was left alone. In-game help is player-visible; the report said to show the owner the wording first.
- **#16 (`blockedBy` helper):** the three gate chains are not identical (prompt A vs A|B, different later reasons). A shared helper could change which moves are blocked.

**B done (t168s1053):** 1 (restore ini), 2 (view_step after a 1 m cut), 12 (one Meta check), 13 (ASW result stamp), 15 (`leg_double_tap_ms` removed).

**B left (no sign-off):** 21 (retired-rows label), 22 (ASW timeout process tree), 23 (Update warning beside the Play tab button).

## Not checked

- No full test pass, no rebuilds. Only `spidy_view_step_tests` was run (1 failure, the known one).
- Session logs from the owner's beta3y test were not available; log-spam findings are from code reading only.
- The ASW step itself is still untested on the owner's PC.
