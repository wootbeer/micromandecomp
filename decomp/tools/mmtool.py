#!/usr/bin/env python3
"""MicroMan decomp tool.

  mmtool.py check            check the game files against the known SHA-1s
  mmtool.py funcs            find every function in MICRO1.EXE -> decomp/functions.txt
  mmtool.py list [SEG:OFF]   annotated disassembly -> build/micro1.lst (or one function to stdout)
  mmtool.py res              extract the resources -> build/res/
  mmtool.py strings          the data segment's strings with their DS offsets

The game files are looked for in $MICROMAN_DIR, then gamefiles/ in the repository.
Needs Python 3 and capstone (pip install capstone) for funcs and list.
"""
import hashlib
import os
import re
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.normpath(os.path.join(HERE, '..', '..'))
sys.path.insert(0, HERE)
from ne import NE, load_ordinals, load_symbols  # noqa: E402

GAME_FILES = {
    'MICRO1.EXE': '726aca99ef7788fc212bd5124a733c1cb499ea60',
    'MICRO1.DLL': '6e7237937f3d65f7c9be1baf0f84fc7218066637',
    'MICRO1.IMG': '94b16af49199235c9c32dbd878b1cb74d3adf9cb',
    'MICRO1.RMP': '5453cf459d80d9ff5d8dfeff0ffceabda3c3d57f',
    'MICRO1.PG1': '515e6dff5f389b762523b526e1a7455da4a10534',
    'MICRO1.PG2': '53de8acab61273966457052c08675642e76fc1c0',
    'MICRO1.M01': '579247742966c17bd10cfb35033e8e40c6fa2fca',
    'MICRO1.M02': 'c5af752c9a9d5bbfdec4f5466c1825bc2789c884',
    'MICRO1.M03': '409615ba68a9d68dc80001ad8fa5cdd69791bf76',
    'MICRO1.M04': 'd6511b0af2332f74420a8ce8ac8e61e48b467c5e',
    'MICRO1.WAV': '21b0a31412c049b2d87c96f8d6e2a44f0a561d91',
    'WAVEMIX.DLL': '5fd55a227ddf8a03668eb329507b0c53723e2e27',
}
FUNCS = os.path.join(ROOT, 'decomp', 'functions.txt')
SYMS = os.path.join(ROOT, 'decomp', 'symbols.txt')
BUILD = os.path.join(ROOT, 'build')


def game_dir():
    for d in (os.environ.get('MICROMAN_DIR'), os.path.join(ROOT, 'gamefiles')):
        if d and os.path.isdir(d):
            return d
    sys.exit('game files not found: set MICROMAN_DIR or put them in gamefiles/')


def game_file(name):
    d = game_dir()
    for f in os.listdir(d):
        if f.upper() == name:
            return os.path.join(d, f)
    sys.exit(f'{name} not found in {d}')


def cmd_check(_):
    d = game_dir()
    present = {f.upper(): os.path.join(d, f) for f in os.listdir(d)}
    bad = 0
    for name, sha in GAME_FILES.items():
        if name not in present:
            print(f'{name:12} missing')
            bad += 1
            continue
        got = hashlib.sha1(open(present[name], 'rb').read()).hexdigest()
        print(f'{name:12} {"ok" if got == sha else "DIFFERENT " + got}')
        bad += got != sha
    sys.exit(1 if bad else 0)


def disasm():
    import capstone
    return capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_16)


# --- functions --------------------------------------------------------------------------

# reached only through jump tables or not at all: found by hand
EXTRA_FUNCS = ['1:475e', '1:748a', '2:32ac', '2:5796', '2:67cc', '2:850c', '2:8740', '2:90b6',
               '2:a048', '2:a197']


