# Handoff view snaps and headset drops: research (Nov 27, task for t157u)

Read-only. Nothing built, committed or changed. Repo: `feat/087-next` @ c1976d8 (beta3p code = b426479 + docs).

## 0. Logs: the owner's beta3p session is NOT in Drive yet
- Dev3 folder `1mbsV8vQkAPf2R80pZolysPyB1MJXvmLA` (gdown + embedded folder view, Nov 27) holds only 5 files, all from
  **game-vr-20261126-100519** (beta3m 19bebec, Nov 26 10:05 AM PST, ~3 min, HEAD **FULL**). Same md5 as
  `/workspace/drive-1126d`. Nothing after Nov 26 1:14 PM. Downloaded to `/workspace/drive-1127a`.
- The other link (`1nSJCrB…`, notes-drive-link.txt) is an art/asset folder with no logs.
- **Ask the owner**: upload the beta3p session (`reports\game-vr-2026112?-*.{log,json}`, `-summary.json`,
  `spidy-vr-start.log`) to Dev3, or paste its folder link. Everything below is from the beta3m session plus code;
  numbers under LEVEL (beta3p) may differ.

## 1. What the logs show (beta3m 100519; owner settings from "settings at start")
Owner values: landing_blend_ms 125, air_view_ease_ms 100, handoff_angle_ms 200, handoff_glide_cm_s 200,
handoff_glide_max_ms 450, handoff_place_cm 125, landing_view_snap 1 (15 cm / 120 ms), takeover_view_ease 1,
head_seat_pull 1, handoff_head_leads 1.

Session: 15 animation->SpidyVR takeovers, 14 SpidyVR->animation returns (8 predicted landings, 6 touchdowns), 9 touchdowns.

**A. Landings (SpidyVR->animation): real instant view jumps, on purpose.**
- `hybrid: land headbone` gives the gap between the last VR eyes and his head on the landing's first frame: 0.00–0.76 m,
  up to 28°. Big ones: 0.71 m (125.75 s), 0.76 m (148.9 s), 0.43 m/28° (160.9 s), 0.41 m (138.8 s), 0.24 m (167.9 s).
- **LANDING VIEW SNAP** (on, beta3 H1, Nov 21) **teleports the view** to 15 cm from his head in one frame, then glides the
  last 15 cm over 120 ms. Logged: **0.12 m, 0.28 m and 0.09 m snapped in one frame** (125.75, 160.92, 167.92 s).
- Even with no snap, the landing blend is short: 125–180 ms onto the head (`eyeBlend 180 ms`, `one blend 150 ms`).
  For example, the landing at 160.9 s: a 0.43 m gap, 0.28 m of it in one frame, then 0.15 m in 120 ms (1.25 m/s average,
  ~1.9 m/s peak with smoothstep), plus a 28° settle over 200 ms. That's a lurch, not a blend.
- The yaw/pitch settle (handoff_angle_ms 200) on a landing reached 28°, so a 28° turn in 200 ms (~140°/s average).
- `handoff head gap` (view vs drawn head, landings): worst 0.44–0.98 m, still 0.10–0.42 m off after 1 s.

**B. Takeovers (animation->SpidyVR): position mostly eased, angle fast.**
- The position lock moves the tracking origin onto his feet and discards 0.06–0.44 m of the animated view's offset.
  The TAKEOVER/JUMP VIEW EASE holds the shown eyes and eases it out over 100–450 ms (`handoff glide: jump handoff 0.43 m
  over 407 ms, at most 2.0 m/s`). This part is continuous.
- Eye source gaps at takeover (`eyes dPos`): 0.0–1.18 m (7 of 15 over 0.5 m). **HANDOFF PLACE** puts gaps over 1.25 m
  on at once. None crossed 1.25 m in this session, but a 1.65 m body/view gap was seen at 90.7 s.
- **Angle: 3 takeovers turned 73°, 142° and 158° over the 200–267 ms angle blend**: point jumps at 131.2 and 155.0 s,
  and a jump timer at 161.0 s. That's ~550–790°/s, a whip pan. This is FULL-head behaviour (the view was on the head bone's
  yaw). Under beta3p LEVEL + level_head_lock it should be near 0 and needs checking in the new log.

**C. View guard (Headset first): 2 one-frame yaw flicks.** It found turns of 31° and 18° that the player didn't make,
at ~127.9 s, and reversed them on the next frame. So a 31° wrong yaw was shown for a frame and then put back.

