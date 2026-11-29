# Meta Quest Link ASW off (Nov 28 playtest)

The owner (t66u): logs in Drive Dev3 (`1mbsV8vQkAPf2R80pZolysPyB1MJXvmLA`); "I got it working smoothly, it seems like ASW needs to be off in Meta Link." Files were copied to `/workspace/logs-asw/`.

## What the logs show

None of the logs (console, diag, game, `spidy-vr-start.log`) mention ASW, spacewarp, or motion smoothing. ASW state cannot be confirmed from the files. There were no `0xC00000FD` dumps in this Nov 27–28 batch, so the files also cannot prove that ASW-on caused the Nov 25 stack overflows.

Sessions:

- **Nov 27 5:54 PM PT, beta3q `a4bc15c`:** Link dropped; no VR session.
- **Nov 27 5:55 PM PT:** no headset found.
- **Nov 27 5:56 PM PT, beta3q `a4bc15c`:** ~70 s, FOCUSED, first submit, later ~90 fps, Game closed.
- **Nov 27 5:59 PM PT, beta3q `a4bc15c`:** ~12.1 min, `GPU bridge started` before `begin session`, first submit at 2.64 s, median ~71 fps, "Stopping VR and restoring game hooks."
- **Nov 28 11:58 AM PT, beta3r `8d09dce`** (not beta3l `3baaecf`): ~50.2 min, Oculus 1.210.0, start log shows a 16 MB VR-thread stack and every GPU-create step, `GPU bridge started` at 0.86 s before `begin session` at 1.23 s, FOCUSED at 1.40 s, first submit at 2.33 s. Median 72.0 fps (mean 71.6, min 48.7 on a 5 s sample). Game log: "Quit request confirmed by user." Launcher exit `0xC0000409` (known non-crash).

## How to turn ASW off (official)

Meta's Oculus Debug Tool docs (updated Sep 28, 2026): Service → **(PC) Asynchronous Spacewarp** = `Disabled` (other values: Auto; Force 45fps, ASW disabled; Force 45fps, ASW enabled).

https://developers.meta.com/vr/documentation/native/pc/dg-debug-tool/

Install path: `C:\Program Files\Oculus\Support\oculus-diagnostics\OculusDebugTool.exe` (matches this owner's runtime under `C:\Program Files\Oculus\Support\oculus-runtime\`), or `C:\Program Files\Meta Horizon\Support\oculus-diagnostics\OculusDebugTool.exe` as Meta currently documents. Run as administrator. If the setting does not stick, use Service → Restart Oculus Service. Link updates can reset Debug Tool values.

There is no verified OpenXR extension or registry read in this project for ASW. Do not invent a detector. A low-risk follow-up is a launcher/start-log *advice* line when the runtime is Oculus, not an automatic disable.

## Built (0.8.7-na-beta3s, the owner approved in t67u)

When the OpenXR runtime name is Oculus / Meta Quest Link, the launcher Troubleshooting group, `spidy-vr-start.log` and the start console tell the player to set Oculus Debug Tool > (PC) Asynchronous Spacewarp = Disabled. Advice only: the game never writes that setting. No new setting, no play-feel change, no new migration revision for this advice (Unified handoff is revision 29 in the same build).
