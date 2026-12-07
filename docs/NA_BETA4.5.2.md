# 0.8.8-na-beta4.5.2: right-stick turn, in SpidyVR gameplay and in animations (local test)

This is a **local test zip** (the owner, Dec 7: commit the right-stick fix to
`fix/088-na-right-stick`, build a 4.5.2 test zip, and keep right-stick turning working
during mid-air animations too). **CURRENT stays [0.8.8-na-beta4.5](NA_BETA4.5.md).**
Branch `fix/088-na-right-stick`, on [0.8.8-na-beta4.5.1](NA_BETA4.5.1.md) (`22b7cd7`).
Settings revision stays **35**. No new toggle.

The console, the launcher and the zip use **`0.8.8-na-beta4.5.2`**. `parseVersion` still
stops at the hyphen, so this compares as official `0.8.8`: the Update button will not
offer official 0.8.8 over it. A later official Spidy (0.8.9 or newer) would still show as
an update and would replace Native Animation — do not press Update when that happens.

Local zips have no bHaptics key, so haptics are off, as usual.

## What was wrong

- **Beta 4 (`4155d10`) is the last build with a working right stick.** Beta 4a's unified
  polish (`e2b695b`, the 4.2 m point-jump fix) added a rule that kept the shown eyes on the
  headset whenever UNIFIED HANDOFF was on. That rule sat on the same switch as the whole head
  lock: the head reference, the view yaw lock, snap realign, LEVEL's own turn and HEADSET
  FIRST's steering. Under HYBRID the tracking rig hands the right stick to that lock while
  the animation owns (`GameTrackingRig::animatedYawOwner`), so the stick turned nothing in
  any animation stint. The Dec 5 Beta 4.5 session (`161985f`) shows it: full deflections,
  0 `view turn:` lines, 61 `view yaw lock: off (head lock off)`.
- **Beta 4.5.1 (`b614405`) changed nothing in play.** It narrowed the rule to an animation
  stint. But under HYBRID the head lock only runs while the animation owns (it needs
  `yieldAnim`, which is `hybridOwner.animOwns`), which is a stint. With UNIFIED HANDOFF on,
  the rule was therefore still true on every frame that could have turned. The Drive test
  folder had the 4.5.1 zip only; no 4.5.1 session report was found.

## What this build changes

The two jobs are split (`unified_handoff::headFollowGates`):

- **Where the eyes are** keeps Beta 4.5's rule. With UNIFIED HANDOFF on, the shown eyes are
  1:1 with the headset for the whole animation stint, on the ground or in the air. A
  metres-off animation head is never shown, so the point-jump teleport fix is kept.
- **The head lock** runs as in Beta 4. This covers the head reference, the view yaw lock,
  smooth and snap turn, snap realign, LEVEL's turn and HEADSET FIRST's steering.
- **On tracked eyes, the stick's turn goes to the rig.** The lock's step for that frame is
  applied to the tracking rig, about your head, at the next update
  (`trackedStickTurn`, `GameTrackingRig::turnView`). This includes a smooth step, a snap,
  a realign tap and LEVEL's turn. The view turns; your head does not move. The rig keeps
  the turn through every handoff, so there is no offset to hand over and nothing to pop.
- **The rig and the lock never turn together.** The rig's own stick turn yields where a
  lock turn path ran (`rigYieldsStick`). After the lock ends, its last step is that frame's
  turn.
- **A held flick is one snap.** A flick held through a VR↔animation switch counts once
  (`Lock::flick`, `SnapRealign::heldThrough`, `GameTrackingRig::holdSnapTurn`).
- **Heading and view agree.** When the lock latches on tracked eyes, the HYBRID heading
  takes the view you see (`trackedLatchHeading`). Steering, BODY FOLLOWS VIEW and
  turn-in-place therefore aim where you look.
- **MODEL YAW:** the lock is active again, so the right stick turns the view, not just the
  walk stick, as in Beta 4.
