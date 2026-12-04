#!/usr/bin/env bash
# Local Windows player zip (no GitHub Actions). The owner, 28 November 2026 (t70u):
# test zips should not spend GitHub Actions minutes. See docs/DEVELOPMENT-local-build.md.
#   tools/local-build.sh <label>      e.g. beta3z
# Writes $SPIDY_ZIP_OUT/Spidy-<version>-na-<label>-win64-<sha7>.zip
set -euo pipefail

LABEL="${1:?usage: tools/local-build.sh <label>}"
HERE=$(cd "$(dirname "$0")" && pwd)
ROOT=$(cd "$HERE/.." && pwd)
TC=${SPIDY_TOOLCHAIN:-/workspace/wintoolchain}
BUILD=$TC/spidy-windows-ninja
OUT=${SPIDY_ZIP_OUT:-/workspace/animated-hybrid-build}
HOST_TOOLS=${SPIDY_HOST_TOOLS:-/workspace/spidy-toolchain}
LLD=${SPIDY_LLD_LINK:-/usr/lib/llvm-19/bin/lld-link}
export PYTHONPATH=${PYTHONPATH:-$HOST_TOOLS}
export SPIDY_LLD_LINK="$LLD"

# llvm-rc needs INCLUDE (winres.h). Prefer the splat's SDK and MSVC include dirs.
if [ -z "${INCLUDE:-}" ]; then
  SDK_INC=$(ls -d "$TC/splat/Windows Kits/10/Include/"* 2>/dev/null | sort | tail -1 || true)
  MSVC_INC=$(ls -d "$TC/splat/VC/Tools/MSVC/"*/include 2>/dev/null | sort | tail -1 || true)
  if [ -n "$SDK_INC" ] && [ -n "$MSVC_INC" ]; then
    export INCLUDE="$SDK_INC/um;$SDK_INC/shared;$SDK_INC/ucrt;$SDK_INC/winrt;$MSVC_INC"
  fi
fi

cd "$ROOT"
SHA7=$(git rev-parse --short=7 HEAD)
VERSION=$(sed -n 's/^project(Spidy VERSION \([0-9.]*\).*/\1/p' CMakeLists.txt)
NAME="Spidy-$VERSION-player-torso-$SHA7"
NINJA=${CMAKE_MAKE_PROGRAM:-$HOST_TOOLS/bin/ninja}
[ -x "$NINJA" ] || NINJA=$(command -v ninja)

echo "== dependencies (pinned, tools/bootstrap.ps1 -Observer)"
check_dep() { # dir tag commit url
  if [ ! -d "third_party/$1" ]; then
    git clone -q --depth 1 --branch "$2" "$4" "third_party/$1"
  fi
  local got; got=$(tr -d "[:space:]" < "third_party/$1/.git/HEAD")  # detached, pinned tag
  [ "$got" = "$3" ] || { echo "third_party/$1 is $got, expected $3"; exit 1; }
}
check_dep OpenXR-SDK release-1.1.49 977f6675bc0057d5a54ed290cb5c71c699b1c0ab https://github.com/KhronosGroup/OpenXR-SDK.git
check_dep imgui v1.92.9b f1cc2ae15e53a861a874c3034aae6798fde194ab https://github.com/ocornut/imgui.git
check_dep tact-cpp2 v2.7.1 d016a3f22a4c1e5b6b2192e3ed2224512a045a19 https://github.com/bhaptics/tact-cpp2.git
check_dep minhook v1.3.4 c3fcafdc10146beb5919319d0683e44e3c30d537 https://github.com/TsudaKageyu/minhook.git

echo "== configure"
cmake -S . -B "$BUILD" -G Ninja -DCMAKE_MAKE_PROGRAM="$NINJA" \
  -DCMAKE_TOOLCHAIN_FILE="$TC/clang-cl-xwin.cmake" -DCMAKE_BUILD_TYPE=Release \
  -DSPIDY_BUILD_XR=ON -DSPIDY_BUILD_OBSERVER=ON > "$TC/configure.log" 2>&1 || { tail -20 "$TC/configure.log"; exit 1; }

