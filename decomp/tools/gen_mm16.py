"""Writes decomp/match/wap16.h: the WAP engine's records with the original's 16-bit layout, for the
matching build, from the offset comments in src/wap/wap.h (each field's comment starts with its
offset in the original). Fields are put at those offsets; gaps and fields whose 16-bit type is a
different size are filled with byte arrays, and each record's size is checked when it compiles.

  python decomp/tools/gen_mm16.py [--check]
"""
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
SRC = os.path.join(ROOT, 'src', 'wap', 'wap.h')
OUT = os.path.join(ROOT, 'decomp', 'match', 'wap16.h')
OUT2 = os.path.join(ROOT, 'decomp', 'match', 'mm16.h')
GAME_H = os.path.join(ROOT, 'src', 'game', 'game.h')
DATA_H = os.path.join(ROOT, 'src', 'game', 'data.h')

# record sizes in the original
SIZES = {'WAPIMAGE': 0x1C, 'WAPPAT': 0x28, 'WAPTILE': 0x18, 'WAPOBJ': 0x66, 'WAPROOM': 0x1E,
         'WAPSPRITE': 0xF6, 'WAP': 0x8F2C}

SCALAR = {'int16_t': ('int', 2), 'uint16_t': ('unsigned', 2), 'int32_t': ('long', 4),
          'uint32_t': ('DWORD', 4), 'uint8_t': ('BYTE', 1), 'int8_t': ('signed char', 1),
          'char': ('char', 1), 'RECT': ('RECT', 8), 'PALETTEENTRY': ('PALETTEENTRY', 4),
          'HGLOBAL': ('HGLOBAL', 2), 'HPALETTE': ('HPALETTE', 2), 'HDC': ('HDC', 2),
          'HWND': ('HWND', 2), 'HINSTANCE': ('HINSTANCE', 2), 'BOOL': ('BOOL', 2),
          'SPRITEPROC': ('SPRITEPROC', 4), 'LOGPALETTE': ('LOGPALETTE', 8),
          'BITMAPINFO_PAL': ('BITMAPINFOHEADER', 40)}
SCALAR.update({k: (k, v) for k, v in SIZES.items()})

# fields whose 16-bit type is not what the port's type suggests (found while matching):
# (record, field) -> C type
FIELD_TYPES = {
    # (width and height stay int: compared signed in FlyerProc; halving them is shr, so the
    # original casts to unsigned there)
    ('WAPSPRITE', 'f72'): 'unsigned',
    ('WAPSPRITE', 'flags'): 'int',              # zeroed together with int fields (WAP_AddSprite)
    ('WAPSPRITE', 'draw_flags'): 'int',
    ('WAPSPRITE', 'obj_flags'): 'int',
    ('WAP', 'page1'): 'BYTE _huge *',           # __AHINCR arithmetic
    ('WAP', 'page2'): 'BYTE _huge *',
    ('WAPIMAGE', 'data'): 'BYTE _huge *',
    ('WAP', 'f262c'): 'HPALETTE',               # zeroed with f262a as one 32-bit store (InitPages)
}

# globals whose 16-bit type is not what data.h's suggests (none yet: g_inGame, g_demoRunning,
# g_titleShowing, g_noGame and g_musicPokesEnding match in H_wndproc only as unsigned but in
# I_player only as int, so H_wndproc overrides them itself; see docs/MATCHING.md)
EXTERN_TYPES = {}

FIELD = re.compile(r'^\s+((?:const\s+)?[A-Za-z_]\w*)\s*(\*?)\s*(\w+)\s*(?:\[([^\]]+)\])?\s*;\s*/\*\s*([0-9A-Fa-f]+)\b')


def records(text):
    """[(name, [(offset, type, ptr, field, count)])] in the order of wap.h"""
    out = []
    for m in re.finditer(r'(?:typedef struct\s*\{|struct (\w+)\s*\{)(.*?)\n\}\s*(\w*)\s*;', text, re.S):
        name = m.group(1) or m.group(3)
        fields = []
        for line in m.group(2).splitlines():
            f = FIELD.match(line)
            if f:
                typ, ptr, field, count, off = f.groups()
                fields.append((int(off, 16), typ.replace('const ', ''), ptr, field,
                               int(count, 0) if count else None))
        out.append((name, fields))
    return out


