# beta3l VR crash: findings from the Nov 26 Dev3 logs (read-only)

Analyzed Thu Nov 26, 2026, ~9:30–9:50 AM PT. Downloads: `/workspace/drive-1126a/Dev3/` (first pull) and `/workspace/drive-1126b/Dev3/` (re-pull after the SteamVR test). Helper scripts: `/workspace/plans/tools/`.
Nothing was changed in the repo, pushed, or built. The CI artifact for run 45716813398 (3baaecf) was downloaded to `/workspace/drive-1126a/art/`. Its DLLs match the dumps (same timestamp 1795647416 and image size).

## Sessions in the folder (all Nov 26; no Nov 25 files remain there)
| Session (PT) | Runtime | Build (console) | Result |
|---|---|---|---|
| 07:34:15 | Meta Quest Link, Oculus 1.210.0, 37 ext | 0.8.7-na-beta3l (commit 3baaecff59), `C:\Games\Spidy-0.8.7-player-torso-3baaecf` | VR started, 610 frames submitted, session went to STOPPING at 15 s, game closed normally (no crash) |
| 07:35:30 | Link 1.210.0 | beta3l 3baaecf | VR started, 655 submitted, closed normally (no crash) |
| 07:38:11 | Link 1.210.0 | beta3l 3baaecf | VR started, 795 submitted, **0xC00000FD at 07:38:41** (~30 s), dump 07-38-41 |
| 07:39:03 | Link 1.210.0 | beta3l 3baaecf | VR started, first-person cutscene, "VR active", **0xC00000FD at 07:39:38**, dump 07-39-38 |
| 09:33:45 | SteamVR | — | launch cancelled before the game started |
| 09:34:23 | **SteamVR/OpenXR "in Meta compatibility mode" 2.18.4**, 42 ext, headset "SteamVR/OpenXR : oculus" | beta3l 3baaecf | VR started (first submit at frame 75, 7.5 s), "VR active" in the cutscene, **0xC00000FD at 09:35:27**, dump 09-35-28 |

The NVIDIA driver is the same one in every dump: nvwgf2umx.dll from nvdmi.inf_amd64_7453e343317ef197, timestamp 1795220763. Every game log also logged very low available RAM at the crash: 0.6, 0.5 and 0.1 GB free of 15.5 GB. That needs its own look, but it does not cause a stack overflow.

## Start log
`spidy-vr-start.log` is rewritten on every launch.
- **First pull (07:39 Link session):** `GPU bridge started` at 1.297 s appears *before* `begin session XrResult=0` at 1.828 s, as beta3l intended. That session's last lines are:
```
[   2.937] vr start: frame 25 acquire ok
[   2.937] vr start: frame 25 copy drawing eye images
[   2.969] vr start: frame 25 copy drawn=1
[   2.984] vr start: frame 25 end calling xrEndFrame layers=1 shouldRender=1 views=1 ready=1 drawn=1
[   3.000] vr start: frame 25 end ok submitted=1 layers=1
[   3.000] vr start: first headset frame submitted, stopping per-frame traces
[   3.000] stage: frames reaching the headset - the game's screen
[   7.265] stage: running (300 frames submitted) - the game's screen
```
- **Re-pull (SteamVR session):** the log ends with `frame 75 end ok submitted=1`, then `first headset frame submitted`, then `[12.172] stage: running (300 frames submitted)`.
- **Conclusion:** no start step dies any more. **beta3l fixed the VR-start crash.** The overflow now happens 20–30 s later, in the cutscene or gameplay, on both runtimes.