- **Off of UNIFIED HANDOFF** plays as before (Beta 4).

Also in this build, for tests only: the Linux test build compiles `core_tests` again. It has
a DXGI format stub when the Windows SDK is missing, and `snprintf` in place of
`strncpy_s`. All 58 suites pass.

## Install

Extract the zip into a **new, writable folder outside the game install**. Never copy files
into the Spider-Man Remastered folder, and don't mix it with another build's folder. Open
**Spidy Launcher.exe**, select **Native Animation**, and start VR with Link (or Virtual
Desktop) already running. Keep ASW off. Skip the launcher's Update button. The console
should read `0.8.8-na-beta4.5.2`, and the folder should end in the zip's sha7.

## What to test (headset)

Use your usual settings (the Dec 5 session had SMOOTH TURN 180 and UNIFIED HANDOFF on).

1. **Ground, smooth.** Stand in SpidyVR gameplay. Hold the right stick right for about a
   second, then left. The world should turn steadily at your rate, with no stall longer
   than a blink.
2. **Ground, while an animation plays.** Walk or run, so the game's animation owns. Hold
   the stick again. It should still turn.
3. **Mid-air animation, smooth.** Point-jump, or do a mid-air trick or landing clip. Hold
   the right stick during the clip. The view should keep turning through the clip.
4. **Mid-air animation, snap.** Set SMOOTH TURN to 0 and SNAP TURN to 30 (or your usual
   step). Flick during a clip. Each flick should be exactly one step. Hold a flick across a
   landing or a switch: it should still be one step, not two.
5. **Handoff while held.** Hold the stick through a landing or a VR↔animation switch. You
   should get no jump in position, no double-speed frame, and at most a blink of pause as
   the animation takes over.
6. **Point jump teleport.** During the clip the view stays on your headset, with no 4 m
   jump onto the animation's head.
7. **MODEL YAW / BODY FOLLOWS VIEW.** After turning, walk forward. He should go where you
   look, and his body should come round to the view.
8. **Snap realign tap** (smooth mode, a quick tap of the stick). It should be one step to
   where you look plus the tap's step.

In the session diag log, look for:

- `tracked turn: head lock on the headset's eyes (owner anim, unified 1, ...)` when an
  animation stint starts, and `... off ...` when it ends.
- `view yaw lock: HYBRID latched at ...` (not only `view yaw lock: off (head lock off)`).
- `view turn: smooth, ...` (or `snap`) while you hold or flick the stick.
- `tracked turn: the right stick turned the headset view +NN deg over N frames (head lock on
  tracked eyes, UNIFIED HANDOFF)`, at most once a second while you turn in a stint.
- `tracked turn: the stick came back from the head lock still pushed (R 0.9x): held until
  let go, no second snap` when a held flick crosses back into SpidyVR.
- `snap realign: ...` lines on a tap.
- During a point jump: no `view jump: N m ...` line of 3 m or more.

When you are done, drop the newest reports (diag, game log, summary) into the Drive test
folder as before.

## Known limits

- **VR → animation:** while the stick is held, the view pauses for up to two frames (about
  22 ms at 90 Hz, 4° at 180°/s). The lock latches on the first frame, and its first step
  reaches the rig a frame later. It is a pause, not a jump.
- **Heading changes that are not the stick are not shown in the tracked view.** This covers
  a heading hold giving up, a view-guard fix, and HEAD RIDE / SHOULDER LIMIT (both off by
  default under HEADSET FIRST hybrid). They still steer the hero, as in 4.5.
- **The lock now also runs through UNIFIED's tracked-eye hold.** It only turns the rig, so
  the eyes' placement is unchanged.
- **The lock's heading is published again during stints**, as in Beta 4. That heading
  turns the FULL head anchor used by the hands, the arms (`native_body`) and the hero head
  frame (`game_fp::frame`). The latch puts it on the view you see, but watch your hands and
  arms in a stint for a yaw offset after turning.
