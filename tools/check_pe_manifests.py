#!/usr/bin/env python3
"""Fail a local Windows zip or folder if a shipped PE has a broken SxS manifest
or an unexpected CRT DLL import.

Used by /workspace/spidy-local-build.sh after packing. Compare against a CI zip
when one is given: a VCRUNTIME/MSVCP/UCRT import is allowed only if the same
CI binary also has it (the launcher must have none, like CI). Manifest XML
need not be byte-identical to CI (MSVC mt.exe vs lld-link), but it must be
well-formed and must not use namespaced requestedExecutionLevel attributes.
"""
from __future__ import annotations

import argparse
import re
import struct
import sys
import zipfile
from collections import defaultdict
from pathlib import Path

RT_MANIFEST = 24
CRT_OK = {
    "VCRUNTIME140.DLL",
    "VCRUNTIME140_1.DLL",
    "MSVCP140.DLL",
    "MSVCP140_1.DLL",
    "MSVCP140_2.DLL",
    "UCRTBASE.DLL",
}
CRT_DEBUG = {
    "VCRUNTIME140D.DLL",
    "VCRUNTIME140_1D.DLL",
    "MSVCP140D.DLL",
    "MSVCP140_1D.DLL",
    "UCRTBASED.DLL",
    "MSVCR120D.DLL",
    "MSVCR90D.DLL",
}
# Third-party / embeddable Python: not built by us; skip.
SKIP_DIR_PARTS = ("/python/", "\\python\\")
SKIP_NAMES = {"bhaptics_library.dll"}

def u16(d: bytes, o: int) -> int:
    return struct.unpack_from("<H", d, o)[0]

def u32(d: bytes, o: int) -> int:
    return struct.unpack_from("<I", d, o)[0]


def rva_to_off(secs, rva: int):
    for va, vsz, raw, rawsz in secs:
        if va <= rva < va + max(vsz, rawsz):
            return raw + (rva - va)
    return None


def parse_pe(data: bytes) -> dict:
    if data[:2] != b"MZ" or len(data) < 64:
        return {"error": "not MZ"}
    e = u32(data, 0x3C)
    if e + 4 >= len(data) or data[e : e + 4] != b"PE\0\0":
        return {"error": "not PE"}
    coff = e + 4
    nsec = u16(data, coff + 2)
    optsz = u16(data, coff + 16)
    opt = coff + 20
    if opt + 2 > len(data):
        return {"error": "truncated"}
    pe32p = u16(data, opt) == 0x20B
    dd = opt + (112 if pe32p else 96)
    if dd + 24 > len(data):
        return {"error": "truncated opt"}
    import_rva = u32(data, dd + 8)
    rsrc_rva = u32(data, dd + 16)
    secs = []
    sec = opt + optsz
    for i in range(nsec):
        o = sec + i * 40
        if o + 40 > len(data):
            break
        secs.append((u32(data, o + 12), u32(data, o + 8), u32(data, o + 20), u32(data, o + 16)))

    def off(rva):
        return rva_to_off(secs, rva)

    dlls = []
    io = off(import_rva) if import_rva else None
    if io is not None:
        i = 0
        while True:
            desc = io + i * 20
            if desc + 20 > len(data):
                break
            name_rva, orig = u32(data, desc + 12), u32(data, desc)
            if name_rva == 0 and orig == 0:
                break
            no = off(name_rva)
            if no is not None:
                end = data.find(b"\0", no)
                dlls.append(data[no:end].decode("ascii", "replace"))
            i += 1
            if i > 400:
                break

    manifests = []
    if rsrc_rva and off(rsrc_rva) is not None:
        base = off(rsrc_rva)

        def walk(table, ids):
            if table is None or table + 16 > len(data):
                return
            named, idents = u16(data, table + 12), u16(data, table + 14)
            for e in range(named + idents):
                eo = table + 16 + e * 8
                if eo + 8 > len(data):
                    return
                name, offset = u32(data, eo), u32(data, eo + 4)
                if name & 0x80000000:
                    so = base + (name & 0x7FFFFFFF)
                    if so + 2 > len(data):
                        ident = "?"
                    else:
                        nlen = u16(data, so)
                        ident = data[so + 2 : so + 2 + nlen * 2].decode("utf-16le", "replace")
                else:
                    ident = name
                child = base + (offset & 0x7FFFFFFF)
                path = ids + (ident,)
                if offset & 0x80000000:
                    walk(child, path)
                else:
                    if child + 8 > len(data):
                        continue
                    do, size = off(u32(data, child)), u32(data, child + 4)
                    typ = path[0] if path else None
                    nid = path[1] if len(path) > 1 else None
                    lang = path[2] if len(path) > 2 else None
                    if typ == RT_MANIFEST and do is not None:
                        manifests.append({"id": nid, "lang": lang, "size": size, "raw": data[do : do + size]})

        walk(base, ())
    return {"imports": dlls, "manifests": manifests, "error": None}


