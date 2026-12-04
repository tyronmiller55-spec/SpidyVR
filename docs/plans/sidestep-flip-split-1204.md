# Sidestep vs side flip: split options (Dec 4, research only)

The owner, t172u: "Let's fix that sidestep conflict." Nothing here is built. Each option changes how
the moves feel, so it needs the owner's pick first. Whatever is picked gets its own toggle, ON by
default. With the toggle OFF it plays as beta3z. It also gets settings revision **31**.

## The conflict today (beta3z)

On the ground, under the animation, three moves read the left stick and A:

| Move | Input | Source |
| --- | --- | --- |
| QUICK SIDESTEP | Left stick **flicked** (under 0.30 to over 0.80 within 80 ms), 55-100° off ahead, then A within 120 ms | `include/spidy/sidestep.hpp` (`flickSeconds .08`, `aSeconds .12`, `sidewaysMin/Max 55/100`) |
| Side flip (tap) | Left stick **held** at 0.8 or more, 55-100° off ahead, steady 150 ms, then an A **tap** let go of within 180 ms, under 3 m/s | `include/spidy/ground_flip.hpp` `TapTrigger` (`deflect .8`, `steadySeconds .15`, `tapSeconds .18`, `maxSpeed 3`) |
| Front/back flip (tap) | The same tap, with the stick within 25° of ahead or behind, under 2 m/s | `TapTrigger` (`straightDegrees 25`, `straightMaxSpeed 2`) |
| Front/back flip (flick) | **Right** stick flicked up or down (35° cone), then A within 150 ms | `ground_flip.hpp` `Trigger` |

Both side moves use the same 55-100° band. The sidestep runs first in `game_xr.cpp` and takes the A.
A flick that lands and stays held is both a sidestep flick and, 150 ms later, a held stick. Which move
fires depends on whether A comes inside 120 ms (sidestep) or after 150 ms (flip). A tapped side-flip A
that would be a jump is held back up to 180 ms. Nothing in either move tells the player which one they
are about to get.

Inputs that are already taken: right stick sideways is the **snap turn** (and HYBRID's rear snap). It
is excluded from right-stick flips on purpose (`ground_flip.hpp:14`). **B** is the game's dodge. **A+B**
(or B then A) is the point jump chord. **Y+X** is the leg hold (kicks, flail). The sidestep is already
refused while B is down or a point-jump chord is charging.

## Log evidence (the owner's sessions on this box, Nov 18-27)

The Dev - SpidyVR Drive folder listed no files readable to this connection (the folder shows
`readable: false`). No beta3y/beta3z session is on the box. The newest logs here are Nov 18-27
(`/workspace/drive-1118c` through `drive-1127b`). Totals:

- `sidestep: fire`: **2** (Nov 18 17:12, Nov 19 02:23).
- `ground flip: side flip right`: **2** (the same two sessions). No side flip left.
- `ground flip: front flip`: **8**.
- `sidestep: denied`: **48**. Of these, 18 were "not the animation's ground", 12 "the game's
  floor-crawl flag", 8 "forward flick", 6 "B held", 3 "not sideways" and 1 "takeoff". "not in play" is
  counted separately below.
- `sidestep: denied not in play`: **5**.
- No `ground flip: denied` lines. The Nov 26-27 sessions have almost no lines from either move (2
  sidestep denials).

The log does not show what the player meant. There is no line for "a sidestep fired where a flip was
held" or for a held-back A going on as a jump. The 11 "forward flick" / "not sideways" denials are
flicks near the band's edge. They could have been either move. **No misfire can be proven from these
logs.** The conflict is in the design: the same band, the same button, and timing as the only
difference. A new session with both moves tried on purpose would confirm it. Options 1-3 add a log
line naming the winner (`move split: sidestep/side flip, stick held N ms`).

## Options

### 1. Side flips move to the right stick, flicked sideways while A is held (recommended)

- **New input:** hold A (a jump starting), then flick the right stick left or right within 150 ms
  of the press. A flick with no A held stays the snap turn.
- **Removes:** the left-stick side-tap flip. The left stick + A on the side is then only the
  sidestep. The forward/back taps and the right-stick up/down flips stay.
- **Conflicts:** the snap turn on the right stick sideways. It is resolved by A being held. The
  snap turn would still fire if the flick comes first. The flip's flick would have to swallow the
  snap for that one frame (the snap turn reads the stick in `game_xr.cpp`, as the rear snap is
  excluded today). It does not touch B, A+B or Y+X.
- **Toggle:** `side_flip_right_stick=1` (launcher row "Side flips on the right stick"). OFF is the
  beta3z tap. Revision 31 turns it on once.
- **Why:** each move gets its own stick, and neither depends on timing.

### 2. Side flips need A held, not tapped

- **New input:** left stick held to a side 150 ms, then **A held 250 ms** or more on the ground
  (charged), released to flip. A tap stays the jump or the sidestep.
- **Removes:** the 180 ms held-back A on taps. A quick side jump is never delayed.
- **Conflicts:** POINT JUMP's hold-B-then-A and the charged leap (`chargeJump`) both use a held A.
  The charged leap would have to give way under a held side stick. The flip also comes later
  (charge plus release).
- **Toggle:** `side_flip_hold=1`. OFF is the beta3z tap. Revision 31.

### 3. Steady stick picks the flip; only a fresh flick is a sidestep

- **New input:** no new buttons. If the left stick has been held in the side band 150 ms or more
  when A comes, the A always goes to the side flip, and the sidestep stands aside. A flick with A
  within 120 ms is still the sidestep.
- **Removes:** nothing. It only sets the order.
- **Conflicts:** a flick that is held too long before A becomes a flip, not a sidestep. The two
  are still separated only by timing, but it is now one clear rule.
- **Toggle:** `side_flip_priority=1`. OFF is beta3z (sidestep first). Revision 31.
- **Why:** this is the smallest change, but the move still depends on timing.

### 4. Sidestep only on a double flick

- **New input:** flick the left stick to the same side twice within 300 ms, then A (or just the
  second flick, with no A).
- **Removes:** the single-flick sidestep. The side tap stays the flip.
- **Conflicts:** none with buttons. The sidestep is harder to do and slower (the owner asked for
  "something quicker" on Nov 12).
- **Toggle:** `sidestep_double_flick=1`. OFF is beta3z. Revision 31.

## Recommendation

**Option 1.** It removes the overlap rather than reordering it. The sidestep stays as quick as the
owner asked for on Nov 12. B, the A+B point jump and the Y+X legs are untouched. The one cost is
handling the snap turn when A is held. If the owner would rather not touch the right stick,
**Option 3** is the low-risk fallback.

Both need a headset check: try 10 sidesteps and 10 side flips each way, then send the logs.
