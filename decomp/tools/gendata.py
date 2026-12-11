#!/usr/bin/env python3
"""Writes src/game/data.c, the game's global variables with their initial values from MICRO1.EXE's
data segment (segment 3). The list of globals and their types is GLOBALS below; array lengths not
given run to the next global. Run once by the maintainers; the output is committed."""
import os, struct, sys
sys.path.insert(0, os.path.dirname(__file__))
import ne

# address, type, element count (None: a scalar; 0: up to the next global), comment
GLOBALS = [
    (0x003e, 'int16_t', None, '[Sound] Music: music wanted'),
    (0x0040, 'int16_t', None, 'a MIDI device exists'),
    (0x0042, 'int16_t', None, 'music pause nesting count'),
    (0x0044, 'HINSTANCE', None, 'given to the music init'),
    (0x0046, 'HWND', None, 'the window that gets MM_MCINOTIFY'),
    (0x012a, 'int16_t', 0, 'fall steps (2:1954)'),
    (0x0154, 'int16_t', 0, 'jump-up steps (2:1954)'),
    (0x017e, 'int16_t', 0, 'bobbing shot y steps'),
    (0x01a2, 'int16_t', 0, 'arc shot y steps (2:0230)'),
    (0x01b4, 'int16_t', 0, 'puff frames (2:0540)'),
    (0x01f0, 'int16_t', 0, 'fall y steps when shot'),
    (0x022c, 'int16_t', 0, '2:24e2 frame delays'),
    (0x0256, 'int16_t', 0, '2:24e2 y steps'),
    (0x0280, 'int16_t', None, 'quitting'),
    (0x0282, 'int16_t', None, 'busy: inside a tick or a paint'),
    (0x0284, 'int16_t', None, 'paused'),
    (0x0286, 'int16_t', None, 'a menu is open'),
    (0x0288, 'int16_t', None, 'a dialog is open or the window is minimised'),
    (0x028a, 'int16_t', None, '[Speed] SkipFrames'),
    (0x028c, 'int16_t', None, 'skip-frames toggle'),
    (0x028e, 'int16_t', None, '[Display] FancyWipes'),
    (0x0290, 'int16_t', None, 'cheat mode (keys 1 to 6)'),
    (0x0292, 'int16_t', None, '[Display] RemapPal'),
    (0x0294, 'int16_t', None, '[Display] EnergyBar'),
    (0x0296, 'int16_t', None, 'long jump (spring board)'),
    (0x0298, 'int16_t', None, 'a sound device exists'),
    (0x029a, 'int16_t', None, 'title-music counter'),
    (0x029e, 'int16_t', None, 'the window is inactive'),
    (0x02a0, 'int16_t', None, 'the MICRO1.DLL timer is running'),
    (0x02a2, 'int16_t', None, 'the SetTimer timer is running'),
    (0x02a6, 'uint16_t', None, '[Speed] Timer: ms per tick'),
    (0x02a8, 'int16_t', None, 'MICRO1.DLL timer usable'),
    (0x02ae, 'int16_t', None, 'About Music / Programmer count (Monolith egg)'),
    (0x02b0, 'int16_t', None, 'long jump count'),
    (0x02b2, 'int16_t', None, ''),
    (0x02b4, 'int16_t', None, ''),
    (0x02b6, 'int16_t', None, '[Use] NumRuns'),
    (0x02b8, 'int16_t', None, '[Use] NewNumRuns'),
    (0x02c2, 'uint16_t', None, 'key left'),
    (0x02c4, 'uint16_t', None, 'key right'),
    (0x02c6, 'uint16_t', None, 'key up'),
    (0x02c8, 'uint16_t', None, 'key down'),
    (0x02ca, 'uint16_t', None, 'key jump (Space)'),
    (0x02cc, 'uint16_t', None, 'key fire (Insert)'),
    (0x02ce, 'uint16_t', None, 'key fire (Z)'),
    (0x02d0, 'int16_t', None, 'jump key latch'),
    (0x02d2, 'int16_t', None, 'fire key 1 latch'),
    (0x02d4, 'int16_t', None, 'fire key 2 latch'),
    (0x02d6, 'int16_t', None, 'frames standing still'),
    (0x02d8, 'int16_t', None, 'debug frame delay'),
    (0x02da, 'int16_t', None, ''),
    (0x02dc, 'uint16_t', None, 'next vehicle image'),
    (0x02de, 'int16_t', None, 'the demo is over'),
    (0x02e0, 'int16_t', None, 'a game is being played'),
    (0x02e2, 'int16_t', None, 'music end pokes g_2b92'),
    (0x02e4, 'int16_t', None, 'the demo is running'),
    (0x02e6, 'int16_t', None, 'the title pages are showing'),
    (0x02e8, 'int16_t', None, 'no game (title or demo)'),
    (0x02ea, 'int16_t', None, 'power-up in use (0 to 5)'),
    (0x02ec, 'int16_t', None, 'power-up frames left'),
    (0x0300, 'int16_t', None, 'RASTERCAPS'),
    (0x0302, 'int16_t', None, 'palette device'),
    (0x0304, 'int16_t', None, 'About Programmer count'),
    (0x0306, 'int16_t', None, 'About Music count'),
    (0x0a0e, 'int16_t', 0, 'table'),
    (0x0a2e, 'int16_t', 0, 'table'),
    (0x0a50, 'int16_t', 0, 'table'),
    (0x0a72, 'int16_t', 0, 'table: the Monolith frames'),
    (0x0aa8, 'int16_t', 0, 'table'),
    (0x0ac0, 'int16_t', 0, 'table: the closing animation'),
    (0x0c24, 'int16_t', None, 'walking speed'),
    (0x0c26, 'int16_t', None, 'climbing speed'),
    (0x0c2c, 'int16_t', 0, 'table'),
    (0x0c38, 'int16_t', 0, 'table'),
    (0x0c48, 'int16_t', 0, 'table'),
    (0x0c88, 'int16_t', 0, 'table'),
    (0x0ca8, 'int16_t', 0, 'table'),
    (0x0cc8, 'int16_t', 0, 'table'),
    (0x0ce0, 'int16_t', 0, 'table'),
    (0x0d1c, 'int16_t', 0, 'table'),
    (0x0d4c, 'int16_t', None, '[Sound] SoundOn'),
    (0x0d4e, 'int16_t', None, '[Sound] UseWaveMix'),
    (0x0d50, 'int16_t', None, 'WaveMix in use'),
    (0x0d52, 'int16_t', None, 'a wave device exists'),
    (0x0d54, 'int16_t', None, 'WaveMix active'),
    (0x0d56, 'HWAVEMIX', None, 'the WaveMix session'),
    (0x0d58, 'int16_t', None, 'count of g_2ba8'),
    (0x0d5a, 'HINSTANCE', None, 'given to the sound init'),
    (0x0d5c, 'HWND', None, 'given to the sound init'),
    (0x12d0, 'MIXPLAYPARAMS', None, 'WaveMix play parameters'),
    (0x12e2, 'LPMIXWAVE', 24, 'effects 1 to 23'),
    (0x1346, 'char', 0, 'folder of g_16e0'),
    (0x13c6, 'HWND', None, 'the main window'),
    (0x13c8, 'int16_t', None, 'title countdown'),
    (0x13cc, 'char', 0, 'sprintf buffer'),
    (0x15cc, 'char', 0, 'drive of g_16e0'),
    (0x15d2, 'int16_t', None, ''),
    (0x15d4, 'int16_t', None, ''),
    (0x165a, 'HDC', None, 'the window DC'),
    (0x16dc, 'UINT', None, 'SetTimer id'),
    (0x16e0, 'char', 0x80, 'Windows folder'),
    (0x1760, 'char', 0x80, 'module path'),
    (0x17e4, 'char', 0, 'extension of g_1760'),
    (0x17ea, 'char', 0, 'folder of g_1760'),
    (0x186a, 'int16_t', None, 'title stage'),
    (0x186c, 'RECT', None, 'the view in the window'),
    (0x1878, 'void *', 24, 'locked WAVE resources'),
    (0x18de, 'int16_t', None, 'PLANES'),
    (0x18e0, 'int16_t', None, 'real mode'),
    (0x18e2, 'int16_t', None, 'screen height'),
    (0x18ec, 'char', 0, 'name of g_1760'),
    (0x18fb, 'char', 0, 'drive of g_1760'),
    (0x1900, 'char', 0x80, 'the INI file path'),
    (0x1988, 'int16_t', None, ''),
    (0x198e, 'HACCEL', None, 'the accelerators'),
    (0x1990, 'uint8_t', 0xf16, 'the MICRO1.GSF image'),
    (0x28a6, 'char', 0xfa, 'path of WAVEMIX.INI'),
    (0x29a6, 'int16_t', None, 'power-up length'),
    (0x29a8, 'int16_t', None, 'demo countdown'),
    (0x29b0, 'int16_t', None, 'display colours'),
    (0x29b2, 'WAP *', None, 'the WAP context'),
    (0x29b6, 'WAPSPRITE *', None, 'the player sprite'),
    (0x29ba, 'int16_t', None, 'jump length'),
    (0x29bc, 'int16_t', None, 'slot picked in the save/restore dialogs'),
    (0x29be, 'int16_t', None, ''),
    (0x29c0, 'char', 0, 'the current music file'),
    (0x2ac0, 'int16_t', None, 'Windows 3.10 or later'),
    (0x2ac6, 'HGLOBAL', 24, 'WAVE resource handles'),
    (0x2b7a, 'int16_t', None, 'screen width'),
    (0x2b7c, 'HINSTANCE', None, 'the instance'),
    (0x2b7e, 'int16_t', None, ''),
    (0x2b8c, 'int16_t', None, 'title page showing, 1 or 2'),
    (0x2b90, 'int16_t', None, 'average character width'),
    (0x2b92, 'WAPSPRITE *', None, 'the ending sprite'),
    (0x2b96, 'int16_t', None, 'scratch y'),
    (0x2b98, 'int16_t', None, 'scratch x'),
    (0x2b9a, 'int16_t', None, 'text height + descent'),
    (0x2b9c, 'int16_t', None, 'BITSPIXEL'),
    (0x2ba8, 'LPMIXWAVE', 256, 'WAV files opened by 2:8476'),
]
SIZES = {'int16_t': 2, 'uint16_t': 2, 'char': 1, 'uint8_t': 1, 'RECT': 8, 'MIXPLAYPARAMS': 18}
FAR = 4
END = 0x2fb0


