# Discord posts: 0.8.8-na-beta4 is CURRENT (drafts; the owner posts them himself)

Status: drafts only, nothing has been sent. Each post is under Discord's 2000-character limit.

## Post 1: announcement

# 🕸️ SpidyVR Native Animation 0.8.8-na-beta4 is the new CURRENT

This replaces 0.8.7-na-beta3p (b426479) and every beta3 test zip. It's on official Spidy 0.8.8, and the switch between Native Animation and SpidyVR finally stays 1:1 with your head.

- **Unified handoff:** the incoming body is already posed to your headset before the switch, control swaps in one frame, your momentum carries into the next, and you get control back within a few frames. The view stays locked to you. Off of UNIFIED HANDOFF plays like beta3r.
- **The body stays with you:** he isn't left a metre away in a "getting ready" pose after a switch.
- **Smoother landings and mid-air cuts:** landings wait for real touchdown, the hold lets go once his heading matches yours, and the view follows where you actually went after a cut.
- **Smoother physics webs:** a taut web no longer fights the rope pull (that mid-swing jitter). The hanging-line pull eases out, and the drag and fling are still there.
- **Built on official 0.8.8:** first-time VR setup and the comfort vignette are in.
- **On Meta Quest Link:** set Asynchronous Spacewarp to Disabled in Oculus Debug Tool. The launcher only reminds you; it does not change the setting.
- The Meta 1.210 / SteamVR stack-overflow crash fix, web grip, punch fists, the web in your hand, and the rest of the beta3 line are still in.

**Download:** https://github.com/tyronmiller55-spec/SpidyVR-NativeAnimation/releases/latest
File: `Spidy-0.8.8-na-beta4-win64-4155d10.zip`
SHA-256: `fd13031acb548ff55ee7195ecdb4478f881697cebddb518277c7f71835bbafc6`

Install and feedback details are in the next post 👇

## Post 2: install, known leftovers, feedback

**Installing Beta 4**
1. Download `Spidy-0.8.8-na-beta4-win64-4155d10.zip` from the release's **Assets**. Skip the "Source code" archives.
2. Extract it into a **new, writable folder outside the game install**, for example your Desktop. It unpacks to `Spidy-0.8.8-player-torso-4155d10`. Never copy files into the Spider-Man Remastered folder, and don't mix it with an older Spidy folder.
3. Run **Spidy Launcher.exe**, open **Native Animation**, and start VR with Link (or Virtual Desktop) already running.
4. On Meta Quest Link, set **Asynchronous Spacewarp** to **Disabled** in Oculus Debug Tool.

The launcher will not offer official 0.8.8 as an update (this build is already on 0.8.8). ⚠️ **If a later official Spidy (0.8.9 or newer) shows up, don't press the launcher's Update button.** It would replace Native Animation with official Spidy.

Your `spidy_vr.ini` carries over. UNIFIED HANDOFF is on by default.

**Still to polish:** point jumps, walking on beams, and high-speed or heavy landings can feel odd. Kicks and handstands still need work.

**What to send us**
- How the switch feels: jumps from the ground, landings from a swing or a fall, swings and zips.
- Anything off on point jumps, beams, or heavy landings.
- Problems: press **Copy for Discord** above the launcher's session log and paste it, plus the newest three files from the **reports** folder (and any `.mdmp`).

It's still a beta, so please tell us what you find. Thanks to Ilya and everyone behind Spidy! 🙏
