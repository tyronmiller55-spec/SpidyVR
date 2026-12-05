#!/usr/bin/env bash
# Build a Spidy Windows player zip on this Linux box (clang-cl + lld-link + xwin),
# without GitHub Actions. Usage: /workspace/spidy-local-build.sh <label>
# Writes /workspace/animated-hybrid-build/Spidy-0.8.8-na-<label>-win64-<sha7>.zip
# Docs: /workspace/SpidyVR/docs/DEVELOPMENT-local-build.md
set -euo pipefail

LABEL="${1:-}"
if [[ -z "$LABEL" ]]; then
  echo "usage: $0 <label>   e.g.  $0 beta3u" >&2
  exit 2
fi

ROOT="${SPIDY_ROOT:-/workspace/SpidyVR}"
TOOL="${SPIDY_TOOLCHAIN:-/workspace/wintoolchain}"
XWIN="${SPIDY_XWIN:-$TOOL/xwin-winsysroot}"
WIN_BUILD="$TOOL/spidy-windows-ninja"
OUT_DIR="${SPIDY_OUT:-/workspace/animated-hybrid-build}"
jobs="$(nproc)"

need() { command -v "$1" >/dev/null || { echo "missing $1" >&2; exit 1; }; }
need cmake; need ninja; need git; need python3
need clang-cl-19; need lld-link-19; need llvm-rc-19; need llvm-lib-19; need llvm-mt-19

if [[ ! -x "$TOOL/xwin" ]]; then
  echo "downloading xwin 0.10.0"
  mkdir -p "$TOOL"
  tmp=$(mktemp -d)
  curl -sL "https://github.com/Jake-Shadle/xwin/releases/download/0.10.0/xwin-0.10.0-x86_64-unknown-linux-musl.tar.gz" \
    | tar -xz -C "$tmp"
  cp "$tmp"/xwin-0.10.0-x86_64-unknown-linux-musl/xwin "$TOOL/xwin"
  chmod +x "$TOOL/xwin"
  rm -rf "$tmp"
fi

if [[ ! -d "$XWIN/VC/Tools/MSVC" ]]; then
  echo "xwin splat (clang-cl /winsysroot layout) into $XWIN"
  "$TOOL/xwin" --accept-license --manifest-version 16 splat \
    --use-winsysroot-style --preserve-ms-arch-notation --include-debug-libs \
    --output "$XWIN"
fi
python3 "$TOOL/casemap-winrt-headers.py" "$XWIN"

# Pinned third_party (same commits as tools/bootstrap.ps1 -Observer).
clone_pin() {
  local dest=$1 url=$2 branch=$3 pin=$4
  if [[ -d "$dest/.git" ]]; then
    local got
    got=$(git -c safe.directory="$dest" -C "$dest" rev-parse HEAD)
    if [[ "$got" != "$pin" ]]; then
      echo "PIN MISMATCH $dest got $got want $pin" >&2
      exit 1
    fi
    return
  fi
  git clone --depth 1 --branch "$branch" "$url" "$dest"
  local got
  got=$(git -c safe.directory="$dest" -C "$dest" rev-parse HEAD)
  if [[ "$got" != "$pin" ]]; then
    echo "PIN MISMATCH $dest got $got want $pin" >&2
    exit 1
  fi
}
mkdir -p "$ROOT/third_party"
clone_pin "$ROOT/third_party/OpenXR-SDK" https://github.com/KhronosGroup/OpenXR-SDK.git release-1.1.49 977f6675bc0057d5a54ed290cb5c71c699b1c0ab
clone_pin "$ROOT/third_party/imgui" https://github.com/ocornut/imgui.git v1.92.9b f1cc2ae15e53a861a874c3034aae6798fde194ab
clone_pin "$ROOT/third_party/tact-cpp2" https://github.com/bhaptics/tact-cpp2.git v2.7.1 d016a3f22a4c1e5b6b2192e3ed2224512a045a19
clone_pin "$ROOT/third_party/minhook" https://github.com/TsudaKageyu/minhook.git v1.3.4 c3fcafdc10146beb5919319d0683e44e3c30d537

rewrite_mt() {
  # OpenXR's older CMake defaults to -MD; our binaries are /MT (static CRT).
  python3 - "$WIN_BUILD" << 'PY'
from pathlib import Path
import re, sys
root = Path(sys.argv[1])
n = 0
for p in list(root.rglob("build.ninja")) + list(root.rglob("flags.ninja")):
    t = p.read_text(errors="replace")
    nt = re.sub(r'(?<=\s)-MD(?=\s)', '/MT', t)
    nt = re.sub(r'(?<=\s)/MD(?=\s)', '/MT', nt)
    nt = nt.replace(' -lpthreads', '').replace(' -lpthread', '')
    if nt != t:
        p.write_text(nt)
        n += 1
print(f"rewrote -MD -> /MT in {n} ninja files")
PY
}

