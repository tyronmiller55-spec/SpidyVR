# 0.8.8-na-beta4.6: head follow in animations, wall contact, point-jump perch (local test)

This is a **local test zip** built from three changes the owner approved on Dec 14.
**CURRENT stays [0.8.8-na-beta4.5](NA_BETA4.5.md).** Branch feat/088-na-walls, on
[0.8.8-na-beta4.5.2](NA_BETA4.5.2.md) (a77b6d4). Settings revision **36**. Each change has its own
launcher switch, on by default. With a switch off, that part plays exactly like beta4.5.2.

The console, the launcher and the zip use **0.8.8-na-beta4.6**. This still compares as official
0.8.8, so do not press the launcher's Update button. Local zips have no bHaptics key, so haptics are
off, as usual.

## New switches (launcher)

| Row | Where | Key | Default |
|---|---|---|---|
| Head follow in animations | Native Animation | head_follow_animations | on |
| Wall contact | Legs, Walls (beta3e) | wall_contact | on |
| Wall run catch hold | Legs, Walls (beta3e) | wall_run_catch_hold_ms | 0 ms (at once) |
| Wall run catch speed | Legs, Walls (beta3e) | wall_run_catch_speed_cms | 0 (any speed) |
| Point-jump perch | Point jump (experimental) | point_jump_perch | on |

Revision 36 turns the three switches on once. A 0 you choose after that stays. To play exactly
like beta4.5.2, use docs/plans/spidy_vr-beta4b-restore.ini (it writes the three switches as 0).

## What changed

### A. Head follow in animations

During Native Animation clips your view rides Spider-Man's animated head again. On the ground it
follows ANIMATED HEAD's Full or Level. In the air it is level (Beta 4's softlock).
- It eases on from where your view was over about a quarter second, never more than 5 cm a frame.
- If his head jumps more than 0.5 m in one frame, the jump is never shown.
- If he ends up more than 1.5 m from your view, that clip goes back to your headset's eyes with no
  pop. The rig is put where your view was.
- Point jumps stay on your headset's eyes, so the 4.17 m teleport stays fixed.
- The right stick: on the head it turns the way Beta 4 did; on your headset's eyes it turns the way
  4.5.2 did.
- Your heading is never moved.

### B. Wall contact (SpidyVR's own walls, with Grip to stick)

- Push the left stick **any way** while you slide and you wall run that way. Before, only a push
  into the wall counted, and on a wall you stand on the stick is turned into the wall's plane, so
  the run never caught.
- Let go and the run carries on for 250 ms, then you slide again. The slide and the run crossfade
  over 250 ms.
- A squeeze, an open palm or a grip **only brakes**. You stick when the slide comes to a stop
  (under 0.5 m/s). All the brakes add up, capped at the wall brake's own strongest (32 m/s²).
- The slide pose shows on every slide, standing on the wall or in the air, with a slight forward
  lean, and holds steady.
- The wall run and wall crawl bodies show with Hand climbing off. The run uses SpidyVR's own
  stride. The game's own wall crawl is unchanged.

### C. Point-jump perch

- A point jump from the ground now waits up to 300 ms (was 80 ms) for the game's own takeoff. In
  the Dec 8 logs, all 33 ground launches hit the 80 ms limit; the game left the ground at +156 to
  +234 ms. A launch that leaves sooner (every wall launch) ends the wait at once.
- When a point jump ends with him standing still on something SpidyVR is holding him on (not a
  wall face), he is handed to the game as a landing, so the game's own perch takes him instead of
  him floating above it. A hold on a wall face (your own wall cling) is left alone.

## Install

Extract the zip into a **new, writable folder outside the game install**. Never copy files into the
Spider-Man Remastered folder, and do not mix it with another build's folder. Open **Spidy
Launcher.exe**, select **Native Animation**, and start VR with Link (or Virtual Desktop) already
running. The console should read 0.8.8-na-beta4.6, and the folder should end in the zip's sha7.

## What to test (headset)

1. **Clips on the ground.** Walk, land, do a ground move. Your view should ease onto his head (no
   jump), then follow it. Turn with the right stick during a clip.
2. **Landings from height and point jumps.** No view jump of a metre or more. A far landing should
   stay on your headset.
3. **Wall slide.** Hit one of SpidyVR's walls and slide. The slide pose should show and stay on.
   Push the stick along the wall, up, or down: you should wall run that way. Let go: a short carry,
   then a slide.
4. **Brakes.** While sliding, squeeze a grip with your palm on the wall, or hold an open palm. You
   should slow down, not stop at once, and stick only when you come to a stop.
5. **Hand climbing off.** Turn Hand climbing off and wall run / crawl. The bodies should show.
6. **Point jump to a perch** (a pole, a ledge, a zip point). The game's own perch should take you.
   You should not float above it.
7. **Each switch off.** It should play like beta4.5.2.

## Diag lines to look for

- head follow: on the animation head (gap X m)
- head follow: guard dropped (step X m) -> headset eyes
- head follow: off the animation head, the rig put on the view shown (X m)
- wall contact: on (catch hold 0 ms, catch speed 0.0 m/s)
- wall contact: run caught (stick X in the wall plane, X m/s along), #N
- wall contact: run dropped to a slide (stick let go 250 ms, X m/s along), #N
- wall contact: stuck, the slide came to a stop (X m/s, friction X m/s2)
- wall contact: stick in the wall plane X (slide|run, run blend X, friction X m/s2, X m/s along)
- point jump perch: still on SpidyVR's hold 250 ms after the launch (...) -> the game's perch (hand back)
- point jump perch: landed, owner <game perch | game landing | SpidyVR wall hold | SpidyVR hold | web | nothing seen>, N ms after the launch (point_jump_perch 1, wait 300 ms)
- point jump: still on the surface 300 ms after the launch (the game kept him there)

## Known limits

- None of this has been tried in a headset yet. The logic is covered by unit tests only.
- Head follow: the guard's offset goes into the eyes on the main thread, using that thread's view of
  his head. The render thread puts the eyes on its own copy of the head, so they can differ a little
  while the offset eases out. On the frame a clip first refuses a far gap, the stick may take the
  head-lock path for one frame.
- Wall contact: one open palm alone does not stop a slide down a vertical wall (it settles at about
  1.2 m/s), so it never sticks you by itself. Once stuck, you stay stuck until you leave the wall, as
  before.
- Point-jump perch: the hand-back only happens when SpidyVR is still holding him at the end of a point
  jump. Whether the game then plays its perch is up to the game.
- "Wall run catch speed" is read as a minimum slide speed (0 = any). The owner should confirm that.