# lld-link wrapper: /MANIFESTUAC:NO when a user manifest is embedded (beta3v2 SxS fix).
# Re-apply after every configure: CMake can regenerate these files.
sed -i "s#-- ${LLD} #-- python3 $ROOT/tools/lld-link-uac-no.py #g" "$BUILD/CMakeFiles/rules.ninja"
# Static CRT for OpenXR's older CMake (-MD default); drop a host -lpthreads.
sed -i -E '/^  FLAGS = / s#(^| )-MD( |$)#\1-MT\2#g' "$BUILD/build.ninja" "$BUILD/CMakeFiles/rules.ninja"
sed -i -E 's#(^| )-lpthreads( |$)#\1\2#g' "$BUILD/build.ninja" "$BUILD/CMakeFiles/rules.ninja"

echo "== build"
cmake --build "$BUILD" -j"$(nproc)" > "$TC/build.log" 2>&1 || { rg -n "error|FAILED" "$TC/build.log" | head -20; exit 1; }

echo "== Linux helper tests"
LINUX_TESTS=${SPIDY_LINUX_TESTS:-/workspace/spidy-linux-tests}
if [ -d "$LINUX_TESTS" ]; then
  cmake --build "$LINUX_TESTS" -j"$(nproc)" > /tmp/spidy-linux-tests.log 2>&1 || { echo "linux tests build failed"; exit 1; }
  CTEST=${HOST_TOOLS}/bin/ctest
  [ -x "$CTEST" ] || CTEST=$(command -v ctest)
  (cd "$LINUX_TESTS" && "$CTEST" 2>&1 | tail -8) || true