# CMake vs_link_exe embeds apps/launcher/launcher.manifest with /MANIFEST:EMBED
# and /MANIFESTINPUT, but not /MANIFESTUAC:NO. lld-link then merges its default
# UAC fragment and writes ms_asmv1:level / ms_asmv1:uiAccess attributes that
# Windows SxS rejects (error 14001). Point every lld-link at a wrapper that
# adds /MANIFESTUAC:NO when a user manifest is present.
rewrite_lld() {
  local wrapper="$TOOL/lld-link-uac-no"
  install -m 0755 "$ROOT/tools/lld-link-uac-no.py" "$wrapper"
  python3 - "$WIN_BUILD" "$wrapper" << 'PY'
from pathlib import Path
import sys
root, wrapper = Path(sys.argv[1]), sys.argv[2]
n = 0
old = "/usr/bin/lld-link-19"
for p in root.rglob("rules.ninja"):
    t = p.read_text(errors="replace")
    if old not in t:
        continue
    p.write_text(t.replace(old, wrapper))
    n += 1
print(f"rewrote lld-link -> lld-link-uac-no in {n} rules.ninja files")
PY
}

mkdir -p "$WIN_BUILD"
if [[ ! -f "$WIN_BUILD/build.ninja" ]]; then
  cmake -S "$ROOT" -B "$WIN_BUILD" -G Ninja \
    -DCMAKE_TOOLCHAIN_FILE="$TOOL/clang-cl-xwin.cmake" \
    -DCMAKE_BUILD_TYPE=Release \
    -DSPIDY_BUILD_XR=ON -DSPIDY_BUILD_LAUNCHER=ON -DSPIDY_BUILD_OBSERVER=ON \
    -DSPIDY_XWIN="$XWIN"
fi
# Reconfigure if the source or version label changed, then always rewrite flags
# (cmake regenerates -MD on OpenXR).
cmake -S "$ROOT" -B "$WIN_BUILD" -G Ninja \
  -DCMAKE_TOOLCHAIN_FILE="$TOOL/clang-cl-xwin.cmake" \
  -DCMAKE_BUILD_TYPE=Release \
  -DSPIDY_BUILD_XR=ON -DSPIDY_BUILD_LAUNCHER=ON -DSPIDY_BUILD_OBSERVER=ON \
  -DSPIDY_XWIN="$XWIN" >/tmp/spidy-local-cmake.log
rewrite_mt
rewrite_lld
cmake --build "$WIN_BUILD" -j"$jobs"

# Linux tests that can run here (no Windows stubs needed for the header tests).
echo "=== Linux tests ==="
tmpdir=$(mktemp -d)
g++ -std=c++20 -O2 -I"$ROOT/include" "$ROOT/tests/unified_handoff_tests.cpp" -o "$tmpdir/unified_handoff"
"$tmpdir/unified_handoff"
# Other helper tests that compile as a single translation unit.
for t in defaults_off_tests view_step_tests body_follow_tests rope_pull_tests; do
  src="$ROOT/tests/$t.cpp"
  if [[ -f "$src" ]]; then
    if g++ -std=c++20 -O2 -I"$ROOT/include" "$src" -o "$tmpdir/$t" 2>/tmp/spidy-$t-cxx.log; then
      "$tmpdir/$t"
    else
      echo "(skip $t as a standalone compile; see /tmp/spidy-$t-cxx.log)"
    fi
  fi
done
# Python protocol tests that do not need Windows / winreg.
for p in "$ROOT/tests/session_summary_protocol_tests.py" "$ROOT/tests/shooter_diagnostics_protocol_tests.py" "$ROOT/tests/asw_off_protocol_tests.py"; do
  if [[ -f "$p" ]]; then
    python3 -B "$p"
  fi
done
rm -rf "$tmpdir"

sha7=$(git -C "$ROOT" rev-parse --short=7 HEAD)
folder="Spidy-0.8.8-player-torso-$sha7"
out="$OUT_DIR/Spidy-0.8.8-na-${LABEL}-win64-${sha7}.zip"
python3 "$TOOL/package_windows_zip.py" --root "$ROOT" --bin "$WIN_BUILD" --out "$out" --folder "$folder"
# Fail the build if a shipped PE has a broken SxS manifest or an unexpected CRT.
ref="${SPIDY_CI_REF:-$OUT_DIR/Spidy-0.8.7-na-beta3t-win64-abbe2e2.zip}"
ref_args=()
if [[ -f "$ref" ]]; then
  ref_args=(--reference "$ref")
fi
python3 "$ROOT/tools/check_pe_manifests.py" --zip "$out" "${ref_args[@]}"
echo "OK $out"
