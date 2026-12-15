# Wall system plan (Dec 14, 2026): WALL CONTACT for 0.8.8-na-beta4.6

Rebuilt for the repo after the original wall-system-plan.md was lost. Sources: the owner's Dec 14 answers
1-8 (as relayed in the build brief), docs/plans/logs-1214-analysis.md (the Dec 8 session), and the code
cited below. The Dec 10 handoff's section 4 (Plan B) was not readable by the build agent (a private
attachment), so this file records the design as built, not a copy of that section.

## Problems (Dec 8 logs, docs/plans/logs-1214-analysis.md)

| # | What the player saw | Cause in code | Evidence |
|---|---|---|---|
| B1.1 | The stick never turns a wall slide into a run | WALL RUN PUSH blends on -dot(move, n) > wall_feel::pushInto (swing.cpp wallMotion). stand_on_walls turns the stick into the wall's plane first (game_tracking.cpp: out.swing.move = surfaceTurn_.rotate(levelMove), and the runAhead_ stick on a wall run), so -dot(move, n) is ~0 | 0 run catches logged |
| B1.2 | A grip or squeeze sticks him at once mid-slide | Swing::stickInputs (grip > 0.65, palm at the wall) calls stickWall() and zeroes the along velocity; climbInputs' press calls stickWall() before the WALL BRAKE | owner report |
| B1.3 | Wall run / crawl bodies missing with hand climbing off | game_xr.cpp wallRunBody.update / wallCrawlBody.update gate on values.handClimb | hand_climb=1 for this owner, so not his cause |
| B1.5 | Slide pose flickers | game_xr.cpp slide pose gate needs !motion.standing and the airborne pose flag; leg_layers applies the wallSlide layer only when !in.air | 29 slide poses, median 0.22 s |

## The owner's decisions (Dec 14) and how each is built

1. **The run catches on the left stick in ANY direction, in the wall's plane.**
   wall_contact::stickPlane(move, n) = move + n*into + up*into (into = -dot(move, n), up the wall's
   up), limited to 1: the along-wall part plus the into-wall part turned up, as Swing::wallRun already
   maps it. The catch needs its length over 0.2 (Swing::climbInputs' own stick deadzone).
2. **Any stick hold starts the run at any speed.** Two sliders, both 0 by default:
   - "Wall run catch hold" (wall_run_catch_hold_ms, 0-500 ms, step 10). Maximum: twice the run's own
     250 ms release window; a hold longer than that reads as a missed catch.
   - "Wall run catch speed" (wall_run_catch_speed_cms, 0-1000 cm/s, shown 0.0-10.0 m/s, step 0.5 m/s): the
     slide must be at least this fast. Maximum: a slide down a vertical wall at the default 50% friction
     (wall_slide.hpp, 4.9 m/s^2 net) reaches 10 m/s in about 2 s, the longest slide that still reads as a
     slide; above it the catch would only work in falls. The stuck wall's walk is 6 m/s
     (SwingConfig::wallWalkSpeed) for scale.
   - Interpretation to confirm with the owner: "catch speed" is a minimum slide speed (0 = any speed).
3. **A squeeze, an open palm or a grip never sticks him; each is only a BRAKE. He sticks only when the
   slide comes to a stop.** The four friction paths become decelerations in one sum (wall_contact::Friction):
   - wall_slide.hpp's friction: slide_friction x gravity;
   - wall_feel::palms' still-palm drag: stickyRate x strength x palms x the stroke fade x speed (the
     stroke itself stays a push, wall_contact::palmStroke);
   - grip.hpp's WALL BRAKE: grip::brakeDecel(press) per climbing hand;
   - Swing::stickInputs' squeeze: now grip::brakeDecel(press) per squeezing hand, not stickWall().
   The sum is capped at today's strongest single term, the WALL BRAKE's total (grip::Config::aTotal,
   32 m/s^2). He sticks (stickWall) when the slide is under grip.hpp's stopSpeed (0.5 m/s) with a hand
   brake on, or the wall's own friction stopped it.
4. **The slide pose covers ALL slides, with a slight torso lean, and holds steady.** Wanted whenever the
   machine says slide (no standing, airborne-flag or across/down gates); the wallSlide leg layer may run in
   SpidyVR's air (under a kick or LEG CONTROL); upper body curl 0.12 rad on the torso channel
   (leg_layers::wallSlideTorso); held through a contact gap under 250 ms.
5. **WallRunBody / WallCrawlBody show with hand_climb OFF** (gated on hand_climb OR wall_contact).
   The camera's run view (rig.wallRunBody) is unchanged.
6. **SpidyVR's own run stride, not the game's native wall run.** The run uses Swing::wallRun and
   WallRunBody's stride; Surface::game (the game's crawl / run) is untouched.

Also: the slide pose and the run stride crossfade over 250 ms (the leg layer's fade; pose.runStride,
runBank and runLean scaled by the swing's run blend); on stick release the run holds 250 ms, then drops
to a slide.

## Structure

- include/spidy/wall_contact.hpp: State {none, slide, run, stuck}, Machine (catch, release hold, blend),
  stickPlane, Friction, brake, palmDrag, palmStroke. Tests: tests/wall_contact_tests.cpp.
- src/swing.cpp: Swing::contactMotion (the slide under wall_contact), stickInputs / climbInputs brakes.
- IPC: WallStickAsk v3 (40 bytes, flag bit 4 + catchHoldMs + catchSpeedCms); WallStickLive v2 (56 bytes:
  contact, catches, drops, runBlend, stickPlane, friction).
- src/game_xr.cpp: the ask, the diag lines, the slide pose, the bodies, the stride crossfade.
- Setting wall_contact (row "Wall contact", on; revision 36 turns it on once). Off plays as beta4.5.2.

## Diag lines

- wall contact: on|off (catch hold X ms, catch speed X m/s)
- wall contact: run caught (stick X in the wall plane, X m/s along), #N
- wall contact: run dropped to a slide (stick let go 250 ms, X m/s along), #N
- wall contact: stuck, the slide came to a stop (X m/s, friction X m/s2)
- wall contact: stick in the wall plane X (slide|run, run blend X, friction X m/s2, X m/s along) (1/s)

## Not covered / to check in the headset

- One still open palm at 100% does not stop a vertical slide by itself (its drag balances the net 4.9
  m/s^2 at about 1.2 m/s), so it never sticks him alone; two palms, a grip or a squeeze will.
- Once stuck, he stays stuck until he leaves the wall, as before (GRIP TO STICK).
- The crossfade of the bodies is approximate: WallRunBody switches on with the run state; the stride,
  bank and lean ramp in with the run blend and the legs' slide layer fades out over 250 ms.