def emit(name, fields):
    size = SIZES[name]
    over = {f: t for (r, f), t in FIELD_TYPES.items() if r == name}
    lines = [f'struct {name} {{']
    at = 0
    fields = sorted(fields, key=lambda f: f[0])
    for i, (off, typ, ptr, field, count) in enumerate(fields):
        if off < at:
            continue                                  # a field sharing an offset (a union in use)
        if off > at:
            lines.append(f'    BYTE pad{at:04X}[0x{off - at:X}];')
            at = off
        nxt = fields[i + 1][0] if i + 1 < len(fields) else size
        span = nxt - off
        if span == 0:
            # the same bytes under another name (a RECT over four ints): the parts are kept;
            # use (RECT FAR *)&parts instead
            lines.append(f'    /* {field} ({typ}) is the fields that follow */')
            continue
        n = count or 1
        if ptr:
            ctype, csize = (SCALAR.get(typ, (typ, 0))[0] + ' FAR *'), 4
        elif typ in SCALAR:
            ctype, csize = SCALAR[typ][0] + ' ', SCALAR[typ][1]
        else:
            ctype, csize = None, 0
        if field in over:                             # the type changes, the size does not
            ctype = over[field] + ' '
        if ctype and csize * n == span:
            arr = f'[{count if isinstance(count, int) and count < 10 else hex(count)}]' if count else ''
            lines.append(f'    {ctype}{field}{arr};'.replace('* ', '*'))
        elif ctype and csize * n < span:
            arr = f'[{hex(count)}]' if count else ''
            lines.append(f'    {ctype}{field}{arr};'.replace('* ', '*'))
            lines.append(f'    BYTE {field}_rest[0x{span - csize * n:X}];')
        else:
            lines.append(f'    BYTE {field}[0x{span:X}];       /* {typ}{ptr}{"[" + str(count) + "]" if count else ""} */')
        at = nxt
    if at < size:
        lines.append(f'    BYTE pad{at:04X}[0x{size - at:X}];')
    lines.append('};')
    lines.append(f'typedef char check_{name}[sizeof(struct {name}) == 0x{size:X} ? 1 : -1];')
    return '\n'.join(lines)


def generate():
    recs = records(open(SRC).read())
    out = ['/* wap16.h: the WAP engine\'s records with the original\'s 16-bit layout, for the matching',
           ' * build. Written by decomp/tools/gen_mm16.py from src/wap/wap.h: do not edit. */',
           '#ifndef WAP16_H', '#define WAP16_H', '',
           '/* the original was built with STRICT handle types */',
           '#ifndef STRICT', '#define STRICT', '#endif', '#include <windows.h>', '',
           '#pragma pack(1)', '']
    for name in SIZES:
        out.append(f'typedef struct {name} {name};')
    out.append('typedef int (FAR *SPRITEPROC)(WAPSPRITE FAR *spr);')
    out.append('')
    by = dict(recs)
    for name in SIZES:
        out.append(emit(name, by[name]))
        out.append('')
    out.append('#pragma pack()')
    out.append('')
    out.append('#endif')
    return '\n'.join(out) + '\n'


# 32-bit port type -> 16-bit original
PARAM_TYPES = [(r'\bint16_t\b', 'int'), (r'\buint16_t\b', 'unsigned'), (r'\bint32_t\b', 'long'),
               (r'\buint32_t\b', 'DWORD'), (r'\buint8_t\b', 'BYTE'),
               (r'\b(WAP|WAPSPRITE|WAPPAT|WAPOBJ|WAPROOM|WAPIMAGE|WAPTILE)\s*\*', r'\1 FAR *'),
               (r'\bvoid\s*\*', 'void FAR *'), (r'\bLRESULT\b', 'LONG')]
