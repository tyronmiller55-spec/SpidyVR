# Web in hand: why the line floats outside the fist, and options (SMPG-7, Nov 26)

Read-only investigation on `origin/feat/087-next` @ 61f3c80 (clone: /workspace/smooth-analysis/repo).
Owner t148u: "I want an animation so that Spiderman actually holds the line while swinging. Currently, it
just floats outside his fist. Think about what we can do there."  Nothing below is built; every option
needs the owner's sign-off (AGENTS.md rule).

## 1. What draws the line, and which end we control

* The line seen while swinging is the **game's own web mesh** (`native_webs::drawing(slot)`), not ours.
  The THICK SWING LINE overlay was removed in beta3n. Our overlay (`appendWeb`) only draws when the game
  rope is not drawing a slot (game_xr.cpp ~14495-14560).
* We control the **near end only**: every frame `webs.hands[i].wrist = webLineStart(actionGrips[from], from, held)`
  (game_xr.cpp 8294; zips 8581; the two-hand strand 8592 `webs.held.wrist`). The far end is the swing anchor.
  The game rope then runs straight (or through our ≤6 bends) from that point.
* The game honours our point: beta3m session 100519 summary `appearance.web_hand_gap_mean_m = 0.0098`
  (1219 frames; `max 0.92` is the shot/flight transition). So the float is **our chosen point**, not lag or drift in the game.
* `actionGrips[i]` is the **drawn glove's** grip: with ARMS IN ANIMATION it is `kin.grip[i]`. Otherwise it is
  `overlay.actualGrip[i]`, from `body::solvedGrip` (body_ik.cpp 514): the hero's solved wrist joint
  moved 9 cm along the fingers (`Config::wristFromGrip {.02,.09,0}`). So the line is on the right hand. It
  is just at the wrong spot on it.

## 2. Where the line starts today (tracking.hpp 55-94)

In the grip frame (OpenXR grip: +y toward the forearm, -y toward the knuckles, -z the thumb side, ±x the
palm normal):

| point | position from the grip origin | source |
|---|---|---|
| wrist (body IK target) | 9 cm toward the forearm (+y), 2 cm to the back of the hand | body_ik.hpp 312, BODY.md step 7 |
| web shooter (`webShooter`) | +10.5 cm +y, 1 cm palm side | rig webStart joint, reports/body-probe-f3-hands.json (cited in tracking.hpp) |
| **held line start** (`webHoldPoint` = shooter + 15.5 cm along the shooter's -Z, which maps to the grip's -y) | **5 cm past the grip origin toward/beyond the knuckles (-y), 1 cm palm side** | WEB IN HAND, commit 965ab55 (Nov 25, settings rev 24) |

The 15.5 cm is the **punch point** ("the fist ... at the knuckles", BODY.md "How punching works"; CHANGELOG
4957: "13 cm along the hand from the web shooter", +2.5 cm when the shooter moved back on Oct 18). It is
the striking surface, the front of the fist. Commit 965ab55 reused it as "inside the closed hand".

## 3. Why it floats outside the fist (evidence)

1. **Wrong point: the knuckle face, not the fist's channel.** A rope held in a fist runs through the loop
   formed by the palm and the curled fingers. That loop is around the grip origin. OpenXR defines the grip
   position as the centre of the hand's grasp, and our own body model agrees: it puts the wrist 9 cm behind it,
   which is a palm's length. The held start sits 5 cm further along the hand axis, at or past the front
   of the curled fingers. So the line visibly begins in front of the fingers. That 5 cm offset is the main cause.
2. **Wrong axis.** The offset runs along the hand's pointing axis (-y). A held rope leaves the fist along
   the channel axis (±z: out the thumb/index ring and out the little-finger side). Hanging from an anchor overhead with the
   knuckles forward, the start point is beside the fist, in front of the fingers, rather than coming out its top.
3. **Hand pose is closed, so that's not it.** `HandPoser` closes the hand on a held web after
   `connectSeconds` 0.15 s (hand_pose.hpp 61-96), to `max(squeeze, punch, web button)`. In the beta3m
   log the hands let go at `fist=0.87` and `0.96` (diag "hand pose: ... web release"). The fist is the game's
   measured 83/95/63° bends (VALIDATION "Fingers in a fist"). Two small gaps remain: (a) while the
   animation owns the body, `doing.squeeze = 0` (game_xr.cpp 12620), so the closure follows only the web button's
   travel; (b) the thumb rests 1.6 cm out of the fist over the index/middle middle bones, so there is no
   thumb-index ring for the line to come out of.
4. **Not the shooter.** The shooter start (+10.5 cm back on the forearm) is used only while a shot flies or
   with WEB IN HAND off.
