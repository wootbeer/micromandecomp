#!/usr/bin/env python3
"""Compare the segments of two Win16 (NE) executables, for the matching decomp.

    python tools/ne_compare.py MICRO1.EXE build/MICRO1.EXE [--seg 2] [--from 0 --to 8A04]

Bytes covered by relocation records are masked out on both sides (they hold link-time
addresses, which only match once every segment is the same size), so a difference reported
here is a real code difference. With one file it just lists the segments.
"""
import argparse
import struct
import sys


def segments(path):
    data = open(path, "rb").read()
    if data[:2] != b"MZ":
        sys.exit(f"{path}: not an EXE")
    ne = struct.unpack_from("<I", data, 0x3C)[0]
    if data[ne:ne + 2] != b"NE":
        sys.exit(f"{path}: not a Windows 3.x (NE) EXE")
    nseg = struct.unpack_from("<H", data, ne + 0x1C)[0]
    segtab = ne + struct.unpack_from("<H", data, ne + 0x22)[0]
    shift = struct.unpack_from("<H", data, ne + 0x32)[0]
    out = []
    for i in range(nseg):
        sector, length, flags, minalloc = struct.unpack_from("<HHHH", data, segtab + i * 8)
        start = sector << shift
        length = length or 0x10000
        raw = bytearray(data[start:start + length]) if sector else bytearray(length)
        mask = bytearray(len(raw))
        if sector and flags & 0x100:           # relocation records follow the segment
            at = start + length
            count = struct.unpack_from("<H", data, at)[0]
            for r in range(count):
                kind, _, offset = struct.unpack_from("<BBH", data, at + 2 + r * 8)
                size = {0: 1, 2: 2, 3: 4, 5: 2, 11: 6, 13: 6}.get(kind & 0x0F, 2)
                seen = set()
                while offset < len(raw) and offset not in seen:   # chained fixups
                    seen.add(offset)
                    nxt = struct.unpack_from("<H", raw, offset)[0] if offset + 2 <= len(raw) else 0xFFFF
                    for k in range(size):
                        if offset + k < len(mask):
                            mask[offset + k] = 1
                    if kind & 0x04 or nxt == 0xFFFF:  # additive, or the end of the chain
                        break
                    offset = nxt
        out.append({"n": i + 1, "flags": flags, "bytes": raw, "mask": mask})
    return out


def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("original")
    ap.add_argument("built", nargs="?")
    ap.add_argument("--seg", type=int, help="compare only this segment (1-based)")
    ap.add_argument("--from", dest="lo", default="0", help="start offset (hex)")
    ap.add_argument("--to", dest="hi", help="end offset (hex)")
    ap.add_argument("--max", type=int, default=20, help="differences to print per segment")
    a = ap.parse_args()
    orig = segments(a.original)
    if not a.built:
        for s in orig:
            kind = "data" if s["flags"] & 1 else "code"
            print(f"segment {s['n']}: {kind}, {len(s['bytes']):#x} bytes, {sum(s['mask'])} fixup bytes")
        return 0
    built = segments(a.built)
    bad = 0
    for s, t in zip(orig, built):
        if a.seg and s["n"] != a.seg:
            continue
        lo = int(a.lo, 16)
        hi = int(a.hi, 16) if a.hi else max(len(s["bytes"]), len(t["bytes"]))
        if len(s["bytes"]) != len(t["bytes"]):
            print(f"segment {s['n']}: size {len(t['bytes']):#x}, original {len(s['bytes']):#x}")
        shown = 0
        same = 0
        for i in range(lo, hi):
            a_ = s["bytes"][i] if i < len(s["bytes"]) else None
            b_ = t["bytes"][i] if i < len(t["bytes"]) else None
            masked = (i < len(s["mask"]) and s["mask"][i]) or (i < len(t["mask"]) and t["mask"][i])
            if a_ == b_ or masked:
                same += 1
                continue
            bad += 1
            if shown < a.max:
                print(f"  {s['n']}:{i:04X}  original {a_ if a_ is None else f'{a_:02X}'}"
                      f"  built {b_ if b_ is None else f'{b_:02X}'}")
                shown += 1
        print(f"segment {s['n']}: {same}/{hi - lo} bytes match")
    if len(orig) != len(built):
        print(f"{len(built)} segments, original {len(orig)}")
        bad += 1
    print("MATCH" if not bad else f"{bad} bytes differ")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