def decode_xml(blob: bytes) -> tuple[str, str]:
    if blob.startswith(b"\xff\xfe"):
        return blob.decode("utf-16le"), "utf-16le-bom"
    if blob.startswith(b"\xfe\xff"):
        return blob.decode("utf-16be"), "utf-16be-bom"
    if blob.startswith(b"\xef\xbb\xbf"):
        return blob[3:].decode("utf-8"), "utf-8-bom"
    if b"\x00" in blob[:40]:
        return blob.decode("utf-16le", "replace"), "utf-16le"
    return blob.decode("utf-8", "replace"), "utf-8"


# Namespaced attribute on requestedExecutionLevel is what Windows SxS rejects.
BAD_ATTR = re.compile(
    r"<([a-zA-Z0-9]+:)?requestedExecutionLevel\b([^>]*?)>",
    re.I | re.S,
)
NS_ATTR = re.compile(r"\s+[a-zA-Z0-9]+:(level|uiAccess)\s*=", re.I)
BARE_LEVEL = re.compile(r'\blevel\s*=\s*"(asInvoker|highestAvailable|requireAdministrator)"', re.I)


def issues_in_manifest(xml: str, name: str, mid) -> list[str]:
    errs = []
    if "ms_asmv1:level" in xml or "ms_asmv1:uiAccess" in xml:
        errs.append(f"{name}: manifest id={mid} has namespaced requestedExecutionLevel attributes "
                    f"(ms_asmv1:level / ms_asmv1:uiAccess); Windows SxS error 14001")
    for m in BAD_ATTR.finditer(xml):
        attrs = m.group(2) or ""
        if NS_ATTR.search(attrs):
            errs.append(f"{name}: manifest id={mid} requestedExecutionLevel has prefixed attributes: {m.group(0)}")
    # Unparseable / truncated
    if "<assembly" not in xml or "</assembly>" not in xml:
        errs.append(f"{name}: manifest id={mid} is not a complete assembly XML")
    # Wrong-arch common controls / VC90 if present
    if re.search(r'name="Microsoft\.VC90', xml) or re.search(r"Microsoft\.Windows\.Common-Controls", xml):
        if 'processorArchitecture="x86"' in xml and "amd64" not in xml and "AMD64" not in xml:
            errs.append(f"{name}: manifest id={mid} has a 32-bit dependentAssembly on a 64-bit binary")
    return errs


def rel_key(path: str) -> str:
    p = path.replace("\\", "/")
    # strip leading folder (Spidy-0.8.7-player-torso-XXXX/)
    parts = p.split("/")
    if parts and parts[0].startswith("Spidy-0.8.7-player-torso-"):
        p = "/".join(parts[1:])
    return p


def is_ours(rel: str) -> bool:
    r = rel.replace("\\", "/").lower()
    if any(s in f"/{r}/" or r.startswith(s.strip("/")) for s in ("python/",)):
        return False
    base = Path(r).name.lower()
    if base in {n.lower() for n in SKIP_NAMES}:
        return False
    return r.endswith(".exe") or r.endswith(".dll")


def collect_from_zip(zpath: Path) -> dict[str, dict]:
    out = {}
    with zipfile.ZipFile(zpath) as zf:
        for info in zf.infolist():
            if info.is_dir():
                continue
            rel = rel_key(info.filename)
            if not is_ours(rel):
                continue
            data = zf.read(info.filename)
            pe = parse_pe(data)
            pe["name"] = rel
            out[rel] = pe
    return out


