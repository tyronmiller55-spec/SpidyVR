#!/usr/bin/env python3
"""lld-link wrapper: add /MANIFESTUAC:NO when a user manifest is embedded.

CMake's `cmake -E vs_link_exe` (3.31) adds `/MANIFEST:EMBED,ID=` and
`/MANIFESTINPUT:<file>` but not `/MANIFESTUAC:NO`. lld-link then merges its
default UAC fragment with the user manifest and writes
`<requestedExecutionLevel ms_asmv1:level="asInvoker" ms_asmv1:uiAccess="false"/>`.
Windows SxS rejects that (error 14001, "The application has failed to start
because its side-by-side configuration is incorrect").

The launcher already has a valid requestedExecutionLevel in
apps/launcher/launcher.manifest, so disabling the default UAC fragment leaves
that file as the only authority.
"""
from __future__ import annotations

import os
import sys

LLD = os.environ.get("SPIDY_LLD_LINK", "/usr/bin/lld-link-19")


def is_manifest_input(arg: str) -> bool:
    a = arg.replace("-", "/").upper()
    return a.startswith("/MANIFESTINPUT:")


def is_uac_no(arg: str) -> bool:
    a = arg.replace("-", "/").upper()
    return a == "/MANIFESTUAC:NO" or a.startswith("/MANIFESTUAC:NO,")


def main() -> int:
    args = sys.argv[1:]
    if any(is_manifest_input(a) for a in args) and not any(is_uac_no(a) for a in args):
        args.append("/MANIFESTUAC:NO")
    os.execv(LLD, [LLD, *args])
    return 1


if __name__ == "__main__":
    raise SystemExit(main())
