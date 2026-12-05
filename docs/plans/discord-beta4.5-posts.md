# Discord posts: 0.8.8-na-beta4.5 is CURRENT (drafts; the owner posts them himself)

Status: drafts only, nothing has been sent. Each post is under Discord's 2000-character limit.
Status updated Dec 5 after CURRENT was published. Nothing has been sent.

## Post 1: announcement

# 🕸️ SpidyVR Native Animation 0.8.8-na-beta4.5 is the new CURRENT

This replaces 0.8.8-na-beta4. It's still on official Spidy 0.8.8, with the Beta 4 polish and a few new tools from the 0.8.7 test line.

- **Point jumps, landings and beams:** the view stays on your headset during a Native Animation clip (no more 4 m teleport on a point jump), a jump that fires as you land hands back quickly, heavy landings no longer tug the view, and the log now records beam and perch lines.
- **Handstands and kicks:** the catch finally sees the real touchdown, the window is a bit looser (45°, hands 5 cm over your head, 500 ms, or a grip squeeze on the way in), and a kick or dive that starts in Native Animation is allowed to finish before SpidyVR takes over.
- **ASW off at launch:** on Meta Quest Link, the launch now turns Asynchronous Spacewarp off for you (Turn off ASW, on by default). You can still set it to Disabled in Oculus Debug Tool to confirm. Off of the switch is the old advice-only reminder.
- **Side flips on a held A:** with Directional flips, hold the left stick to a side, hold A and let go 0.25 to 0.5 s after the press. A quick tap is still the jump; a long hold is still the charged leap.
- **Pin feet at a switch:** after a handoff into SpidyVR, your floor can sit on Spider-Man's feet (every switch, the default) so he doesn't float off the ground, a perch or a wall. Surfaces only fades the offset away by touchdown in the air. Off plays like Beta 4.

**Download:** https://github.com/tyronmiller55-spec/SpidyVR-NativeAnimation/releases/latest
File: `Spidy-0.8.8-na-beta4.5-win64-161985f.zip`
SHA-256: `a0fcf5be94809f7faade1b728d09aafb4d75c281f31fb4e33d96308caa233282`

Install and the Update-button warning are in the next post 👇

## Post 2: install, Update warning, feedback

**Installing Beta 4.5**
1. Download `Spidy-0.8.8-na-beta4.5-win64-161985f.zip` from the release's **Assets**. Skip the "Source code" archives.
2. Extract it into a **new, writable folder outside the game install**, for example your Desktop. Never copy files into the Spider-Man Remastered folder, and don't mix it with an older Spidy folder.
3. Run **Spidy Launcher.exe**, open **Native Animation**, and start VR with Link (or Virtual Desktop) already running. The console should read `0.8.8-na-beta4.5`.
4. On Meta Quest Link, **Turn off ASW (Quest Link)** is on and tries to disable Asynchronous Spacewarp at launch. You can still set **(PC) Asynchronous Spacewarp** to **Disabled** in Oculus Debug Tool if you want to confirm it.

The launcher will not offer official 0.8.8 as an update (this build already compares as 0.8.8). ⚠️ **If a later official Spidy (0.8.9 or newer) shows up, don't press the launcher's Update button.** It would replace Native Animation with official Spidy.

Your `spidy_vr.ini` carries over. New switches come on once; a choice you already made is kept. To play this build as Beta 4b, use the beta4b restore ini in the repo (`turn_off_asw=0`, `side_flip_hold=0`, `unified_feet_lock=0`).

**What to send us**
- How the switch feels, especially landings, point jumps, beams, inverted landings, kicks near thugs, side flips, and whether he still floats off a floor after a switch.
- Problems: press **Copy for Discord** above the launcher's session log and paste it, plus the newest three files from the **reports** folder (and any `.mdmp`).

It's still a beta, so please tell us what you find. Thanks to Ilya and everyone behind Spidy! 🙏