def collect_from_dir(root: Path) -> dict[str, dict]:
    out = {}
    for p in sorted(root.rglob("*")):
        if not p.is_file() or p.suffix.lower() not in {".exe", ".dll"}:
            continue
        rel = rel_key(str(p.relative_to(root)))
        if not is_ours(rel):
            continue
        pe = parse_pe(p.read_bytes())
        pe["name"] = rel
        out[rel] = pe
    return out


def crt_set(imports: list[str]) -> set[str]:
    s = set()
    for d in imports:
        u = d.upper()
        if u in CRT_OK or u in CRT_DEBUG or "VCRUNTIME" in u or u.startswith("MSVCP") or u.startswith("UCRT"):
            s.add(u)
    return s


def check(pes: dict[str, dict], ref: dict[str, dict] | None) -> list[str]:
    errs = []
    for rel, pe in sorted(pes.items()):
        if pe.get("error"):
            errs.append(f"{rel}: {pe['error']}")
            continue
        imports = pe.get("imports") or []
        crts = crt_set(imports)
        debug = crts & CRT_DEBUG
        if debug:
            errs.append(f"{rel}: imports a debug CRT ({', '.join(sorted(debug))})")
        manifests = pe.get("manifests") or []
        # duplicate resource IDs
        ids = [m["id"] for m in manifests]
        for mid, n in __import__("collections").Counter(ids).items():
            if n > 1:
                errs.append(f"{rel}: {n} RT_MANIFEST resources with id={mid} (SxS 14001)")
        for m in manifests:
            xml, enc = decode_xml(m["raw"])
            m["xml"] = xml
            m["enc"] = enc
            errs.extend(issues_in_manifest(xml, rel, m["id"]))
        base = Path(rel).name.lower()
        if base == "spidy launcher.exe":
            if crts:
                errs.append(f"{rel}: launcher imports a CRT DLL ({', '.join(sorted(crts))}); it must be /MT")
            if len(manifests) != 1:
                errs.append(f"{rel}: expected exactly one manifest, found {len(manifests)}")
            else:
                xml = manifests[0]["xml"]
                if "Spidy.Launcher" not in xml:
                    errs.append(f"{rel}: manifest is missing assemblyIdentity Spidy.Launcher")
                if not BARE_LEVEL.search(xml):
                    errs.append(f"{rel}: manifest is missing an unprefixed requestedExecutionLevel")
        if ref is not None and rel in ref and not ref[rel].get("error"):
            ref_crts = crt_set(ref[rel].get("imports") or [])
            extra = (crts - debug) - ref_crts
            # Allowed to be *more* static than CI (no CRT when CI has VCRUNTIME).
            # Not allowed to add a CRT the CI binary does not import.
            if extra:
                errs.append(f"{rel}: imports {sorted(extra)} which the CI binary does not "
                            f"(CI has {sorted(ref_crts) or 'none'})")
    return errs


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--zip", type=Path, help="player zip to check")
    ap.add_argument("--dir", type=Path, help="extracted player folder to check")
    ap.add_argument("--reference", type=Path, help="CI zip to compare CRT imports against")
    args = ap.parse_args()
    if bool(args.zip) == bool(args.dir):
        print("give exactly one of --zip or --dir", file=sys.stderr)
        return 2
    pes = collect_from_zip(args.zip) if args.zip else collect_from_dir(args.dir)
    if not pes:
        print("no shipped PEs found", file=sys.stderr)
        return 2
    ref = collect_from_zip(args.reference) if args.reference and args.reference.is_file() else None
    if args.reference and ref is None:
        print(f"reference zip not found: {args.reference}", file=sys.stderr)
        return 2
    errs = check(pes, ref)
    # summary
    print(f"checked {len(pes)} shipped PEs" + (f" against {args.reference.name}" if ref is not None else ""))
    for rel, pe in sorted(pes.items()):
        n = len(pe.get("manifests") or [])
        crts = sorted(crt_set(pe.get("imports") or []))
        print(f"  {rel}: {n} manifest(s), CRT {crts or 'none'}")
    if errs:
        print(f"FAIL {len(errs)} issue(s):")
        for e in errs:
            print(f"  - {e}")
        return 1
    print("OK manifests and CRT imports")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