## Dumps (tools/inspect_minidump.py plus a deeper stack scan; candidates only, not an unwound stack)
| Dump | Exception | Leaf fault | Exception-stream thread | Thread that owns the overflowing stack |
|---|---|---|---|---|
| 07-38-41 | 0xC00000FD | ucrtbase.dll+0x17645 | 23816 (the game's crash-handler/log thread) | 16724 |
| 07-39-38 | 0xC00000FD | spidy_ray_bridge.dll+0x97ff7 (a 0x10-frame helper; rax=0x1790 probe, looks like __chkstk) | 22176 | 30672 |
| 09-35-28 (SteamVR) | 0xC00000FD | ntdll.dll+0x12f0b3 | 21756 | 36748 |

The leaf frames differ, so the leaf is not the bug. What all three share:
- The faulting RSP sits on a thread whose stack is **1 MB** (the Windows default). The fault comes at about 1003–1008 KB used.
- Outermost frames: `kernel32+0x2dda7` / `ntdll+0xc9c5c` (thread start), then **spidy_stereo_probe.dll function 0xe6730–0xf1190**. Its x64 unwind data (.pdata) gives a **fixed frame of 0xd8af0 = 867 KB**. No other function in the DLL comes close; the next largest is 131 KB.
- Inside that frame, each stack holds 257–259 copies of a 3224-byte record that begins with `0x57464c54` / version 1. That is `game_swing::WebFlightData`, a member of `NativeEyeFrame`. So the 867 KB frame is mostly `NativeEyeHistory history;` (`std::array<NativeEyeFrame, 256>`), held on the VR worker's stack. In source that is `src/game_xr.cpp:2088` inside `DWORD WINAPI run(void*)` (line 1162). The thread is started at `src/game_xr.cpp:15315` with `CreateThread(nullptr, 0, run, ...)`, which gets the default 1 MB.
- That leaves about **150 KB** for everything the VR thread calls. Below it, the dumps show LibOVRRTImpl64_1 (Link) or vrclient_x64 (SteamVR), plus d3d11, D3D12Core, nvwgf2umx, D3DCompiler_47 (SteamVR dump) and our ray_bridge, until the guard page is hit.
- The earlier start-time dumps (nvwgf2umx +0x315331 / +0x396e7e, called from `prepare()` mid-frame) fit the same picture: a deep driver call on top of an 867 KB frame. The Nov 25 dumps are not on this box, so this is **not verified** against them.

## Bisect results
- **SteamVR:** the test was SteamVR "in Meta compatibility mode", with the headset reported as `oculus`. It crashed the same way: same thread, same 867 KB frame. So the crash is **not specific to Link 1.210**. A Quest headset under SteamVR still goes through Meta's driver stack, so this is not a fully independent runtime. Still, the overflowing frame is ours either way.
- **Official 0.8.7 / 0.8.8:** no test in the folder. Upstream v0.8.7 and v0.8.8 also keep `std::array<NativeEyeFrame, 256>` on the run() stack. NA's NativeEyeFrame grew on Nov 22–23 (6c6600c kick target ring, d5c3617 Crime Run beacons and HUD). Whether official is just under the limit is unknown.
- **Virtual Desktop as the runtime:** not tested.

## Why it worked before (hypothesis, not proven)
The margin was always thin: about 150 KB under 1 MB. Two plausible causes, either or both:
- Oculus 1.210 uses more stack in-process, through LibOVRRTImpl64 and its D3D11/NVIDIA interop.
- NativeEyeFrame grew on Nov 22–23.

## Recommended next step (a code change, no effect on play feel)
This is handoff §9 option 5a, "dedicated thread with a large stack", and the evidence now names the cause.
1. `src/game_xr.cpp:15315`: start the VR worker with a large reserve, for example `CreateThread(nullptr, 16u << 20, run, nullptr, STACK_SIZE_PARAM_IS_A_RESERVATION, nullptr)` (16 MB reserved, committed on demand).
2. Better long term, in the same or the next commit: move `NativeEyeHistory` (and other large members of run()'s state) to the heap, e.g. `auto history = std::make_unique<NativeEyeHistory>()`, so the frame is no longer about 867 KB.
3. Optional diagnostic: log the worker's stack bounds (`GetCurrentThreadStackLimits`) once in the start log, so a future dump can be checked against them.

Then ask the owner to run the new build on Link 1.210 for more than 60 s through a cutscene, plus one SteamVR run. Official 0.8.8 and Virtual Desktop tests are no longer needed to decide the fix; they are optional extra data. Separately, the very low free RAM at crash time (0.1–0.6 GB) is worth watching.
