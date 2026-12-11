#!/usr/bin/env python3
"""Checks that a built program needs no runtime the player would have to install.

  check_runtime.py microman            Linux: only system libraries, glibc no newer than --glibc
  check_runtime.py microman.exe        Windows: only DLLs every Windows has (no VC++ redistributable)
  check_runtime.py --android libmain.so    Android: segments aligned for 16 KB pages

ELF files are read with readelf; PE files are read here, so the Windows check runs anywhere.
"""
import argparse
import re
import struct
import subprocess
import sys

# Libraries every Linux desktop and the Steam Runtime have. SDL2 and the C++ library
# are linked into the program, so neither may appear.
LINUX_OK = {
    "libc.so.6", "libm.so.6", "libdl.so.2", "libpthread.so.0", "librt.so.1",
    "ld-linux-x86-64.so.2", "ld-linux-aarch64.so.1", "libgcc_s.so.1",
}

# DLLs that come with Windows itself. SDL2.dll is allowed only beside the exe.
WINDOWS_OK = {
    "kernel32.dll", "user32.dll", "gdi32.dll", "winmm.dll", "imm32.dll", "ole32.dll",
    "oleaut32.dll", "version.dll", "setupapi.dll", "shell32.dll", "advapi32.dll",
    "cfgmgr32.dll", "msvcrt.dll", "comdlg32.dll", "dinput8.dll", "xinput1_4.dll",
    "hid.dll", "dxgi.dll", "uuid.dll", "ws2_32.dll", "shlwapi.dll", "dwmapi.dll",
    "uxtheme.dll", "bcrypt.dll", "ntdll.dll",
}


def readelf(args, path):
    return subprocess.run(["readelf", *args, path], check=True, capture_output=True,
                          text=True).stdout


def check_linux(path, glibc_max):
    problems = []
    needed = re.findall(r"\(NEEDED\).*\[(.+?)\]", readelf(["-d"], path))
    print("needs:", ", ".join(needed))
    for lib in needed:
        if lib not in LINUX_OK:
            problems.append(f"needs {lib}, which a player may not have")
    versions = set(re.findall(r"GLIBC_([0-9.]+)", readelf(["-V"], path)))
    newest = max(versions, key=lambda v: tuple(map(int, v.split("."))), default="0")
    print("newest glibc symbol:", newest)
    if tuple(map(int, newest.split("."))) > tuple(map(int, glibc_max.split("."))):
        problems.append(f"needs glibc {newest}, newer than {glibc_max}")
    return problems


def check_android(path):
    problems = []
    for line in readelf(["-lW"], path).splitlines():
        parts = line.split()
        if parts and parts[0] == "LOAD":
            align = int(parts[-1], 16)
            print("LOAD align", hex(align))
            if align < 0x4000:
                problems.append(f"LOAD segment aligned to {hex(align)}, not 16 KB")
    return problems


def pe_imports(data):
    pe = struct.unpack_from("<I", data, 0x3C)[0]
    if data[pe:pe + 4] != b"PE\0\0":
        raise ValueError("not a PE file")
    nsect, = struct.unpack_from("<H", data, pe + 6)
    optsize, = struct.unpack_from("<H", data, pe + 20)
    opt = pe + 24
    magic, = struct.unpack_from("<H", data, opt)
    ddir = opt + (112 if magic == 0x20B else 96)
    sections = []
    for i in range(nsect):
        s = opt + optsize + 40 * i
        vsize, va, rawsize, raw = struct.unpack_from("<IIII", data, s + 8)
        sections.append((va, max(vsize, rawsize), raw))

    def off(rva):
        for va, size, raw in sections:
            if va <= rva < va + size:
                return rva - va + raw
        raise ValueError(f"RVA {rva:#x} outside the sections")

    def cstr(o):
        return data[o:data.index(b"\0", o)].decode("ascii")

    names = []
    for entry, size in ((1, 20), (13, 32)):  # import table, delay-load table
        rva, _ = struct.unpack_from("<II", data, ddir + 8 * entry)
        if not rva:
            continue
        o = off(rva)
        while True:
            fields = struct.unpack_from("<" + "I" * (size // 4), data, o)
            if not any(fields):
                break
            name_rva = fields[3] if entry == 1 else fields[1]
            names.append(cstr(off(name_rva)))
            o += size
    return names


def check_windows(path):
    with open(path, "rb") as f:
        names = pe_imports(f.read())
    print("imports:", ", ".join(names))
    problems = []
    for name in names:
        low = name.lower()
        if low == "sdl2.dll":
            continue
        if low.startswith(("vcruntime", "msvcp", "api-ms-win-crt", "ucrtbase")) or \
           low.startswith(("libstdc++", "libgcc", "libwinpthread")):
            problems.append(f"imports {name}, a runtime the player would have to install")
        elif low not in WINDOWS_OK and not low.startswith("api-ms-win-"):
            problems.append(f"imports {name}, which is not part of Windows")
    return problems


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("files", nargs="+")
    ap.add_argument("--glibc", default="2.31", help="newest glibc allowed (Steam Runtime sniper)")
    ap.add_argument("--android", action="store_true")
    a = ap.parse_args()
    failed = False
    for path in a.files:
        print(f"== {path}")
        with open(path, "rb") as f:
            head = f.read(4)
        if a.android:
            problems = check_android(path)
        elif head[:2] == b"MZ":
            problems = check_windows(path)
        else:
            problems = check_linux(path, a.glibc)
        for p in problems:
            print("PROBLEM:", p)
        failed |= bool(problems)
        if not problems:
            print("ok")
    sys.exit(1 if failed else 0)


if __name__ == "__main__":
    main()