# prototypes whose 16-bit types are not what the port's types suggest (found while matching)
OVERRIDES = {
    'WAP_MergeRects': 'BOOL WAP_MergeRects(const int FAR *a, unsigned ka, const int FAR *b, unsigned kb, int dx, int dy, int FAR *out)',
    'WAP_DelSprites': 'int WAP_DelSprites(WAP FAR *w, unsigned cls)',
    'WAP_AddPat': 'WAPPAT FAR *WAP_AddPat(WAP FAR *w, unsigned x, unsigned y, int image, int frame)',
    'WAP_TileRect': 'void WAP_TileRect(WAP FAR *w, int x, int y, const RECT FAR *tilerect, RECT FAR *out)',
    'WAP_LadderAt': 'BOOL WAP_LadderAt(WAP FAR *w, int x, int y, int FAR *outx)',
    'WAP_OnFloor': 'BOOL WAP_OnFloor(WAP FAR *w, WAPSPRITE FAR *spr, int x, int y, int FAR *outy)',
    'WAP_HitWallRight': 'BOOL WAP_HitWallRight(WAP FAR *w, WAPSPRITE FAR *spr, int x, int y, int FAR *outx)',
    'WAP_HitWallLeft': 'BOOL WAP_HitWallLeft(WAP FAR *w, WAPSPRITE FAR *spr, int x, int y, int FAR *outx)',
    'WAP_HitCeiling': 'BOOL WAP_HitCeiling(WAP FAR *w, WAPSPRITE FAR *spr, int x, int y, int FAR *outy)',
    'WAP_ClimbUp': 'BOOL WAP_ClimbUp(WAP FAR *w, WAPSPRITE FAR *spr, int x, int y, int FAR *outy)',
    'WAP_ClimbDown': 'BOOL WAP_ClimbDown(WAP FAR *w, WAPSPRITE FAR *spr, int x, int y, int FAR *outy)',
    'WAP_OnPlatform': 'BOOL WAP_OnPlatform(WAP FAR *w, WAPSPRITE FAR *spr, int x, int y, int FAR *outy)',
    'WAP_LoadPageRLE': 'BOOL WAP_LoadPageRLE(WAP FAR *w, HFILE f, const BITMAPINFOHEADER FAR *bih, int page)',
}
PASCAL = re.compile(r'^(Dlg\w+|MainWndProc|WinMain)$')


def to16(decl):
    for a, b in PARAM_TYPES:
        decl = re.sub(a, b, decl)
    return decl


def prototypes(path):
    """the function declarations of a header, with their address comments, in 16-bit types"""
    out = []
    text = open(path).read()
    for m in re.finditer(r'^(?:/\*\s*(\d:[0-9a-f]{4})\s*\*/\n)?([A-Za-z][\w ]*?[\s*](\w+)\(([^;]*)\));(?:\s*/\*\s*(\d:[0-9a-f]{4})\s*\*/)?',
                         text, re.M):
        addr = m.group(1) or m.group(5)
        if not addr:
            continue
        decl, name = m.group(2), m.group(3)
        decl = OVERRIDES.get(name, to16(decl))
        if PASCAL.match(name):
            decl = decl.replace(name + '(', 'FAR PASCAL ' + name + '(', 1)
        out.append(f'{decl};{" " * max(1, 100 - len(decl))}/* {addr} */')
    return out


def externs(path):
    out = []
    for line in open(path):
        m = re.match(r'^extern (.*?);\s*(/\*.*\*/)?', line)
        if m:
            decl = to16(m.group(1))
            name = re.search(r'(\w+)\s*(?:\[[^\]]*\])?$', decl).group(1)
            if name in EXTERN_TYPES:
                decl = f'{EXTERN_TYPES[name]} {name}'
            out.append(f'extern {decl};')
    return out


