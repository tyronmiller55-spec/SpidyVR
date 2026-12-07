# 0.8.8-na-beta4.5.1: right-stick turn (local test)

> **Superseded by [0.8.8-na-beta4.5.2](NA_BETA4.5.2.md) (Dec 7).** Under HYBRID, this build's
> stint-only rule changed nothing in play. The head lock only runs while the animation owns,
> so the stick stayed dead, as in 4.5.

This is a **local test zip** (the owner, Dec 5–6 t80u / t81u / t81s594: "Just fix it locally
for now"). **CURRENT stays [0.8.8-na-beta4.5](NA_BETA4.5.md).** Branch `fix/088-na-right-stick`,
off `feat/088-na-polish`. Settings revision stays **35**. No new toggle.

The console, the launcher and the zip use **`0.8.8-na-beta4.5.1`**.

`parseVersion` still stops at the hyphen, so this compares as official `0.8.8`. The Update
button will not offer official 0.8.8 over it. A later official Spidy (0.8.9 or newer) would
still show as an update and would replace Native Animation — do not press Update when that
happens.

Local zips have no bHaptics key, so haptics are off, as usual.

## What was wrong

Beta 4a fixed a 4.2 m point-jump teleport by keeping the view on the headset whenever
UNIFIED HANDOFF was on. That was only meant to last for a Native Animation clip. It also
turned off the view yaw lock for the whole session, and that lock is what lets the right
stick drive smooth and snap turn.

The Dec 5 Beta 4.5 session (`161985f`, Quest 3S, Link, `smooth_turn=180`,
`unified_handoff=1`, about 14 minutes) still saw full right-stick deflections, and Native
Animation still switched 63 times each way. There were 0 `view turn:` lines and 61
`view yaw lock: off (head lock off)` lines. Beta 4 (`4155d10`) did not have the blanket
term, which is why the stick worked on Nov 29. Official 0.8.8 is not the cause.

## What this build changes

- In SpidyVR gameplay, with UNIFIED HANDOFF on, the view yaw lock latches again. A held
  right stick turns you at your smooth-turn rate (180°/s in that session), or snaps if
  smooth turn is off and snap turn is on. The headset heading stays the only direction
  authority; the stick turns the lock, as in Beta 4. View yaw is never written from game
  data.
- During a Native Animation stint (and during the tracked-eye hold), the view still stays
  1:1 with the headset. A missing shown view is still taken from the headset, not from a
  metres-off animation head. The point-jump teleport fix is kept.
- Off of UNIFIED HANDOFF plays as before.

## Install

Extract the zip into a **new, writable folder outside the game install**. Never copy files
into the Spider-Man Remastered folder, and don't mix it with the Beta 4.5 folder. Open
**Spidy Launcher.exe**, select **Native Animation**, and start VR with Link (or Virtual
Desktop) already running. Keep ASW off. Skip the launcher's Update button. The console
should read `0.8.8-na-beta4.5.1`.

## What to test

The same moves as Beta 4.5, plus:

- **Smooth turn:** with SMOOTH TURN at 180 (or your usual rate), stand in SpidyVR and hold
  the right stick left and right. The world should turn steadily. A flick should not be a
  no-op.
- **Snap turn:** turn SMOOTH TURN off, set SNAP TURN to 30 (or your usual step), and flick
  the right stick. Each flick should step the view.
- **Point jumps:** the view should stay on your headset during the clip, with no 4 m
  teleport onto the animation's head.
- **Landings and handoffs:** the switch should still feel like Beta 4.5.

In the session diag log, look for:

- `view yaw lock: HYBRID latched at ...` after you are in SpidyVR gameplay (not only
  `view yaw lock: off (head lock off)`).
- `view turn: smooth, ... deg` (or `snap`) when you hold or flick the right stick.
- During a point jump, no sudden metres-class view jump onto the animation head.

When you are done, drop the newest reports (diag, game log, summary) as before.
