# 0.8.8-na-beta4: Native Animation Beta 4 (previous CURRENT)

This was **CURRENT** until **0.8.8-na-beta4.5** on December 5 ([checklist](NA_BETA4.5.md)). It is official Spidy 0.8.8 (`cf0b279`, first-time VR setup and a comfort
vignette) plus the Native Animation line through the November 29 beta3x playtest (`2389c77` on
`feat/087-next`), rebuilt on branch `feat/088-na-beta4`. Settings revision stays **29**. Off of
UNIFIED HANDOFF still equals beta3r (except a web already out no longer predicts a landing
mid-swing). Off of ROPE PHYSICS ON THE SWING still applies no pull.

The testers' previous CURRENT was [0.8.7-na-beta3p](NA_BETA3.md) (`b426479`). What changed since
then, and the official 0.8.8 notes, are in [CHANGELOG.md](CHANGELOG.md).

## What's new since beta3p (and official 0.8.8)

- **Unified handoff (on):** the incoming body is posed to the headset before the switch, control
  swaps in one frame, momentum carries into the next, and you get control back within a few frames.
  The heading is never written. Turning the toggle off plays like beta3r.
- **The body stays with you.** After a landing the view hold ends on a heading match, or at 200 ms,
  so the body is not left a metre away.
- **Physics webs:** the hanging line pulls along the arc while the web is taut, eases off when it
  goes taut, and no longer fights the swing or snaps off in one frame.
- **Web grip, punch fists, and web in hand** are in (on by default).
- **Meta Quest Link 1.210:** the 0xC00000FD stack overflow shortly after start is fixed. On Meta's
  runtime the launcher and start log advise setting Asynchronous Spacewarp to Disabled in Oculus
  Debug Tool (advice only; the game never writes that setting).
- **Official 0.8.8:** first-time VR setup, and a comfort vignette (off by default; the first-time
  setup can start a new player on Low).

## Known leftovers (polish, not this release)

The owner signed off on the November 29 beta3x session as CURRENT and also named leftover oddness
to come back to, without asking for a fix in this release:

- **Point jumps:** 22 in that session almost all passed 1:1. One jump at 534 s was logged as a
  4.2 m "teleport" shown step.
- **High-speed / heavy landings:** landings at 20–40 m/s often already passed at the swap. A few
  swaps missed on heading or a leftover body gap, and four landed swaps were 0.4–1.6 s after
  touchdown at nearly zero speed. The view stayed 1:1 (shown 0).
- **Walking on beams:** the owner felt some oddness; the logs have no beam-specific lines.
- **Kicks and handstands:** still later polish, as before.

## beta4a test zip (not CURRENT)

Local polish on branch `feat/088-na-polish` (`e2b695b`), built with `/workspace/spidy-local-build.sh beta4a`.
No Actions run. CURRENT is still 0.8.8-na-beta4 (`4155d10`). Settings revision stays 29. Off of UNIFIED
HANDOFF is unchanged.

The November 29 beta3x session (`/workspace/logs-beta3x`, `game-vr-20261129-123301`) was the sign-off
for Beta 4, and also the source for this pass:

- **Point-jump teleport.** 21 of 22 point jumps were 1:1. The one at 534.453–534.484 s showed a 4.24–4.39 m
  teleport. The body was already 4.17 m from the headset (a leftover landing). Unified still ran the classic
  180 ms eye blend, because a duration of 0 means that default, and after the 200 ms hold the view went onto
  the animation head. The next G→T adopted that gap. The blend is now skipped for real (`noBlendNs`), the view
  stays on the headset for the whole animation stint, and a missing shown view adopts the tracked eyes, not
  the animation head.
- **Late landings.** The 422–1578 ms “late” T→G swaps at ~0 m/s were second handoffs after an interrupted
  landing, not a late first touchdown. A point jump that fired on the same frame as a land (and never left
  the ground) held SpidyVR for 400 ms; a web cancel after a land did the same until the line let go. Under
  Unified, a stuck point jump hands back in 80 ms.
- **Heavy landings.** 57 vr→anim land stints. First-frame body residual was already a median 0.007 m. By frame
  +5 the last residual was a median 0.176 m, max 1.71 m / 49.5° (the 24.4 m/s web landing at 560.953 s). The
  landing clip runs the actor away after a clean swap, and the accidental 180 ms blend pulled the view about
  0.35 m a frame toward that body. A heading match no longer ends the hold while the body is still off the
  headset; the 200 ms cap still prevents a stuck hold.