fi
for suite in tests/*_protocol_tests.py; do
  if python3 -B "$suite" > /tmp/proto.log 2>&1; then echo "  ok   $suite"; else
    if rg -q "requires Windows|No module named 'winreg'" /tmp/proto.log; then echo "  skip $suite (needs Windows)"; else echo "  FAIL $suite"; cat /tmp/proto.log; exit 1; fi
  fi
done

echo "== package"
STAGE=$TC/package/$NAME
rm -rf "$TC/package"; mkdir -p "$STAGE/build/windows-ninja" "$STAGE/tools" "$STAGE/python" "$STAGE/docs/licenses" "$OUT"
cp "$BUILD/spidy_launcher.exe" "$STAGE/Spidy Launcher.exe"
for m in spidy_headset_probe.exe spidy_bridge.dll spidy_render_probe.dll spidy_ray_bridge.dll \
         spidy_movement_bridge.dll spidy_stereo_probe.dll spidy_render_memory.dll \
         bhaptics_library.dll spidy_haptics_test.exe; do
  cp "$BUILD/$m" "$STAGE/build/windows-ninja/"
done
TOOLS=$(sed -n "/^\$tools = @(/,/)/p" tools/package.ps1 | rg -o "'[a-z_0-9]+'" | tr -d "'")
for t in $TOOLS; do cp "tools/$t.py" "$STAGE/tools/"; done
for s in spidy-linux.sh spidy-steamvr.sh spidy-wivrn.sh; do
  sed 's/\r$//' "tools/$s" > "$STAGE/tools/$s"
done
PYZIP=$TC/cache/python-3.12.10-embed-amd64.zip
echo "4acbed6dd1c744b0376e3b1cf57ce906f9dc9e95e68824584c8099a63025a3c3  $PYZIP" | sha256sum -c - >/dev/null
python3 -c "import zipfile,sys; zipfile.ZipFile(sys.argv[1]).extractall(sys.argv[2])" "$PYZIP" "$STAGE/python"
printf '..\\tools\r\n' >> "$STAGE/python/python312._pth"
cp docs/PLAYERS.md "$STAGE/README.txt"
cp docs/WEB_BALL_DIAGNOSTICS.md "$STAGE/WEB_BALL_DIAGNOSTICS.txt"
SRC=$(git rev-parse HEAD)
python3 - "$STAGE/ACTION_FRAME_BUILD.txt" "$VERSION" "$SRC" <<'PY'
import sys
path, version, commit = sys.argv[1:]
lines = [
    f"Native Animation {version}, source {commit}",
    "Read README.txt for how to install and test this package.",
    "Extract the entire archive into a NEW writable folder; never mix DLLs or tools from another zip.",
    "Back up shared %APPDATA%\\Spidy settings/profiles before testing.",
    "Do not press the launcher Update button: it installs official Spidy over Native Animation.",
    "Older 0.8.5 playtest notes (ACTION_FRAME_PLAYTEST.txt and related) are historical context only.",
    "Read WEB_BALL_DIAGNOSTICS.txt for counter caveats; fired is not proof of a visible projectile or damage.",
]
open(path, "w", encoding="utf-8-sig", newline="\r\n").write("\n".join(lines) + "\n")
PY
cp docs/ACTION_FRAME_PLAYTEST.md "$STAGE/ACTION_FRAME_PLAYTEST.txt"
cp docs/FEEDBACK_CANCEL_PLAYTEST.md "$STAGE/FEEDBACK_CANCEL_PLAYTEST.txt"
cp docs/PLAYER_UPPER_TORSO_PLAYTEST.md "$STAGE/PLAYER_UPPER_TORSO_PLAYTEST.txt"
cp docs/NATIVE_ARM_FEEDBACK_PLAYTEST.md "$STAGE/NATIVE_ARM_FEEDBACK_PLAYTEST.txt"
cp docs/PLAYER_UPPER_TORSO_CONTRACT.md "$STAGE/PLAYER_UPPER_TORSO_CONTRACT.txt"
cp docs/LINUX.md "$STAGE/"
cp LICENSE "$STAGE/LICENSE.txt"
cp THIRD_PARTY_NOTICES.md "$STAGE/"
cp docs/licenses/* "$STAGE/docs/licenses/"
cp third_party/imgui/LICENSE.txt "$STAGE/docs/licenses/DearImGui-LICENSE.txt"
cp third_party/tact-cpp2/sdk/THIRD_PARTY_NOTICES.txt "$STAGE/docs/licenses/bHaptics-THIRD_PARTY_NOTICES.txt"
cp third_party/tact-cpp2/LICENSE "$STAGE/docs/licenses/bHaptics-LICENSE.txt"

ZIP=$OUT/Spidy-$VERSION-na-$LABEL-win64-$SHA7.zip
python3 - "$TC/package" "$NAME" "$ZIP" <<'PY'
import os, sys, zipfile
base, name, out = sys.argv[1:]
if os.path.exists(out):
    os.remove(out)
n = 0
with zipfile.ZipFile(out, "w", zipfile.ZIP_DEFLATED, compresslevel=9) as z:
    for folder, dirs, files in os.walk(os.path.join(base, name)):
        dirs.sort()
        for f in sorted(files):
            full = os.path.join(folder, f)
            z.write(full, os.path.relpath(full, base))
            n += 1
print(f"{n} files -> {out}")
PY

echo "== checks"
python3 - "$ZIP" <<'PY'
import hashlib, sys, zipfile, os
p = sys.argv[1]
z = zipfile.ZipFile(p)
bad = z.testzip()
names = [n for n in z.namelist() if not n.endswith("/")]
print(f"files: {len(names)}; testzip: {bad}")
print("sha256:", hashlib.sha256(open(p, "rb").read()).hexdigest())
print("bytes:", os.path.getsize(p))
PY
REF=${SPIDY_MANIFEST_REF:-$OUT/Spidy-0.8.7-na-beta3r-win64-8d09dce.zip}
if [ -f "$REF" ]; then
  python3 tools/check_pe_manifests.py --zip "$ZIP" --reference "$REF"
else
  echo "no manifest reference zip at $REF; skipped check_pe_manifests"
fi