def size_of(t):
    return SIZES.get(t, FAR if (t.endswith('*') or t[0] == 'H' or t.startswith('LP') or t == 'UINT') else 2)


def main():
    root = os.path.join(os.path.dirname(__file__), '..', '..')
    gdir = os.environ.get('MICROMAN_DIR', os.path.join(root, 'gamefiles'))
    exe = ne.NE(os.path.join(gdir, 'MICRO1.EXE'))
    ds = exe.segs[2].data
    byte = lambda a: ds[a] if a < len(ds) else 0
    word = lambda a: byte(a) | byte(a + 1) << 8
    out = ['/* data.c: the game\'s global variables, with their initial values from MICRO1.EXE\'s data',
           ' * segment. Written by decomp/tools/gendata.py; the names are their addresses there. */',
           '#include "game.h"', '']
    hdr = []
    for i, (a, t, n, c) in enumerate(GLOBALS):
        nxt = GLOBALS[i + 1][0] if i + 1 < len(GLOBALS) else END
        es = size_of(t)
        if n == 0:
            n = (nxt - a) // es
        name = 'g_%x' % a
        dims = '[%d]' % n if n else ''
        tt = t if not t.endswith('*') else t[:-1].rstrip() + ' *'
        sep = '' if tt.endswith('*') else ' '
        decl = '%s%s%s%s' % (tt, sep, name, dims)
        com = ('    /* %s */' % c) if c else ''
        hdr.append('extern %s;%s' % (decl, com))
        cnt = n or 1
        if t in ('int16_t', 'uint16_t'):
            vals = [word(a + 2 * k) for k in range(cnt)]
            if t == 'int16_t':
                vals = [v - 0x10000 if v & 0x8000 else v for v in vals]
            if not any(vals):
                init = ''
            elif n:
                items = ['TBL_END' if v == -9030 else str(v) for v in vals]
                lines, line = [], '    '
                for it in items:
                    if len(line) + len(it) + 2 > 100:
                        lines.append(line.rstrip())
                        line = '    '
                    line += it + ', '
                lines.append(line.rstrip().rstrip(','))
                init = ' = {\n' + '\n'.join(lines) + '\n}'
            else:
                init = ' = %d' % vals[0]
        elif t in ('char', 'uint8_t'):
            bs = bytes(byte(a + k) for k in range(cnt))
            init = '' if not any(bs) else ' = {' + ', '.join(str(b) for b in bs) + '}'
        elif t == 'RECT':
            v = [word(a + 2 * k) for k in range(4)]
            init = ' = {%d, %d, %d, %d}' % tuple(v)
        else:
            init = ''
        out.append('%s%s;%s' % (decl, init, com))
    open(os.path.join(root, 'src', 'game', 'data.c'), 'w').write('\n'.join(out) + '\n')
    open(os.path.join(root, 'src', 'game', 'data.h'), 'w').write(
        '/* data.h: the game\'s global variables (data.c). Written by decomp/tools/gendata.py. */\n'
        '#ifndef DATA_H\n#define DATA_H\n\n' + '\n'.join(hdr) + '\n\n#endif\n')


main()
