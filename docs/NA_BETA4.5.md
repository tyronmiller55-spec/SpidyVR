# 0.8.8-na-beta4.5: Native Animation Beta 4.5 (CURRENT)

This is **CURRENT** (the owner, Dec 5 t79u: "Let's update Native Animation CURRENT to beta 4.5/8.8 rebase").
It is official Spidy 0.8.8 plus Native Animation Beta 4, the beta4a/4b polish, and the features
ported from 0.8.7-na-beta3y through beta3aa. Branch `feat/088-na-polish`. Settings revision **35**.

The testers' previous CURRENT was [0.8.8-na-beta4](NA_BETA4.md) (`4155d10`).

A later local test build, [0.8.8-na-beta4.5.1](NA_BETA4.5.1.md), fixes right-stick smooth and
snap turn in SpidyVR gameplay (the 4a "eyes on the headset" rule had been applied for the
whole session). CURRENT is still this build until the owner asks to publish the fix.

## Version label

The console, the launcher and the zip use **`0.8.8-na-beta4.5`**.

`parseVersion` in `include/spidy/launcher_text.hpp` stops at the first character that is not a
digit or a dot (except a leading `v`). So `0.8.8-na-beta4.5` parses as `[0, 8, 8, 0]`, the same
as official `0.8.8`. The `.5` after the hyphen is never read. `newerVersion` is then false, and
the launcher's Update button will not offer official 0.8.8 over this build. A later official
Spidy (0.8.9 or newer) would still show as an update and would replace Native Animation — do
not press Update when that happens.

## What's new since Beta 4

**From beta4a (point jumps, landings, beams):**

- The view stays on your headset for the whole Native Animation clip, so a point jump no longer
  teleports the view onto the animation's head (that was up to about 4.2 m).
- A stuck point jump hands back in about 80 ms, so a jump that fires as you land is not held as
  a "late" landing.
- The 180 ms hidden eye blend under unified handoff is gone, which was pulling the view toward
  a heavy landing's residual.
- A `beam:` log line records whether you are perched, in parkour or wall crawling, and who is
  in control. The game has no dedicated beam state.

**From beta4b (kicks and handstands; the owner, cards t77s540 / t77s544):**

- **Handstand landing touch** (`handstand_land_touch`, revision 30, on): the real touchdown is
  passed to the catch on the same frame as the handoff.
- **Easier handstand catch** (`handstand_catch_loose`, revision 31, on): 45° inverted (was 60°),
  hands 5 cm over the head (was 10 cm), a 500 ms window (was 250 ms), and a grip squeeze while
  coming in upside down near the floor counts as a catch on its own.
- **Kicks play out** (`kick_finish`, revision 32, on): a kick or dive that starts in Native
  Animation finishes before SpidyVR takes over, with a 1.2 s safety cap. A grip cancel, web,
  point jump or landing still takes over right away.

**Ported from 0.8.7-na-beta3y–aa (the owner, t78s561 / t79u), revisions 33–35:**

- **Turn off ASW (Quest Link)** (`turn_off_asw`, revision 33, on): at launch, when the OpenXR
  runtime is Meta's, the session runs Meta's OculusDebugToolCLI with `server: asw.Off`. A miss
  or a failure is logged and the beta4b advice stays. The game folder is never written. ASW
  itself is not restored on exit (Meta resets to Auto on a service restart, which is why this
  runs every launch). Off: advice only, as beta4b.
- **Side flips on a held A** (`side_flip_hold`, revision 34, on): with Directional flips, hold
  the left stick to a side, then hold A and let go 0.25 to 0.5 s after the press. A quick tap
  stays the jump; a hold past 0.5 s stays the charged leap. Forward and back flips stay A taps.
  Off: the side flip is beta4b's A tap.
- **Pin feet at a switch** (`unified_feet_lock`, revision 35, default 1 = every switch): 0 off
  (beta4b: the tracking floor stays on the shown eyes), 1 every switch (lock to the actor's
  feet, the view eases there at most 2 m/s), 2 surfaces only (the same on the ground, a perch
  or a wall; in the air the offset fades by touchdown). Never writes view yaw.

Each new switch comes on once at its revision; a 0 (or 2 for feet lock) chosen after that stays.
A `spidy_vr.ini` from 0.8.7-na-beta3aa used revisions 30/31 for these same keys, not for
beta4b's handstand and kick keys; that file keeps the 0.8.7 choices and still receives the
beta4b defaults if those keys are missing. To play this build as beta4b, use
[plans/spidy_vr-beta4b-restore.ini](plans/spidy_vr-beta4b-restore.ini)
(`turn_off_asw=0`, `side_flip_hold=0`, `unified_feet_lock=0`, `movement_defaults=35`).

The 1 m view-step fix from the 0.8.7 line is in (a 1 m or larger anchor jump is not adopted as
the travel reference), on top of beta4a's adopt-after-cut path and the heading-and-pose T→G hold.

## Install

Extract the CI zip into a **new, writable folder outside the game install**. Never copy files
into the Spider-Man Remastered folder, and don't mix it with an older Spidy folder. Open
**Spidy Launcher.exe**, select **Native Animation**, and start VR with Link (or Virtual Desktop)
already running. The console should read `0.8.8-na-beta4.5`.

On Meta Quest Link, **Turn off ASW (Quest Link)** is on by default and tries to disable
Asynchronous Spacewarp at launch. You can still set **(PC) Asynchronous Spacewarp** to
**Disabled** in Oculus Debug Tool if you want to confirm it. If you turn the switch off, the
launcher only reminds you, as in Beta 4 / beta4b.

⚠️ **Do not press the launcher's Update button** if a later official Spidy (0.8.9 or newer)
appears. It would replace Native Animation with official Spidy.

The CI zip includes the bHaptics key. Local test zips compile that key off.

## What to test

The same moves as Beta 4, plus inverted landings (and a grip catch), a kick or dive that starts
in Native Animation, a kick playtest near thugs, side flips on a held A (and a quick tap that
must stay a jump), and whether he still floats off a floor, perch or wall after a switch into
SpidyVR. Look for `kick: … hit` / `miss` / `no enemy in reach`, `beam:`, and
`unified feet lock (logging only):` in the log.

## Toggles (off plays like the previous build)

| Setting | Revision | Off equals |
| --- | --- | --- |
| `unified_handoff` | 29 | beta3r (except a web already out never predicts a landing) |
| `handstand_land_touch` | 30 | beta4a |
| `handstand_catch_loose` | 31 | beta4a (stricter catch) |
| `kick_finish` | 32 | beta4a (a mid-kick can be handed over) |
| `turn_off_asw` | 33 | beta4b (advice only; ASW is not turned off at launch) |
| `side_flip_hold` | 34 | beta4b (the side flip is a quick A tap) |
| `unified_feet_lock` | 35 | beta4b (the tracking floor stays on the shown eyes) |
