# Discord posts: 0.8.7-na-beta3p as CURRENT (drafts; the owner posts them himself)

Status: drafts only, nothing has been sent. The download link points at SpidyVR-NativeAnimation's releases/latest,
which still shows beta2 until the beta3p CURRENT release exists there (see the report). Each post is under
Discord's 2000-character limit. Format and tone follow the beta2 CURRENT release notes (no earlier Discord post
text was found on the box).

## Post 1: announcement (1692 characters)

# 🕸️ SpidyVR Native Animation 0.8.7-na-beta3p is the new CURRENT

This replaces 0.8.7-na-beta2 (1418992) and every beta3 test zip. Big ones:

- **Crash fix:** the 0xC00000FD crash 20–30 s in (on Link 1.210 and SteamVR) is fixed. The VR thread gets a 16 MB stack, and the eye-frame history moved off it.
- **HEAD LEVEL is now the default, and it keeps him with you:** with the default Hybrid and Headset first, the view stays level and turns only with you (headset, right stick, snap realign, recenter). After dodges, rolls, 180s and landings, Spider-Man turns back under your view, so you don't end up staring at his back. A saved FULL switches to LEVEL once. FULL is still there if you prefer it.
- **Smoother smoothing:** the camera smoothing now runs on a precise clock and steps once a frame.
- **Wall running is back:** near a wall you slide. Push the stick toward it to blend into a wall run, with **sticky palms**, **grip fling any way** off a wall, a **wall slide pose** for the legs, and **grip locks the wall jump** (A+B point jump still goes through).
- **Grip-held handstands:** squeeze grip upside down near the floor to lock the stance. Let go to push off.
- **Web in your fist:** a held line now comes out of the closed fist, and the hand closes around it (rope grip).
- The extra white line along the swing web is gone.

Every new piece has its own switch, on by default. Your `spidy_vr.ini` carries over.

**Download:** https://github.com/tyronmiller55-spec/SpidyVR-NativeAnimation/releases/latest
File: `Spidy-0.8.7-na-beta3p-win64-b426479.zip`
SHA-256: `3e725db0fd5f5161f5ea50087dd23c193c6c874c90afcd16326add37a471221f`

Install and feedback details are in the next post 👇

## Post 2: install, more changes, feedback (1660 characters)

**Installing beta3p**
1. Download `Spidy-0.8.7-na-beta3p-win64-b426479.zip` from the release's **Assets**. Skip the "Source code" archives.
2. Extract it into a **new, writable folder outside the game install**, for example your Desktop. It unpacks to `Spidy-0.8.7-player-torso-b426479`. Never copy files into the Spider-Man Remastered folder, and don't mix it with an older Spidy folder.
3. Run **Spidy Launcher.exe**, open **Native Animation**, and start VR with Link (or Virtual Desktop) already running.

⚠️ **Don't press the launcher's Update button.** It installs official 0.8.8 over Native Animation.

**Also new since beta2 (beta3 series):** Showtime's automatic camera split by kind, double-tap A to flip upside down, full-length webs that wrap round edges with rope physics (weight and drag sliders), reel out (double tap and hold the reel trigger), point jump cancels wall grabs, grip to stick on walls, and kicks that lunge at an enemy, chamber and lean, with a target ring and controller ticks. Crime Run is in the package, off by default.

**What to send us**
- How HEAD LEVEL feels after dodges, rolls, turn-arounds and landings: does he turn back under you?
- Kicks on real thugs: do they land?
- Wall runs, slides, flings and handstands.
- Problems: press **Copy for Discord** above the launcher's session log and paste it, plus the newest three files from the **reports** folder (and any `.mdmp`).

The newest pieces (LEVEL keeps him with you, the smoothing fix, the wall slide pose, the grip jump lock and the held line) are new to the headset. It's still a beta, so please tell us what you find. Thanks to Ilya and everyone behind Spidy! 🙏
