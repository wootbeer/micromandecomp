#!/usr/bin/env python3
"""Renames struct fields, globals and functions across the C source.

    python decomp/tools/rename.py NAMES.tsv... [--dry-run]

Each line of a names file is TAB-separated:
    STRUCT   old new [meaning]      a field of struct STRUCT (WAP, WAPSPRITE, ...)
    GLOBAL   old new [meaning]      a global variable
    FUNC     old new [address] [meaning]
A new name of KEEP (or the old name) leaves it as it is.

Fields are renamed from clang's syntax tree (clang -Xclang -ast-dump=json), so f04 of a sprite and
f04 of a room record are told apart, including uses spelled inside macros. Globals and functions
are unique identifiers and are renamed as whole words, in comments too. Needs clang on the PATH.
"""
import glob, json, os, re, subprocess, sys
from collections import defaultdict

ROOT = os.path.normpath(os.path.join(os.path.dirname(__file__), '..', '..'))
INCLUDES = ['-Isrc/sys', '-Isrc/wap', '-Isrc/game']


def read_names(paths):
    fields, words = {}, {}
    for p in paths:
        for n, line in enumerate(open(p, encoding='utf-8'), 1):
            line = line.rstrip('\n')
            if not line.strip() or line.startswith('#'):
                continue
            col = line.split('\t')
            if len(col) < 3:
                sys.exit(f'{p}:{n}: needs kind, old and new name')
            kind, old, new = col[0].strip(), col[1].strip(), col[2].strip()
            if new in ('KEEP', '', old):
                continue
            if not re.fullmatch(r'[A-Za-z_]\w*', new):
                sys.exit(f'{p}:{n}: bad name {new!r}')
            if kind in ('GLOBAL', 'FUNC'):
                words[old] = new
            else:
                fields[(kind, old)] = new
    return fields, words


class Locator:
    """Walks clang's JSON in print order, giving every location its file (the dump only names the
    file when it changes)."""

    def __init__(self, main):
        self.cur = main

    def walk(self, node):
        if isinstance(node, dict):
            if 'offset' in node and ('col' in node or 'tokLen' in node or 'line' in node):
                if 'file' in node:
                    self.cur = node['file']
                node['_file'] = self.cur
            for k, v in node.items():
                if k == 'includedFrom':
                    continue
                self.walk(v)
        elif isinstance(node, list):
            for v in node:
                self.walk(v)


def ast(path):
    out = subprocess.run(['clang', '-std=gnu11', '-fsyntax-only', *INCLUDES, '-Xclang', '-ast-dump=json', path],
                         capture_output=True, text=True, cwd=ROOT)
    if out.returncode:
        sys.exit(f'clang failed on {path}:\n{out.stderr[:2000]}')
    tree = json.loads(out.stdout)
    Locator(path).walk(tree)
    return tree


def records(tree):
    """FieldDecl id -> (struct name, field name, decl location)."""
    fields = {}

    def collect(rec, name):
        for c in rec.get('inner', []):
            if c.get('kind') == 'FieldDecl':
                fields[c['id']] = (name, c.get('name'), c.get('loc'))
            elif c.get('kind') == 'RecordDecl':
                collect(c, name)            # an anonymous struct or union inside: the outer name

    top = tree.get('inner', [])
    for i, d in enumerate(top):
        if d.get('kind') != 'RecordDecl' or not d.get('completeDefinition'):
            continue
        name = d.get('name')
        if not name:
            for t in top[i + 1:i + 3]:
                if t.get('kind') == 'TypedefDecl':
                    name = t.get('name')
                    break
        if name:
            collect(d, name)
    return fields


def spellings(loc):
    """The places a location's token is spelled: itself, or for a macro, where it is written."""
    if not loc:
        return []
    if 'spellingLoc' in loc:
        return [loc['spellingLoc']]
    return [loc]


