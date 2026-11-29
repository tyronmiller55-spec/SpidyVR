# beta3q regression (27 Nov 2026, Pacific): head off the body, reseat too slow

The owner (t161u): "my head takes too long to reseat and moves way too slow to even follow the body, and nothing I set could fix it. This update completely broke the head and body connection. Half of the time my head wasn't even on my body." He asked to find out what happened and to return his settings to last beta (beta3p). **Do not build or push a fix until he signs off.**

## Logs

Found in Drive folder **Dev - SpidyVR** (`1u9SaL0KgE734pYvyMiDgXppe-kpfsaqw`), not Dev3. Downloaded to `/workspace/drive-1127b`. All four sessions are **0.8.7-na-beta3q** (`a4bc15c`), from `C:\Games\Spidy-0.8.7-player-torso-a4bc15c`, on 27 Nov 2026 (filenames are the PC's local time, Pacific):

| Session | What |
| --- | --- |
| 17:54:43 | Short launch, almost no gameplay. |
| 17:55:57 | No headset (Link/VD not running). |
| 17:56:14 | First play, ~70 s. Comfort cap already holding a 0.507 m jump to 0.020 m. Start settings identical to the long session. |
| 17:59:36 | The test. **687 s** (~11.5 min). 39,826 diag lines. This is the evidence. |

Not in Drive: `spidy_vr.ini`, `spidy-vr-start.log`, or any Oculus `OVRServer` log. The raw 161 MB `game-vr-20261127-175936.json` was not downloaded; the diag, console and summary were enough.

## Root cause

**Smooth view handoff's comfort cap (commit `1c0344c`) is holding the shown view to 2 cm and 1° per frame far more often than a handoff, including in SpidyVR's air and during head-seat reseats.** The view lags behind the body by as much as a metre; the existing head-seat pull then crawls after it at 50 cm/s. Body follows view (`73ec6d1`) is not this bug (it never writes the view). The jump log (`5b6c662`) only recorded it.

### What the long session shows

- **2,451** frames over 2 cm or 1° "not from your head"; **1,051** detail lines (8/s cap) and **158** once-a-second counts. **986** of those lines say **"the comfort cap held it"**. 797 of them were shown at or under 0.021 m / 1.0°.
- Causes of the logged jumps: **handoff blend 542**, **anchor jump 326** (plus 46 more with blend), owner switch 74, landing snap 20, source change 19, head-seat reseat 2.
- **298 of the 986 cap-held frames were more than 0.6 s after the last owner switch** (or had no switch). **293 of those were "anchor jump" only; 259 were in SpidyVR's air.** So the cap is not limited to a handoff.
- Owners: SpidyVR 698, animation 353. Eyes: **tracked 972**, on the head (FULL) only 79. HEAD was FULL (`animated_head=2`) the whole time, except one second at 340 s when he tried OFF and switched back.
- Head-seat pull (every 10 s): **27 reports, mean 0.49 m, worst 1.51 m / 1.12 m / 1.05 m** of "past 5 cm" motion in 10 s. That is the view sitting off the neck, then being dragged at `head_seat_pull_cm_s=50`.
- 26 frames were let through as "teleports" (over 3 m or 90°), including 150–170° snaps. Everything under those limits was throttled.

### Why the cap is on when it shouldn't be

In `src/game_xr.cpp` the cap's "handoff window" is any of the cause bits **or** 0.6 s after an owner switch:

```
14050:  constexpr uint32_t windowBits = view_step::ownerSwitch | view_step::sourceChange |
14051:                                  view_step::anchorCut | view_step::landingSnap |
14052:                                  view_step::place | view_step::blend |
14053:                                  view_step::blendEnd | view_step::latch |
14054:                                  view_step::seat | view_step::guard;
14056:  const bool window =
14057:      (viewStepCause & windowBits) != 0 ||
14058:      (viewStepSwitchNs >= 0 && (eyeBlendNow - viewStepSwitchNs) * 1e-9f < sp.windowSeconds);
14059:  so = viewSmooth.update(frame.seconds, vs, window, sp);
```

`anchorCut` is set whenever Measure sees the view's anchor (the rig when the eyes are tracked) move more than **0.4 m in a frame** (`include/spidy/view_step.hpp` `anchorCutM = .4f`, around lines 34 and 155–157). A swing, zip, fling or fast run does that routinely. On that frame the cap applies to the **whole** non-head step (`Smoother::update`, lines 254–265): at most 2 cm and 1° reach the eyes, and the rest goes into a persistent offset (held up to **2 m / 60°**, decay at most **1.5 m/s**, settle 300 ms).

`seat` is also in `windowBits`, so a head-seat reseat (its own 165 ms glide) is then capped to 2 cm / 1° a frame. That is "the head takes too long to reseat."

A blend keeps `hybridBlend.active` on, so landings and jumps are also capped for the whole blend, not just the one-frame snap the cap was meant to catch.

The air was supposed to stay SpidyVR's (plan: cap only inside a handoff window). Treating every 40 cm rig step as a handoff broke that.

### Why nothing he set could fix it

He changed settings **142 times** from 176 s to 693 s, all on the **old** NA Camera / Handoff / Head-seat rows: `head_seat_glide_ms` (165, tried 60–500, ended 60), `handoff_glide_*`, `handoff_angle_ms` (down to 0), `landing_blend_ms` (down to 0), `handoff_place_cm`, `jump_handoff_ms` (down to 0), `air_view_ease_ms` (down to 0), camera pitch/roll/bob, `camera_heavy_horizontal_ms`, `punch_view_ease_ms`, briefly HEAD OFF, briefly `movement_mode`. Those all applied live (the game logged `settings changed`).

**He never changed `smooth_view_handoff`, `smooth_view_handoff_ms`, `smooth_view_handoff_speed_cm_s`, `smooth_view_cap_mm` or `smooth_view_cap_cdeg`.** They stayed 1 / 300 / 150 / 20 / 100 from start to end. The four tunables are **ini-only** (no in-game or launcher slider). The one launcher row, "Smooth view handoff", was never turned off. The old sliders cannot disable or widen this cap, so the view kept lagging no matter what he set.

(If he had found the ini keys, sanitize still clamps the cap to 5–200 mm and 0.25–10°. Even 200 mm/frame would not have cleared a 1.5 m lag in one go.)

Body follows view stayed on and did its job (drawn-body catch, a few hard 100°+ turns). It does not move the view.

## Settings restore

Ready-to-drop file: **`/workspace/plans/spidy_vr-beta3p-restore.ini`** (372 tab-only keys).

**Where to put it:** `%APPDATA%\Spidy\spidy_vr.ini`, usually `C:\Users\<you>\AppData\Roaming\Spidy\spidy_vr.ini` (`src/game_xr.cpp` `tabOnlyPath`, `apps/launcher/system.cpp`). This is not in the game folder; do not touch the game folder.

**How:** quit the game and the Spidy launcher, copy the existing ini aside as a backup, replace it with this file. Do not press the launcher's Update button.

**What it sets:** every tab-only value from the **start** of tonight's 17:56 and 17:59 sessions (they were identical), i.e. his settings as they were when he launched beta3q, **before** the in-game tweaks. The three new beta3q switches are **off**, so this build plays as beta3p:

- `body_follows_view=0`
- `smooth_view_handoff=0`
- `view_jump_log=0`
- `movement_defaults=28` (required: if this is 27 or missing, launch will turn those three back on)

Notable values restored to his pre-tweak ones (not necessarily the shipped beta3p defaults): `animated_head=2` (FULL — both evening launches already had this; beta3p's shipped default is LEVEL), `level_head_lock=1`, `head_seat_glide_ms=165`, `landing_blend_ms=125`, `handoff_glide_cm_s=200`, `handoff_glide_max_ms=450`, `handoff_angle_ms=200`, `handoff_place_cm=125`, `jump_handoff_ms=150`, `air_view_ease_ms=100`, `camera_pitch_pct=75`, `camera_roll_pct=50`, `camera_bob_*_pct=75`, `camera_heavy_horizontal_ms=150`, `punch_view_ease_ms=250`, `landing_body_ease_ms=300`. No beta3p session log was in this Drive drop; these start-of-session values are the last known pre-tweak snapshot.

## Fix proposal (do not build until he signs off)

Recommended: **Option A**, plus the restore ini so he can play tonight.

**A (recommended). Stop treating every anchor jump and reseat as a handoff.** Keep the spring and the 2 cm / 1° cap, but only while a real handoff is under way: owner switch, landing snap/place, blend / blend end, latch, guard, and the 0.6 s window after a switch. **Remove `anchorCut` and `seat` from `windowBits`.** In SpidyVR's air, do not cap (the air stays SpidyVR's). A 40 cm rig step can still be *logged* and can still seed the spring; it must not throttle the whole view to 2 cm/frame. This matches the approved plan (O1+O4 inside a handoff window) and matches his report.

**B. Cap only the known handoff deltas** (landing snap, place, blend), never the raw measured step. Safer than A if Measure still mis-attributes travel, but more code.

**C. Drop the per-frame cap, keep only the spring.** No more 2 cm/1° crawl, but a landing snap could still be a fast glide rather than a hard 2 cm clamp.

**D. Settings-only workaround:** the restore ini (or just turning "Smooth view handoff" off and restarting). Plays as beta3p. Does not fix the cap if he wants the feature back.

Suggested test if A is built: the same swing / land / zip / reseat route; `view jump:` lines during air should no longer say "the comfort cap held it" unless a real landing/blend is on; head-seat pull over 10 s should drop from ~0.5–1.5 m back to centimetres; off still equals beta3p.