- **Beams.** There is no dedicated beam state. Walking a beam goes through perch (pole, ledge, zip point),
  parkour, a game wall crawl, or being off the ground without the swing owning the air. A throttled `beam:`
  line now logs path, owner, yield, grounded, wall, perched, and speed, every 250 ms while that is true.
  Nothing obvious was safe to change without a session that has those lines.

The zip is `/workspace/animated-hybrid-build/Spidy-0.8.8-na-beta4a-win64-e2b695b.zip` (19,496,683 bytes,
89 files, SHA-256 `6858611ac99a7c13c612b63d3a76353e76070e51e344723d2b2d68298e4329a3`). Manifest check passed
against the last CI zip (beta3t). Local zips have no bHaptics key. The console should read `0.8.8-na-beta4a`.
Use a new folder, keep ASW off, and skip Update.

## beta4b test zip (not CURRENT)

Local kicks and handstands polish on the same branch `feat/088-na-polish` (`d80639f`), built with
`/workspace/spidy-local-build.sh beta4b`. No Actions run. CURRENT is still 0.8.8-na-beta4 (`4155d10`).
Tyron approved options 1, 2 and 4 of the kicks/handstands proposal (cards t77s540 / t77s544); option 3
(kick playtest near thugs) is a play session, not new feel code. Each feature has its own toggle, on by
default. Off of each one plays as beta4a. Settings revisions 30–32.

The November 29 beta3x session is still the numbers behind the looser catch (0 catches in about 60 tries):

- **Handstand landing touchdown** (`handstand_land_touch`, revision 30). 60 landing handoffs arrived with
  “touchdown input 0”: the catch machine ran before `sampleSwing`, so a hybrid T→G land used a later ground
  sample than the catch. On the owner swap's own frame the real touchdown is now re-fed (dt 0). Log:
  `handstand: landing touchdown judged on the owner swap`, then the usual catch / no-catch line. Off: as
  beta4a (that warning can still appear).
- **Easier handstand catch** (`handstand_catch_loose`, revision 31). Conservative gates from that session:
  catch angle 45° (was 60; ordinary 0° landings still fail “not inverted enough”), hands-over-head 5 cm
  (was 10; inverted ~124° landings failed on the hands), and a 500 ms window (55 windows closed at 250 ms
  in the session; the slider default is 400). A grip squeeze is a primary catch when you are inverted near
  the floor, even without a judged touchdown edge. Every attempt still logs catch or no-catch with reason,
  angle, and window time. Off: the sliders and the existing grip-hold path, as beta4a.
- **Kicks play out** (`kick_finish`, revision 32). A mid-kick animation (an air or swing kick, or a dive)
  is not handed to SpidyVR until it ends. A 1.2 s cap (a kick is typically under 0.7 s) stops it sticking.
  A grip cancel, a web, a point jump or a landing still takes the body at once. Logs: `kick plays out:
  holding the animation`, then `ended after N ms, anim->vr` or `cap after N ms, anim->vr`. Off: the jump
  timer or a kick gesture can still cut in at once, as beta4a. Kick hit/miss lines are already clear for
  the thug playtest: `kick: … start … aim=none (no enemy in reach)`, `kick: … hit …`, `kick: … miss
  (started N, hits N, misses N; … in the fight, nearest X m)`.

The zip is `/workspace/animated-hybrid-build/Spidy-0.8.8-na-beta4b-win64-d80639f.zip` (19,499,368 bytes,
89 files, SHA-256 `116b5ba2b9474dc12cf48b3d73b9f830d2513c376652223350ffec35d19ba8e8`). Manifest check passed
against the last CI zip (beta3t). Local zips have no bHaptics key. The console should read `0.8.8-na-beta4b`.
Use a new folder, keep ASW off, and skip Update. Feature commits `2d408b0`, `26cf6aa`, `d80639f`.

## Checklist

1. **Use this zip, not official 0.8.8 alone.** Extract it into a **new** folder. The console should
   read `0.8.8-na-beta4`. Keep ASW Disabled on Quest Link.
2. **Update button.** Official 0.8.8 is no longer offered as an update. If a later official Spidy
   (0.8.9 or newer) is offered, do not press Update: it would replace Native Animation with official
   Spidy.
3. **Play.** Jumps, landings, swings and zips should stay 1:1 with your head, with the body with you
   and no long glide. First-time setup and the comfort vignette should still work for a new player.
4. **Logs.** Press **Copy for Discord** above the launcher's session log and send it with the newest
   files from the reports folder (and `spidy-vr-start.log` if it is a start problem).
