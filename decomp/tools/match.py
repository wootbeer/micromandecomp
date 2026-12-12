"""Matching decomp: compile 16-bit C with the original compiler and compare it with MICRO1.EXE.

  match.py cc FILE.C [CL FLAGS...]        compile in DOSBox -> FILE.OBJ next to it
  match.py cmp FILE.C [CL FLAGS...]       compile, then compare every function that has a
                                          /* 2:59fc */ comment on the line before it
  match.py dis FILE.OBJ NAME              disassemble one function of an object file
  match.py all                            compare every file in decomp/match and write
                                          decomp/match/STATUS.md

Needs DOSBox and Microsoft Visual C++ 1.52 (the folder holding MSVC15\\BIN, ...): set $MSVC_DIR
to it (default ~/vc152/iso, the CD's files). The compiler is never part of the repository.
Bytes covered by fixups (calls to other functions, globals' addresses) are masked on both sides.
"""
import os
import re
import shutil
import struct
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import ne as nelib  # noqa: E402

DEFAULT_FLAGS = ['/c', '/AM', '/G3s', '/Oxr', '/Zp1', '/W3']


def msvc_dir():
    d = os.environ.get('MSVC_DIR') or os.path.expanduser('~/vc152/iso')
    if not os.path.isdir(os.path.join(d, 'MSVC15', 'BIN')):
        sys.exit(f'no MSVC15\\BIN in {d}: set MSVC_DIR to the Visual C++ 1.52 files')
    return d


def compile_c(src, flags, include=None):
    """compiles src in DOSBox; returns (obj bytes, compiler output)"""
    work = tempfile.mkdtemp(prefix='mmcc')
    try:
        shutil.copy(src, os.path.join(work, 'T.C'))
        inc = 'C:\\MSVC15\\INCLUDE'
        mounts = ''
        if include:
            mounts = f'mount e "{include}"\n'
            inc = 'E:\\;' + inc
        with open(os.path.join(work, 'RUN.BAT'), 'w', newline='\r\n') as f:
            f.write('@echo off\nset PATH=C:\\MSVC15\\BIN\n'
                    f'set INCLUDE={inc}\nset LIB=C:\\MSVC15\\LIB\nset TMP=D:\\\n'
                    f'cl {" ".join(flags)} T.C > OUT.TXT\nexit\n')
        with open(os.path.join(work, 'dosbox.conf'), 'w') as f:
            f.write('[sdl]\noutput=surface\n[dosbox]\nmemsize=32\n[cpu]\ncycles=max\ncore=dynamic\n'
                    f'[autoexec]\nmount c "{msvc_dir()}"\nmount d "{work}"\n{mounts}d:\ncall RUN.BAT\n')
        env = dict(os.environ, SDL_VIDEODRIVER='dummy', SDL_AUDIODRIVER='dummy')
        subprocess.run(['dosbox', '-conf', os.path.join(work, 'dosbox.conf'), '-exit'],
                       env=env, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, timeout=300)
        out = open(os.path.join(work, 'OUT.TXT'), errors='replace').read() \
            if os.path.exists(os.path.join(work, 'OUT.TXT')) else ''
        obj = os.path.join(work, 'T.OBJ')
        return (open(obj, 'rb').read() if os.path.exists(obj) else None), out
    finally:
        shutil.rmtree(work, ignore_errors=True)