def main():
    args = [a for a in sys.argv[1:] if not a.startswith('--')]
    dry = '--dry-run' in sys.argv
    os.chdir(ROOT)
    sources = sorted(glob.glob('src/wap/*.c') + glob.glob('src/game/*.c'))
    word_files = sorted(glob.glob('src/wap/*.[ch]') + glob.glob('src/game/*.[ch]'))
    fields, words = read_names(args)
    edits = {}          # (file, offset) -> (old, new)
    conflicts = []
    unmatched = defaultdict(int)

    def add(file, offset, old, new, why):
        if not file or not file.startswith('src/'):
            return
        key = (file, offset)
        if key in edits and edits[key] != (old, new):
            conflicts.append(f'{file}@{offset}: {edits[key]} vs {(old, new)} ({why})')
            return
        edits[key] = (old, new)

    for src in sources:
        tree = ast(src)
        decls = records(tree)
        for fid, (rec, fname, loc) in decls.items():
            new = fields.get((rec, fname))
            if new:
                for l in spellings(loc):
                    add(l.get('_file'), l['offset'], fname, new, 'declaration')

        def walk(n):
            if isinstance(n, dict):
                if n.get('kind') == 'MemberExpr' and n.get('referencedMemberDecl') in decls:
                    rec, fname, _ = decls[n['referencedMemberDecl']]
                    new = fields.get((rec, fname))
                    if new:
                        end = n['range']['end']
                        for l in spellings(end):
                            add(l.get('_file'), l['offset'], fname, new, 'use')
                if n.get('kind') == 'DesignatedInitExpr':
                    unmatched[f"{n.get('kind')} in {src}"] += 1
                for v in n.values():
                    walk(v)
            elif isinstance(n, list):
                for v in n:
                    walk(v)
        walk(tree)

    # check every edit against the text, then apply them back to front
    byfile = defaultdict(list)
    bad = 0
    texts = {}
    for (f, off), (old, new) in edits.items():
        if f not in texts:
            texts[f] = open(f, 'rb').read()
        if texts[f][off:off + len(old)] != old.encode():
            bad += 1
            print(f'not found: {f}@{off} {old} -> {new}: {texts[f][off:off + 20]!r}')
            continue
        byfile[f].append((off, old, new))
    for c in conflicts:
        print('conflict:', c)
    for k, v in unmatched.items():
        print(f'note: {v} {k} (fields named there are not renamed)')
    if conflicts or bad:
        sys.exit('nothing written')

    for f, lst in byfile.items():
        b = texts[f]
        for off, old, new in sorted(lst, reverse=True):
            b = b[:off] + new.encode() + b[off + len(old):]
        texts[f] = b
    nfield = sum(len(v) for v in byfile.values())

    # sprite_io.c names the sprite's fields inside offsetof, which the syntax tree does not place
    f = 'src/wap/sprite_io.c'
    b = texts.get(f) or open(f, 'rb').read()
    s = re.sub(r'\b(F[24]\(0x[0-9a-f]+, )(\w+)\)',
               lambda m: m.group(1) + fields.get(('WAPSPRITE', m.group(2)), m.group(2)) + ')', b.decode())
    texts[f] = s.encode()

    # globals and functions: whole words
    nword = 0
    if words:
        pat = re.compile(r'\b(' + '|'.join(map(re.escape, sorted(words, key=len, reverse=True))) + r')\b')
        for f in word_files + ['decomp/symbols.txt', 'decomp/tools/gendata.py']:
            b = texts.get(f) or open(f, 'rb').read()
            s = b.decode('utf-8')
            s2, n = pat.subn(lambda m: words[m.group(1)], s)
            nword += n
            texts[f] = s2.encode('utf-8')

    print(f'{nfield} field names, {nword} global and function names in {len(texts)} files')
    if dry:
        return
    for f, b in texts.items():
        if open(f, 'rb').read() != b:
            open(f, 'wb').write(b)


if __name__ == '__main__':
    main()