5. **Unverified data.** The repo has no in-game measurement of where the hero's fist channel sits relative to
   the solved wrist. `probe_game_body.py --phases rig,ik,eyes --fists 0.5,1` was made for it (VALIDATION
   "Not yet seen"), but nobody has run it. The rig rest positions aren't saved in the repo.

## 4. Options

### A. Start the held line at the fist's channel, taken live from the solved finger bones (recommended)
* **Looks like:** the line comes out of the closed fist (from its top, between thumb and index,
  when the anchor is overhead) and moves with the glove.
* **Code:** in `native_body.cpp` (where `actualGrip` is published, ~822) add `body::solvedFistChannel(pose, rig, hand)`,
  built from the same pose job's joints in `rig.arms[hand].fingers[f]`. Take the middle and ring
  fingers' (knuckle, middle-joint) midpoints and the matching points on the bones in the palm, and
  average them: the centre of the palm and finger loop. No constants. Publish `overlayTrackingSample.holdPoint[i]`
  (+ valid bit), carry it with `actionGrips` (kin snapshot and `saved->motion`, 24 B per eye frame,
  fine now that the history is on the heap). Give `webLineStart` an optional channel point and use it at the
  five call sites (8294, 8581, 8592, 14494, 14517). If no solved pose is available, fall back to the grip origin.
  It stays behind the existing `web_hold_in_hand` switch; off = shooter, as now.
* **Play feel:** none. It's drawing only. Swing physics, aim and punches don't read this point
  (punches keep their own 15.5 cm `fistAhead`). The two-hand strand's slack is figured from the drawn ends and shifts by ≤5 cm (visual).
* **Risks:** a partly closed hand (fist < ~0.5) moves the channel a little (it's computed from live bones, so it stays on the
  glove). Joint indices must come from the same pose job (already true for `actualGrip`).
* **Data:** nothing invented. The bones themselves are the data. Verify once with
  `probe_game_body.py --fists 1` and a headset look at the eyes' hand crops.

### A-lite. Start the held line at the grip origin (one-line change)
* `webHoldPoint` returns the grip position (keeping the existing 1 cm palm offset) instead of shooter + 15.5 cm.
* The OpenXR grip origin is defined by the spec, so no new offset. But it's only as right as the
  9 cm wrist model fits the hero's hand. It's a quick test build and the fallback for A. Visual only.

### B. "Rope grip" hand pose (fingers wrapped, thumb closing the ring)
* **Looks like:** on a held web the thumb tucks onto the index finger's middle bone (a closed ring the line comes out of)
  instead of resting 1.6 cm out. With the animation owning the body, the fist also closes fully on a held web
  instead of following the trigger's travel.
* **Code:** `body::poseFingers` gets a held-web thumb target. `HandPoser` gives a held web a full fist.
* **Play feel:** none (fingers only). **Risk/data:** the thumb's target spot would need checking against the
  game's own fist (probe `--fists`); keep the measured 83/95/63 finger bends and don't invent new angles.
  Pairs with A.

### C. Pull animation: wrist/forearm lined up with the rope, small elbow bend under load
* **Looks like:** the glove turns so the rope runs straight through the fist toward the anchor, and the
  elbow gives a little under tension (`web.tension`).
* **Code:** a capped rotation of the drawn hand toward the anchor in the arm IK, plus elbow bend from tension.
* **Play feel: yes.** The glove would no longer match the controller. With ARMS IN ANIMATION the glove's pose
  is also the aim (`input.hands[i].aim = kin.aim[i]`, game_xr.cpp 6506), so webs, balls and markers
  would move unless the aim is split off. It goes against "hands lead" presence. Any cap or bend size
  is a design number with no game data behind it, so it needs the owner's numbers.
* **Risk:** high (aim coupling, hand/controller mismatch, IK fights with FULL ARMS).

### D. Two-hand hold
* It already exists: "one web in both hands" (`strandUpper`, `webs.held`, the game draws the piece between the
  hands). Both ends already use `webLineStart`, so A fixes both hands automatically. There's nothing new to
  add unless the owner wants a different two-hand behaviour.

## 5. Recommendation

**A** (live fist channel from the solved bones, falling back to A-lite's grip origin), optionally with **B**'s thumb ring.
It's visual only, uses no invented data, and stays under the existing WEB IN HAND switch. Before shipping: run
`probe_game_body.py --phases rig,ik,eyes --fists 1` and check the hand crops, plus one headset swing
with the line overhead and one out front. Hold **C** unless the owner asks for it, since it's a play-feel
change and needs his numbers. **D** comes free with A.