def generate2():
    out = ['/* mm16.h: the game\'s and the engine\'s functions and the game\'s globals with 16-bit types, for',
           ' * the matching build. Written by decomp/tools/gen_mm16.py from src/wap/wap.h, src/game/game.h',
           ' * and src/game/data.h: do not edit. Medium model: functions are far, data near; pointers to the',
           ' * engine\'s records are far. */',
           '#ifndef MM16_H', '#define MM16_H', '', '#include "wap16.h"', '',
           '/* WaveMix (WAVEMIX.DLL) */',
           'typedef HANDLE HWAVEMIX;',
           'typedef struct MIXWAVE MIXWAVE, FAR *LPMIXWAVE;',
           'typedef struct { WORD wSize; HWAVEMIX hMixSession; int iChannel; LPMIXWAVE lpMixWave;',
           '                 HWND hWndNotify; DWORD dwFlags; WORD wLoops; } MIXPLAYPARAMS;', '',
           'HWAVEMIX FAR PASCAL WaveMixInit(void);',
           'UINT FAR PASCAL WaveMixActivate(HWAVEMIX mix, BOOL activate);',
           'LPMIXWAVE FAR PASCAL WaveMixOpenWave(HWAVEMIX mix, LPCSTR name, HINSTANCE inst, DWORD flags);',
           'UINT FAR PASCAL WaveMixOpenChannel(HWAVEMIX mix, int channel, DWORD flags);',
           'UINT FAR PASCAL WaveMixPlay(MIXPLAYPARAMS FAR *params);',
           'UINT FAR PASCAL WaveMixFlushChannel(HWAVEMIX mix, int channel, DWORD flags);',
           'UINT FAR PASCAL WaveMixCloseChannel(HWAVEMIX mix, int channel, DWORD flags);',
           'UINT FAR PASCAL WaveMixFreeWave(HWAVEMIX mix, LPMIXWAVE wave);',
           'UINT FAR PASCAL WaveMixCloseSession(HWAVEMIX mix);',
           'void FAR PASCAL WaveMixPump(void);',
           '#define WMIX_QUEUEWAVE 0x00',
           '#define WMIX_CLEARQUEUE 0x01',
           '#define WMIX_USELRUCHANNEL 0x02',
           '#define WMIX_HIGHPRIORITY 0x04',
           '#define WMIX_WAIT 0x08',
           '#define WMIX_ALL 0x0001',
           '#define WMIX_NOREMIX 0x0002',
           '#define WMIX_OPENSINGLE 0',
           '#define WMIX_OPENALL 1',
           '#define WMIX_OPENCOUNT 2',
           '#define WMIX_FILE 0x0001',
           '#define WMIX_RESOURCE 0x0002',
           '#define WMIX_MEMORY 0x0004', '',
           '/* the timer in MICRO1.DLL */',
           'BOOL FAR PASCAL TIMER_INIT(UINT ms, UINT msg, HWND hwnd);',
           'void FAR PASCAL TIMER_DONE(void);',
           'UINT FAR PASCAL TIMER_GETMIN(void);',
           '/* GTIMER.DLL */',
           'BOOL FAR PASCAL TIMER_EXIST(void);', '',
           '#define TBL_END ((int)0xDCBA)', '',
           '/* the engine */']
    out += prototypes(SRC)
    out += ['', '/* the game */']
    out += prototypes(GAME_H)
    out += ['', '/* the game\'s globals */']
    out += externs(DATA_H)
    out += ['', '#endif']
    return '\n'.join(out) + '\n'


def main():
    stale = []
    for path, text in ((OUT, generate()), (OUT2, generate2())):
        if '--check' in sys.argv:
            if not os.path.exists(path) or open(path).read() != text:
                stale.append(os.path.relpath(path, ROOT))
            continue
        os.makedirs(os.path.dirname(path), exist_ok=True)
        open(path, 'w', newline='\n').write(text)
        print('wrote', os.path.relpath(path, ROOT))
    if stale:
        print(', '.join(stale), 'out of date: run python decomp/tools/gen_mm16.py')
        return 1
    return 0


if __name__ == '__main__':
    sys.exit(main())
