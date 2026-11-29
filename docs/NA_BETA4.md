# 0.8.8-na-beta4: Native Animation Beta 4 (CURRENT)

This is **CURRENT**. It is official Spidy 0.8.8 (`cf0b279`, first-time VR setup and a comfort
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