class Obj:
    """the parts of an OMF object file that matter here: segments' bytes, where the fixups are,
    and the public names"""

    def __init__(self, data):
        self.lnames = ['']
        self.segs = []           # [name, bytearray, set of fixup offsets]
        self.pub = {}            # name -> (seg index, offset)
        p, last = 0, None
        while p < len(data):
            typ, ln = data[p], struct.unpack_from('<H', data, p + 1)[0]
            body = data[p + 3:p + 3 + ln - 1]
            p += 3 + ln
            t = typ & 0xfe
            big = typ & 1
            if t == 0x96:                               # LNAMES
                q = 0
                while q < len(body):
                    n = body[q]
                    self.lnames.append(body[q + 1:q + 1 + n].decode('latin-1'))
                    q += 1 + n
            elif t == 0x98:                             # SEGDEF
                q = 1 + (2 if (body[0] >> 5) == 0 else 0)
                size = struct.unpack_from('<I' if big else '<H', body, q)[0]
                q += 4 if big else 2
                name = self.lnames[self._idx(body, q)[0]]
                self.segs.append([name, bytearray(size), set()])
            elif t == 0x90:                             # PUBDEF
                q = 0
                _, q = self._idx(body, q)
                seg, q = self._idx(body, q)
                if seg == 0:
                    q += 2
                while q < len(body):
                    n = body[q]
                    name = body[q + 1:q + 1 + n].decode('latin-1')
                    q += 1 + n
                    off = struct.unpack_from('<I' if big else '<H', body, q)[0]
                    q += 4 if big else 2
                    _, q = self._idx(body, q)
                    self.pub[name] = (seg, off)
            elif t == 0xa0:                             # LEDATA
                seg, q = self._idx(body, 0)
                off = struct.unpack_from('<I' if big else '<H', body, q)[0]
                q += 4 if big else 2
                chunk = body[q:]
                s = self.segs[seg - 1]
                if len(s[1]) < off + len(chunk):
                    s[1].extend(bytes(off + len(chunk) - len(s[1])))
                s[1][off:off + len(chunk)] = chunk
                last = (seg, off)
            elif t == 0x9c and last:                    # FIXUPP
                q = 0
                while q < len(body):
                    b = body[q]
                    if not b & 0x80:                    # THREAD subrecord
                        method = (b >> 2) & 7
                        q += 1
                        if method < 3 or (b & 0x40 == 0 and method < 4):
                            _, q = self._idx(body, q)
                        continue
                    loc = (b >> 2) & 0xf
                    where = ((b & 3) << 8) | body[q + 1]
                    q += 2
                    fd = body[q]
                    q += 1
                    if not fd & 0x80:
                        if ((fd >> 4) & 7) < 3:
                            _, q = self._idx(body, q)
                    if not fd & 0x08:
                        _, q = self._idx(body, q)
                    if not fd & 0x04:
                        q += 4 if big else 2
                    size = {0: 1, 1: 2, 2: 2, 3: 4, 4: 1, 5: 2, 9: 4, 11: 6, 13: 4}.get(loc, 2)
                    for k in range(size):
                        self.segs[last[0] - 1][2].add(last[1] + where + k)
            elif t == 0x8a:                             # MODEND
                break

    @staticmethod
    def _idx(b, q):
        if b[q] & 0x80:
            return ((b[q] & 0x7f) << 8) | b[q + 1], q + 2
        return b[q], q + 1

    def function(self, name):
        """(bytes, fixup offsets relative to the start): up to the next public in its segment"""
        for n in (name, '_' + name, name.upper()):
            if n in self.pub:
                seg, off = self.pub[n]
                break
        else:
            return None
        ends = sorted(o for s, o in self.pub.values() if s == seg and o > off)
        end = ends[0] if ends else len(self.segs[seg - 1][1])
        data, fix = self.segs[seg - 1][1], self.segs[seg - 1][2]
        return bytes(data[off:end]), {o - off for o in fix if off <= o < end}


_exe = None


def exe():
    global _exe
    if _exe is None:
        here = os.path.dirname(os.path.dirname(HERE))
        path = os.environ.get('MICROMAN_DIR', os.path.join(here, 'gamefiles'))
        _exe = nelib.NE(os.path.join(path, 'MICRO1.EXE'))
    return _exe


def exe_function(seg, off, length):
    s = exe().segs[seg - 1]
    fix = set()
    for o, (src, _) in s.relocs.items():
        size = {0: 1, 2: 2, 3: 4, 5: 2, 11: 6, 13: 4}.get(src & 0xf, 2)
        for k in range(size):
            if off <= o + k < off + length:
                fix.add(o + k - off)
    return s.data[off:off + length], fix


def disasm(code, base=0, fix=()):
    import capstone
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_16)
    out = []
    for i in md.disasm(code, 0):
        mark = '*' if any(i.address + k in fix for k in range(i.size)) else ' '
        out.append(f'{base + i.address:04x}{mark} {i.bytes.hex():<14} {i.mnemonic} {i.op_str}')
    return out


def compare(name, seg, off, obj):
    got = obj.function(name)
    if got is None:
        return f'{name}: not in the object file', False
    code, cfix = got
    want, efix = exe_function(seg, off, len(code))
    # the byte that pads an odd-length function to an even address is not part of it: a nop
    # (90) from the compiler, 00 in MICRO1.EXE (the linker's fill) or nothing at a segment's end
    if len(code) % 2 == 0 and code[-1:] == b'\x90' and (want[-1:] == b'\x00' or len(want) < len(code)):
        code, want = code[:-1], want[:len(code) - 1]
    mask = cfix | efix
    bad = [i for i in range(len(code)) if i not in mask and (i >= len(want) or code[i] != want[i])]
    if not bad:
        return f'{name} ({seg}:{off:04x}, {len(code)} bytes): MATCH', True
    a = disasm(want, off, efix)
    b = disasm(code, off, cfix)
    lines = [f'{name} ({seg}:{off:04x}): {len(bad)} of {len(code)} bytes differ',
             f'  {"original":<48} built']
    for i in range(max(len(a), len(b))):
        x = a[i] if i < len(a) else ''
        y = b[i] if i < len(b) else ''
        flag = '  ' if x[4:] == y[4:] or x.split()[2:] == y.split()[2:] else '! '
        lines.append(f'{flag}{x:<48} {y}')
    return '\n'.join(lines), False


FUNC = re.compile(r'/\*\s*(\d):([0-9a-fA-F]{4})\s*\*/\s*\n(?:\s*/\*(?:[^*]|\*(?!/))*\*/\s*\n)*'
                  r'[^\n(]*?\b(\w+)\s*\(', re.M)