**D. Hands, not view:** `arm line-up` switching the hand source moved the gloves 0.17–0.79 m and up to 33° in one frame on
handoffs (72 events). Not a camera jump, but it reads as a glitch.

**Missing data:** no per-frame eye pose is logged, so a jump that no handoff line names can't be found. Needed: a
**VIEW STEP** diagnostic. Every frame, take the shown eye centre's change, minus the headset's own change (in world),
minus the anchor's travel. Log any leftover over 2 cm or over 1° with the owner, the active blend/ease/snap/seat/latch,
what came before it and ms since the switch, plus a once-per-second count. Logging only, no feel change.

## 2. Code paths that can step the shown view (c1976d8)
| # | Path | Blends? | How long | Why it can still snap |
|---|---|---|---|---|
| 1 | LANDING VIEW SNAP (`hybrid_handoff::landingSnap`, game_xr ~11720-11790) | No: places gap−15 cm at once | 120 ms for the last 15 cm | **Snaps by design** (9–28 cm seen, up to ~60 cm possible from the 0.76 m gaps) |
| 2 | HANDOFF PLACE (`handoff_place_cm` 125) landing and takeover | Places at once over 125 cm | – | Teleport on big gaps (falls, zips, mounts) |
| 3 | Landing one blend (`landing_blend_ms` 125 / oneBlendNs) | Yes, smoothstep | 125–180 ms | Too short for 0.3–0.8 m. Starts at zero velocity, so the air speed (10–16 m/s at touchdown) cuts to 0 and then lurches |
| 4 | Takeover view ease + position lock (`rig.beginViewEase`, `lockToFeet`) | Yes | 100–450 ms, ≤2 m/s glide | OK for position. Angle on its own 200 ms clock (#5) |
| 5 | Handoff angle blend (`handoff_angle_ms` 200, `headLeadOri`) | Yes | 200 ms | 73–158° in 200 ms with FULL head |
| 6 | Blend end, back to the head lock (`eyes.anchored` back to 2/4, `animHeadRefSet=false`: "the head lock latches afresh") | Hand-over | 1 frame | The XR thread's blend target (`native_eyes::onHead` with its animHeadNow) vs the render thread's head and smoothing that frame can differ, and a fresh latch can move the yaw. Unmeasured; VIEW STEP would show it |
| 7 | Head seat reseat / pull (head_seat.hpp) | Yes | 165 ms glide / ≤50 cm/s | Fine, small (≤0.2 m) |
| 8 | View guard (direction_report ViewGuard) | No: reverses next frame | 1 frame | Shows the imposed step for a frame (31°) |
| 9 | LEVEL latch outside the lock (level_head_lock::latchYaw) | No | – | A latch at a yield or cut sets yaw at once. Only when the lock isn't live (HYBRID/HEADSET FIRST off) |
| 10 | Recenter, snap turn, realign | No (on purpose) | – | Player-initiated: allowed |
| 11 | Render-thread smoothing (headset_smoothing / resolveScene) | Yes | ~STABILIZATION | Fixed in beta3p (QPC clock, once a frame) |
| 12 | Landing body ease (pose only, 300 ms) / landing turn | Body only | 300 ms | Not the view |
| 13 | Hand source switch (arm line-up) | No | 1 frame | Glove pops 0.2–0.8 m |

Root cause of the landing snap: when SpidyVR lands, its eyes (tracked rig over the physics body) and the game's head
bone sit 0–0.8 m apart. The code then has to choose. It can move the camera to the head fast: LANDING VIEW SNAP was
added Nov 21 so "that jump isn't visible", meaning the neck gap. Or it can leave the camera and show a gap under it.
At the moment it picks a short, partly instant camera move.

## 3. Options
**O1. One view offset that always decays (recommended core).** At every source switch (takeover, landing, blend end,
latch, reseat, place), take the difference between the last *shown* eye pose and the new source's pose and keep it as an
offset on the shown view. Decay it with a critically damped spring: position about 250–350 ms to 95%, a ≤1.5 m/s cap, and
seed the spring with the old source's velocity so speed carries through instead of stopping. Pitch/roll decay over
~300 ms. Yaw is decayed only within the allowed headset-first lock (the published lock yaw stays the authority, and the
spring only removes the switch's own step, as `handoff_head_leads` does now). This replaces LANDING VIEW SNAP, the instant
part of HANDOFF PLACE (keep an instant place only for >3–5 m, a real teleport), and the blend-end hand-over. Run it at the
final eye stage on the render thread so both threads show the same thing.
- Feel: landings settle in a quarter to a third of a second, with no frame that jumps. For that time the neck/body may be
  visibly offset (what the snap was hiding).
- Risk: medium (two threads, the head lock, every handoff). Effort: about 2–3 days plus tests.
- Toggle: `smooth_view_handoff` (SMOOTH VIEW HANDOFF, NA · HANDOFF), ON by default, settings revision 28. OFF = beta3p
  exactly (snap, place and blends as now).

**O2. Move the body, not the camera, at landings (pairs with O1).** Keep the camera continuous and draw his body offset
so the head sits under the view, then ease the drawn root back to the game's actor. This extends the existing pose-only
`landing body` yaw ease to position. No game write.
- Feel: the view never moves on its own. His feet may slide visibly for ~300 ms.
- Risk: medium (body drawing, feet vs ground). Effort: about 2 days. Its own toggle, rev 28.

**O3. Settings-only A/B test now (no build).** In the launcher/headset: LANDING VIEW SNAP **off** (back to the beta2
glide), LANDING BLEND 300–400 ms, HANDOFF ANGLE 300 ms, GLIDE SPEED 150 cm/s, HANDOFF PLACE 300 cm.
- Feel: no instant part on landings, a slower glide, and the neck may show.
- Risk: none (existing switches). Effort: zero. It tells us whether "blend longer" is enough before any code.

**O4. Comfort limiter + VIEW STEP diagnostic (safety net).** Per frame, any shown-view change not explained by the
headset, the anchor's travel or the player's own turn is clamped to ≤2 cm and ≤1° per frame. Anything above that goes into
O1's offset instead of the frame. The view guard's one-frame put-back becomes the same smooth decay. The diagnostic part
(log only) should go into the next build anyway.
- Risk: low for the log. Low–medium for the clamp, which could fight intended moves (zips), so exempt the player's
  inputs and very fast zips.

**O5. Velocity-matched landing only (smaller than O1).** Keep today's structure, but start the landing blend with the
touchdown velocity and lengthen it from the gap (e.g. 250 ms + 300 ms/m, ≤500 ms). Drop the instant snap part.
- Risk: low. Effort: about 1 day. It doesn't fix the blend-end, view-guard or takeover-angle steps.

**Recommendation:** (1) Now: the owner tries **O3** for a run, and the next build adds the **O4 VIEW STEP log** (logging
only, needs his OK as an addition). (2) Then build **O1 + O4's clamp** as one switch (SMOOTH VIEW HANDOFF, ON, rev 28,
OFF = beta3p), with O2 as a follow-up if the visible neck/body gap during the decay bothers him. All of it is play-feel,
so it needs sign-off first.

## 4. Headset disconnects
- No beta3p log to check. In beta3m 100519 the runtime did this: FOCUSED->VISIBLE at 5.6 s (back at 13.6 s), then at
  19.6 s **FOCUSED->VISIBLE->SYNCHRONIZED->STOPPING** with free commit 8.9 GB. The mod ended and restarted the session
  (begin again at 22.0 s, frames at 26.3 s). XrResult was always XR_SUCCESS, with no LOSS_PENDING, no error and no crash.
  That's the order of transitions the runtime sends when Link asks the app to stop (headset sleep/proximity, the Link
  connection dropping or restarting, or the Meta menu/Home). The mod doesn't start that. It only follows it (xr_session.cpp 596-630
  logs LOSS_PENDING/EXITING explicitly, and none appeared).
- Same session: 13 stream stalls (1.3 s), 480 dropped of 11,842 frames, 19 tracking gaps (frame_time). The launcher's
  "Wi-Fi" flag is the PC's network, not the headset link (fixed wording in beta3n).
- With the Nov 26 analysis (smoothness-memory-1126-findings.md: low free RAM, USB power saving, bitrate): most likely
  **Link/USB/runtime**. The causes to rule out: USB selective suspend or a hub, the cable/port (USB 3 on the motherboard),
  encode bitrate, the Quest's proximity sensor or sleep timer, and the Oculus service restarting.
- **Ask the owner for:** the beta3p game-vr logs. Oculus PC logs from `%LOCALAPPDATA%\Oculus\` (`OVRServer_P*.txt`,
  `OVRServerMgr*.txt` around the drop time), and `C:\Program Files\Oculus\Support\oculus-diagnostics\` (OculusDebugTool settings).
  The approximate clock time of each drop. Whether the headset showed the Link "home"/black screen or went to sleep, and
  whether other VR games drop the same way. If the game log shows LOSS_PENDING or EXITING, that would point at the runtime
  dying instead of a stop request.