def find_functions(ne):
    md = disasm()
    code = [s.num for s in ne.segs if not s.is_data]
    starts = set(ne.entries.values())
    for s in ne.segs:
        d = s.data
        for o, (src, t) in s.relocs.items():
            if t[0] != 'int' or t[1] not in code:
                continue
            if s.is_data:                                # far code pointer in data: offset first
                starts.add((t[1], d[o - 2] | d[o - 1] << 8))
            elif src == 3:
                starts.add((t[1], t[2]))
            elif o >= 3 and d[o - 3] == 0x9a:            # call far seg:off (the selector is fixed up)
                starts.add((t[1], d[o - 2] | d[o - 1] << 8))
            elif d[o + 2] == 0x68:                       # push seg / push off
                starts.add((t[1], d[o + 3] | d[o + 4] << 8))
            else:                                        # callback stored in a struct: mov [..], off
                for k in range(o - 12, o - 3):
                    if d[k] == 0xc7 and d[k + 1] in (0x84, 0x85, 0x86, 0x87) and k + 6 <= o - 3:
                        starts.add((t[1], d[k + 4] | d[k + 5] << 8))
                    if d[k] == 0xc7 and d[k + 1] in (0x44, 0x45, 0x46, 0x47) and k + 5 <= o - 3:
                        starts.add((t[1], d[k + 3] | d[k + 4] << 8))
    for e in EXTRA_FUNCS:
        a, b = e.split(':')
        starts.add((int(a), int(b, 16)))
    work, seen = list(starts), set()
    while work:
        f = work.pop()
        if f in seen or f[0] not in code:
            continue
        seen.add(f)
        sg, of = f
        data = ne.segs[sg - 1].data
        todo, vis = [of], set()
        while todo:
            a = todo.pop()
            if a in vis or a >= len(data):
                continue
            for ins in md.disasm(data[a:a + 16], a, count=1):
                vis.add(a)
                m = ins.mnemonic
                if m == 'call' and ins.op_str.startswith('0x'):
                    work.append((sg, int(ins.op_str, 16)))
                if m.startswith('j') and ins.op_str.startswith('0x'):
                    todo.append(int(ins.op_str, 16))
                if m not in ('ret', 'retf', 'iret', 'jmp'):
                    todo.append(a + ins.size)
    return sorted(seen)


def cmd_funcs(_):
    ne = NE(game_file('MICRO1.EXE'))
    fs = find_functions(ne)
    with open(FUNCS, 'w') as f:
        f.write('# Every function of MICRO1.EXE (seg:off), found by mmtool.py funcs\n')
        for s, o in fs:
            f.write(f'{s}:{o:04x}\n')
    print(f'{len(fs)} functions -> {FUNCS}')


def read_functions():
    out = []
    for line in open(FUNCS):
        line = line.split('#')[0].strip()
        if line:
            s, o = line.split(':')
            out.append((int(s), int(o, 16)))
    return out


# --- listing ----------------------------------------------------------------------------

def make_lister(ne):
    names = load_ordinals()
    sym = load_symbols(SYMS)
    ds = ne.segs[ne.autodata - 1].data

    def fname(sg, of):
        return sym.get((sg, of), f'sub_{sg}_{of:04x}')

    def dstr(a):
        if a < len(ds) and 32 <= ds[a] < 127:
            e = ds.find(b'\0', a)
            if 0 < e - a < 80 and all(32 <= c < 127 or c in (9, 10, 13) for c in ds[a:e]):
                return repr(ds[a:e].decode())
        return None

    md = disasm()

    def lines(sg, a, b):
        seg = ne.segs[sg - 1]
        for ins in md.disasm(seg.data[a:b], a):
            ann = []
            for k in range(ins.address, ins.address + ins.size):
                if k in seg.relocs:
                    _, t = seg.relocs[k]
                    if t[0] == 'ord':
                        ann.append(f'{t[1]}.{names.get((t[1], t[2]), t[2])}')
                    elif t[0] == 'name':
                        ann.append(f'{t[1]}.{t[2]}')
                    elif t[0] == 'int' and ins.mnemonic == 'lcall':
                        ann.append('-> ' + fname(t[1], int(ins.op_str.split(',')[1], 16)))
                    elif t[0] == 'int':
                        ann.append(f'seg{t[1]}')
            op = ins.op_str
            if ins.mnemonic == 'call' and op.startswith('0x'):
                ann.append('-> ' + fname(sg, int(op, 16)))
            if 'push' in ins.mnemonic or 'mov' in ins.mnemonic:
                for m in re.finditer(r'\b0x([0-9a-f]{3,4})\b', op):
                    s = dstr(int(m.group(1), 16))
                    if s:
                        ann.append(s)
            yield f'{sg}:{ins.address:04x}  {ins.mnemonic:6} {op}' + ('   ; ' + ' '.join(ann) if ann else '')
    return fname, lines


