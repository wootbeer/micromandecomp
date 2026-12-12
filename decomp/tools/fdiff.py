#!/usr/bin/env python3
"""Closer looks at one function of the matching build than match.py's side-by-side listing.

  fdiff.py diff FILE.c FUNC [--slots] [-n LINES]
      Aligns the function's instructions with the original's (as a diff, so a block that moved
      or an extra instruction does not throw off everything after it) and prints how similar
      they are. Jump and call targets are ignored. --slots also ignores which stack slot
      ([bp-N]) an instruction uses, to see how close a function is apart from its frame layout.

  fdiff.py try FILE.c FUNC VARIANTS.c
      VARIANTS.c holds other versions of FUNC, each a whole function, separated by lines
      `/* ---- */`. Each one is put in FILE.c in place of FUNC (from its address comment to the
      next one), compiled, and ranked by the number of bytes that still differ. FILE.c itself
      is not changed.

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
        if slots:
            ins = re.sub(r'\[bp - (0x[0-9a-f]+|\d+)\]', '[bp-?]', ins)
        out.append((parts[0].rstrip('*'), ins))
    return out


def diff(path, func, slots, context):
    seg, off, _ = address(open(path).read(), func)
    obj, out = build(path)
    if obj is None:
        sys.exit(out)
    got = obj.function(func)
    if got is None:
        sys.exit(f'{func}: not in the object file')
    code, cfix = got
    if len(code) % 2 == 0 and code[-1:] == b'\x90':
        code = code[:-1]                              # the pad to an even length (see match.py)
    want, efix = M.exe_function(seg, off, len(code))
    a = instructions(want, off, efix, slots)
    b = instructions(code, off, cfix, slots)
    sm = difflib.SequenceMatcher(None, [x[1] for x in a], [x[1] for x in b], autojunk=False)
    same = sum(blk.size for blk in sm.get_matching_blocks())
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
        line, good = M.compare(func, seg, off, obj)
        n = 0 if good else int(re.search(r': (\d+) of', line).group(1))
        return k, n, line.split('\n')[0]

    with concurrent.futures.ThreadPoolExecutor(4) as ex:
        res = list(ex.map(one, range(len(parts))))
    for k, n, line in sorted(res, key=lambda r: (r[1] is None, r[1] or 0)):
        first = parts[k].strip().split('\n')[0][:60]
        print(f'variant {k + 1:>2}: {"compile failed" if n is None else line}   [{first}]')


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