def check_file(path, flags=None):
    """[(name, address, size, matched, (instructions lined up, of))] for the functions of one file;
    None if it didn't compile"""
    data, out = compile_c(path, flags or DEFAULT_FLAGS, include=os.path.dirname(os.path.abspath(path)))
    if data is None:
        print(f'{os.path.basename(path)}: compile failed\n{out}')
        return None
    obj = Obj(data)
    res = []
    for m in FUNC.finditer(open(path).read()):
        seg, off, name = int(m.group(1)), int(m.group(2), 16), m.group(3)
        got = obj.function(name)
        text, good = compare(name, seg, off, obj)
        close = None
        if got and not good:
            import fdiff
            a, _, _, same = fdiff.align(got, seg, off)
            close = (same, len(a))
        res.append((name, f'{seg}:{off:04x}', len(got[0]) if got else 0, good, close))
    return res


def all_funcs():
    """the game's and the engine's functions: every address in mm16.h's prototypes (the C run-time,
    2:8A04-A220, is not among them)"""
    text = open(os.path.join(os.path.dirname(HERE), 'match', 'mm16.h')).read()
    return len(set(re.findall(r'/\* ([12]:[0-9a-f]{4}) \*/', text)))


def status():
    here = os.path.join(os.path.dirname(HERE), 'match')
    rows, total, done, nbytes, near = [], 0, 0, 0, []
    for f in sorted(os.listdir(here)):
        if not f.endswith('.c'):
            continue
        res = check_file(os.path.join(here, f))
        if res is None:
            rows.append(f'| {f} | does not compile | | |')
            continue
        ok = [r for r in res if r[3]]
        near += [(r[4][1] - r[4][0], r[0], f, r[4]) for r in res if r[4]]
        total += len(res)
        done += len(ok)
        nbytes += sum(r[2] for r in ok)
        rows.append(f'| {f} | {len(ok)} of {len(res)} | {sum(r[2] for r in ok)} | '
                    + ', '.join(f'{r[0]}' + ('' if r[3] else ' (differs)') for r in res) + ' |')
        print(f'{f}: {len(ok)} of {len(res)} match')
    text = ['Matching status', '===============', '',
            'Written by `python decomp/tools/match.py all`. A function counts when every byte of it',
            'matches MICRO1.EXE (only the bytes fixups fill in are left out).', '',
            f'{done} of {total} functions written so far match ({nbytes} bytes); the game and the engine',
            f'have {all_funcs()} functions in all (the C run-time at 2:8A04-A220 comes from the compiler\'s',
            'library and is not written).', '',
            '| File | Matching | Bytes | Functions |', '|---|---|---|---|'] + rows
    text += ['', 'Closest to matching', '-------------------', '',
             'The functions that differ, by how many of the original\'s instructions line up with the',
             'built ones (`python decomp/tools/fdiff.py diff FILE FUNC` shows where they part).', '',
             '| Function | File | Instructions lined up |', '|---|---|---|']
    text += [f'| {n} | {f} | {c[0]} of {c[1]} |' for _, n, f, c in sorted(near)]
    open(os.path.join(here, 'STATUS.md'), 'w').write('\n'.join(text) + '\n')
    return 0


def main():
    if len(sys.argv) == 2 and sys.argv[1] == 'all':
        return status()
    if len(sys.argv) < 3 or (sys.argv[1] == 'dis' and len(sys.argv) < 4):
        print(__doc__)
        return 2
    cmd, path = sys.argv[1], sys.argv[2]
    flags = sys.argv[3:] or DEFAULT_FLAGS
    if '/c' not in flags:
        flags = ['/c'] + flags
    if cmd == 'dis':
        got = Obj(open(path, 'rb').read()).function(sys.argv[3])
        if got is None:
            print(f'{sys.argv[3]}: not in the object file')
            return 1
        code, fix = got
        print('\n'.join(disasm(code, 0, fix)))
        return 0
    data, out = compile_c(path, flags, include=os.path.dirname(os.path.abspath(path)))
    msgs = [l for l in out.splitlines()
            if l.strip() and not l.lower().startswith(('microsoft', 'copyright')) and l.strip().lower() != 't.c']
    if msgs:
        print('\n'.join(msgs))
    if data is None:
        print('compile failed')
        return 1
    if cmd == 'cc':
        open(os.path.splitext(path)[0] + '.OBJ', 'wb').write(data)
        return 0
    obj = Obj(data)
    src = open(path).read()
    ok = total = 0
    for m in FUNC.finditer(src):
        seg, off, name = int(m.group(1)), int(m.group(2), 16), m.group(3)
        text, good = compare(name, seg, off, obj)
        print(text)
        total += 1
        ok += good
    print(f'{ok} of {total} functions match')
    return 0 if ok == total else 1


if __name__ == '__main__':
    sys.exit(main())