def cmd_list(args):
    ne = NE(game_file('MICRO1.EXE'))
    fs = read_functions()
    fname, lines = make_lister(ne)
    out = sys.stdout
    if not args:
        os.makedirs(BUILD, exist_ok=True)
        out = open(os.path.join(BUILD, 'micro1.lst'), 'w')
    want = None
    if args:
        s, o = args[0].split(':')
        want = (int(s), int(o, 16))
    for sg in sorted({s for s, _ in fs}):
        offs = sorted(o for s, o in fs if s == sg) + [len(ne.segs[sg - 1].data)]
        for a, b in zip(offs, offs[1:]):
            if want and want != (sg, a):
                continue
            out.write(f'\n;================ {fname(sg, a)}  ({sg}:{a:04x}, {b - a} bytes)\n')
            for line in lines(sg, a, b):
                out.write(line + '\n')
    if not args:
        print(f'-> {out.name}')


# --- resources --------------------------------------------------------------------------

def cmd_res(_):
    ne = NE(game_file('MICRO1.EXE'))
    out = os.path.join(BUILD, 'res')
    os.makedirs(out, exist_ok=True)
    for t, n, b in ne.resources():
        ext = {'WAVE': '.wav', 'ICON': '.ico.bin'}.get(t, '.bin')
        with open(os.path.join(out, f'{t}_{n}{ext}'), 'wb') as f:
            f.write(b)
        if t == 'DIALOG':
            with open(os.path.join(out, f'{t}_{n}.txt'), 'w') as f:
                f.write(dump_dialog(b))
        if t == 'MENU':
            with open(os.path.join(out, f'{t}_{n}.txt'), 'w') as f:
                f.write(dump_menu(b))
    print(f'-> {out}')


def _cstr(b, p):
    e = b.index(b'\0', p)
    return b[p:e].decode('latin-1'), e + 1


def _id_or_str(b, p):
    if b[p] == 0xff:
        return struct.unpack_from('<H', b, p + 1)[0], p + 3
    return _cstr(b, p)


def dump_dialog(b):
    style, n, x, y, w, h = struct.unpack_from('<IBHHHH', b, 0)
    p = 13
    menu, p = _id_or_str(b, p)
    cls, p = _id_or_str(b, p)
    cap, p = _cstr(b, p)
    out = [f'DIALOG {x},{y},{w},{h} style={style:#x} caption={cap!r}']
    if style & 0x40:
        pt = struct.unpack_from('<H', b, p)[0]
        face, p = _cstr(b, p + 2)
        out.append(f'FONT {pt} {face}')
    for _ in range(n):
        x, y, w, h, cid, st = struct.unpack_from('<HHHHHI', b, p)
        p += 14
        if b[p] & 0x80:
            klass = {0x80: 'BUTTON', 0x81: 'EDIT', 0x82: 'STATIC', 0x83: 'LISTBOX', 0x84: 'SCROLLBAR',
                     0x85: 'COMBOBOX'}.get(b[p], hex(b[p]))
            p += 1
        else:
            klass, p = _cstr(b, p)
        text, p = _id_or_str(b, p)
        extra = b[p]
        p += 1 + extra
        out.append(f'  {klass:8} id={cid:<5} {x},{y},{w},{h} style={st:#x} {text!r}')
    return '\n'.join(out) + '\n'


def dump_menu(b):
    out = []

    def items(p, depth):
        while True:
            fl = struct.unpack_from('<H', b, p)[0]
            p += 2
            if fl & 0x10:
                text, p = _cstr(b, p)
                out.append('  ' * depth + f'POPUP {text!r}')
                p = items(p, depth + 1)
            else:
                mid = struct.unpack_from('<H', b, p)[0]
                text, p = _cstr(b, p + 2)
                out.append('  ' * depth + (f'ITEM {mid} {text!r}' if text or mid else 'SEPARATOR')
                           + (f' flags={fl & ~0x80:#x}' if fl & ~0x80 else ''))
            if fl & 0x80:
                return p
    items(4, 0)
    return '\n'.join(out) + '\n'


def cmd_strings(_):
    ne = NE(game_file('MICRO1.EXE'))
    ds = ne.segs[ne.autodata - 1].data
    for m in re.finditer(rb'[\x20-\x7e\t\r\n]{4,}\0', ds):
        print(f'{m.start():04x}  {m.group()[:-1].decode()!r}')


def main():
    cmds = {'check': cmd_check, 'funcs': cmd_funcs, 'list': cmd_list, 'res': cmd_res, 'strings': cmd_strings}
    if len(sys.argv) < 2 or sys.argv[1] not in cmds:
        sys.exit(__doc__)
    cmds[sys.argv[1]](sys.argv[2:])


if __name__ == '__main__':
    main()
