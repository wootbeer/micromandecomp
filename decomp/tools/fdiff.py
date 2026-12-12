#!/usr/bin/env python3
"""Closer looks at one function of the matching build than match.py's side-by-side listing.

  fdiff.py diff FILE.c FUNC [--slots] [-n LINES]
      Aligns the function's instructions with the original's (as a diff, so a block that moved
      or an extra instruction does not throw off everything after it) and prints how similar
      they are. Jump and call targets and the numbers in instructions a fixup fills in are
      ignored. --slots also ignores which stack slot
      ([bp-N]) an instruction uses, to see how close a function is apart from its frame layout.

  fdiff.py try FILE.c FUNC VARIANTS.c
      VARIANTS.c holds other versions of FUNC, each a whole function, separated by lines
      `/* ---- */`. Each one is put in FILE.c in place of FUNC (from its address comment to the
      next one), compiled, and ranked by how many instructions line up with the original's (a
      count of differing bytes says little once the length differs). FILE.c is not changed.

Both need what match.py needs (MSVC_DIR, dosbox, capstone, gamefiles/MICRO1.EXE).
"""
import concurrent.futures
import difflib
import os
import re
import sys
import tempfile

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import match as M  # noqa: E402


def build(path, text=None):
    """compile FILE.c (or text in its place, with FILE.c's folder for includes): the Obj, or None"""
    inc = os.path.dirname(os.path.abspath(path))
    if text is None:
        data, out = M.compile_c(path, M.DEFAULT_FLAGS, include=inc)
    else:
        with tempfile.TemporaryDirectory() as tmp:
            src = os.path.join(tmp, 'T.C')
            with open(src, 'w') as f:
                f.write(text)
            data, out = M.compile_c(src, M.DEFAULT_FLAGS, include=inc)
    return (M.Obj(data), out) if data is not None else (None, out)


def address(text, func):
    for m in M.FUNC.finditer(text):
        if m.group(3) == func:
            return int(m.group(1)), int(m.group(2), 16), m.start()
    sys.exit(f'{func}: no function with an address comment of that name')


def instructions(code, off, fix, slots):
    out = []
    for line in M.disasm(code, off, fix):
        parts = line.split(None, 2)
        ins = parts[2] if len(parts) > 2 else ''
        ins = re.sub(r'^(j\w+|call|lcall) .*', r'\1', ins)
        if parts[0].endswith('*'):                   # a fixup fills in part of it (an address)
            ins = re.sub(r'0x[0-9a-f]+|\b\d+\b', '?', ins)
            ins = re.sub(r'\[(\w+)\]', r'[\1 + ?]', ins)  # a displacement of 0 is not shown
        if slots:
            ins = re.sub(r'\[bp - (0x[0-9a-f]+|\d+)\]', '[bp-?]', ins)
        out.append((parts[0].rstrip('*'), ins))
    return out


def original_length(seg, off):
    """the original function's length: up to the next function's address in mm16.h"""
    text = open(os.path.join(os.path.dirname(M.HERE), 'match', 'mm16.h')).read()
    starts = sorted(int(a, 16) for s, a in re.findall(r'/\* ([12]):([0-9a-f]{4}) \*/', text)
                    if int(s) == seg)
    end = len(M.exe().segs[seg - 1].data)
    if seg == 2 and off < 0x8A04:
        end = 0x8A04                                  # the C run-time follows the game
    return min([a for a in starts if a > off] + [end]) - off


def align(got, seg, off, slots=False):
    """the original's and the built instructions, their SequenceMatcher and how many line up"""
    code, cfix = got
    if len(code) % 2 == 0 and code[-1:] == b'\x90':
        code = code[:-1]                              # the pad to an even length (see match.py)
    want, efix = M.exe_function(seg, off, original_length(seg, off))
    if len(want) % 2 == 0 and want[-1:] == b'\x00':
        want = want[:-1]                              # the linker's fill
    # the object's fixups mask the original too, as in match.py: MICRO1.EXE has no relocation
    # records for data addresses (the linker filled them in)
    fix = cfix | efix
    a = instructions(want, off, fix, slots)
    b = instructions(code, off, fix, slots)
    sm = difflib.SequenceMatcher(None, [x[1] for x in a], [x[1] for x in b], autojunk=False)
    return a, b, sm, sum(blk.size for blk in sm.get_matching_blocks())


def diff(path, func, slots, context):
    seg, off, _ = address(open(path).read(), func)
    obj, out = build(path)
    if obj is None:
        sys.exit(out)
    got = obj.function(func)
    if got is None:
        sys.exit(f'{func}: not in the object file')
    a, b, sm, same = align(got, seg, off, slots)
    print(f'{func} ({seg}:{off:04x}): {same} of {len(a)} instructions line up '
          f'({sm.ratio():.0%} similar{", stack slots ignored" if slots else ""})')
    for op, i1, i2, j1, j2 in sm.get_opcodes():
        if op == 'equal':
            continue
        lo, hi = max(0, i1 - context), min(len(a), i2 + context)
        print(f'@@ original {a[i1][0] if i1 < len(a) else "end"} ({i2 - i1}), '
              f'built {b[j1][0] if j1 < len(b) else "end"} ({j2 - j1})')
        for k in range(lo, i1):
            print(f'    {a[k][1]}')
        for k in range(i1, i2):
            print(f'  - {a[k][1]}')
        for k in range(j1, j2):
            print(f'  + {b[k][1]}')
        for k in range(i2, hi):
            print(f'    {a[k][1]}')


def try_variants(path, func, variants):
    text = open(path).read()
    seg, off, start = address(text, func)
    nxt = M.FUNC.search(text, start + 1)
    end = nxt.start() if nxt else len(text)
    comment = re.match(r'/\*[^*]*\*/\s*\n', text[start:]).group(0)
    parts = [p.strip('\n') for p in re.split(r'^\s*/\* -{4,} \*/\s*$', open(variants).read(), flags=re.M)]
    parts = [p for p in parts if p.strip()]

    def one(k):
        src = text[:start] + comment + parts[k] + '\n\n' + text[end:]
        obj, out = build(path, src)
        if obj is None:
            return k, None, out.strip().split('\n')[-1]
        got = obj.function(func)
        if got is None:
            return k, None, f'{func} is not in the object file'
        line, good = M.compare(func, seg, off, obj)
        if good:
            return k, -1, 'MATCH'
        a, b, sm, same = align(got, seg, off)
        # a byte count is no use once the length differs (everything after is shifted)
        return k, len(a) + len(b) - 2 * same, (f'{same} of {len(a)} instructions line up, '
                                               f'{line.split(": ")[1].split(" differ")[0]} differ')

    with concurrent.futures.ThreadPoolExecutor(4) as ex:
        res = list(ex.map(one, range(len(parts))))
    for k, n, line in sorted(res, key=lambda r: (r[1] is None, r[1] or 0)):
        print(f'variant {k + 1:>2}: {"compile failed: " if n is None else ""}{line}')


def main():
    args = sys.argv[1:]
    if len(args) >= 3 and args[0] == 'diff':
        slots = '--slots' in args
        n = int(args[args.index('-n') + 1]) if '-n' in args else 2
        diff(args[1], args[2], slots, n)
    elif len(args) == 4 and args[0] == 'try':
        try_variants(args[1], args[2], args[3])
    else:
        sys.exit(__doc__)


if __name__ == '__main__':
    try:
        main()
    except BrokenPipeError:                           # piped into head
        sys.stderr.close()
