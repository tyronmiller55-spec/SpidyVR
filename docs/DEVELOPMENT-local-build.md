# Local Windows test zips (no GitHub Actions)

The owner, 28 November 2026 (t70u): test zips should not spend GitHub Actions minutes.
Run CI only when we publish CURRENT, and only if the owner asks.

`tools/local-build.sh <label>` (same script as `/workspace/spidy-local-build.sh` on the work box) builds the
same player layout as `tools/package.ps1`. The zip has **89 files** before beta3y and **90 files from beta3y**
(after `tools/asw_off.py` was added), under `Spidy-0.8.7-player-torso-<sha7>/`, and is written to
`/workspace/animated-hybrid-build/Spidy-0.8.7-na-<label>-win64-<sha7>.zip`.

## How it is compiled

- **Compiler:** clang-cl 19 + lld-link + llvm-rc, targeting `x86_64-pc-windows-msvc`.
- **CRT and SDK:** [xwin](https://github.com/Jake-Shadle/xwin) 0.10.0 splat in clang-cl's
  `/winsysroot` layout, kept under `/workspace/wintoolchain/` (not a disposable
  `.cache` / `build` / `dist` folder).
- **CMake + Ninja** with `/workspace/wintoolchain/clang-cl-xwin.cmake`. The Windows
  objects live in `/workspace/wintoolchain/spidy-windows-ninja`.
- **Dependencies:** the same pins as `tools/bootstrap.ps1 -Observer` (OpenXR 1.1.49,
  Dear ImGui 1.92.9b, bHaptics 2.7.1, MinHook 1.3.4) in `third_party/` (gitignored).
- **Static CRT (`/MT`).** OpenXR's older CMake still defaults to `-MD`; the script
  rewrites those flags in the Ninja files after every configure so the loader
  matches our binaries.
- **SxS manifest (`/MANIFESTUAC:NO`).** CMake's `vs_link_exe` embeds
  `apps/launcher/launcher.manifest` with `/MANIFEST:EMBED` and `/MANIFESTINPUT`,
  but not `/MANIFESTUAC:NO`. lld-link then merged its default UAC fragment and
  wrote `ms_asmv1:level` / `ms_asmv1:uiAccess` on `requestedExecutionLevel`,
  which Windows rejects as a side-by-side configuration error (14001). The
  script points every `lld-link` at `tools/lld-link-uac-no.py`, which adds
  `/MANIFESTUAC:NO` when a user manifest is present. After packing,
  `tools/check_pe_manifests.py` fails the build if a shipped PE has a broken
  manifest or a CRT import the last CI zip (default
  `Spidy-0.8.7-na-beta3t-win64-abbe2e2.zip`) does not.
- **WinRT headers:** on a case-sensitive filesystem, the script adds Pascal.Case
  symlinks (`Windows.Media.Control.h`) next to the SDK's lowercase names.

## What it is not

This is not a byte-for-byte MSVC CI binary. A local zip of the beta3t sources had
the **same file names** as the matching CI zip of that source (89 before beta3y, 90 from beta3y);
a local zip of the beta3t sources had the same 89 file names as
`Spidy-0.8.7-na-beta3t-win64-abbe2e2.zip`; compiled binaries were somewhat larger
(clang-cl vs MSVC). The shipped `bhaptics_library.dll` matched byte-for-byte.

Other caveats:

- Unsigned, like a `publish=false` CI run without signing secrets.
- No bHaptics app id/key in the local environment, so body haptics are compiled
  off (the DLL still ships). Official CI is the same when those secrets are unset.
- The packager does not run the embeddable `python.exe` import check (that exe
  is Windows-only). It does pin the 3.12.10 embed zip by SHA-256.
- Host Linux `libpthread` can show up as `-lpthreads` during configure; the
  script strips it. lld-link would ignore it anyway.
- Linux helper tests that can run here (the unified-handoff header test, and the
  protocol tests that do not import `winreg`) are run as part of the script.
  `core_tests` and most protocol suites need Windows.


## Dec 4 pitfalls (re-creating the toolchain)

The box was replaced before beta3y, and the toolchain had to be rebuilt. These are easy to miss:

- **WinRT header case.** On a case-sensitive filesystem, add Pascal.Case symlinks next to the SDK's
  lowercase names, e.g. `Windows.Media.Control.h`. Keep the `.h` extension lowercase. `weakreference.h`
  also needs lowercase symlinks across the splat.
- **`INCLUDE` for llvm-rc.** The resource compile needs `INCLUDE` set to the SDK `um`, `shared`, `ucrt`,
  `winrt` and MSVC include dirs, or `winres.h` is not found.
- **Re-apply `-MD` → `-MT` after every configure.** OpenXR's older CMake still defaults to `-MD`. CMake
  can regenerate the Ninja files and restore it; the script must patch `FLAGS` lines again after each
  configure, and point `lld-link` at `tools/lld-link-uac-no.py`.
- **Paths.** Defaults are `/workspace/wintoolchain` (toolchain and objects), `/workspace/animated-hybrid-build`
  (zips), and this repo as the source. Override with `SPIDY_TOOLCHAIN` and `SPIDY_ZIP_OUT`.

## Do not start Actions for a test zip

The only workflow in this repo is `.github/workflows/release.yml`. It starts on
**tag pushes** matching `vX.Y.Z`, or on **workflow_dispatch**. A push to
`feat/087-next` does not start it. Do not run `gh workflow run` for a test
build. Do not edit the workflow file.

## One-shot

```bash
tools/local-build.sh beta3y
# on the work box, the same script is also /workspace/spidy-local-build.sh
```
