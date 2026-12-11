#!/usr/bin/env python3
"""Writes src/game/data.c, the game's global variables with their initial values from MICRO1.EXE's
data segment (segment 3). The list of globals and their types is GLOBALS below; array lengths not
given run to the next global. Run once by the maintainers; the output is committed."""
import os, struct, sys
sys.path.insert(0, os.path.dirname(__file__))
import ne

# address, name, type, element count (None: a scalar; 0: up to the next global), comment
GLOBALS = [
    (0x003e, 'g_musicOn', 'int16_t', None, '[Sound] Music: music wanted (cleared when there is no MIDI device)'),
    (0x0040, 'g_midiDevice', 'int16_t', None, 'a MIDI device exists'),
    (0x0042, 'g_musicPauseCount', 'int16_t', None, 'music pause nesting count'),
    (0x0044, 'g_musicInst', 'HINSTANCE', None, 'MusicInit\'s instance argument; stored, never read'),
    (0x0046, 'g_musicWnd', 'HWND', None, 'the window that gets MM_MCINOTIFY'),
    (0x012a, 'g_bossFallSteps', 'int16_t', 0, 'y steps down for the jumping boss 2:1954'),
    (0x0154, 'g_bossJumpSteps', 'int16_t', 0, 'y steps up for the jumping boss 2:1954'),
    (0x017e, 'g_bobShotSteps', 'int16_t', 0, 'y steps of the level bobbing shot 2:0336'),
    (0x01a2, 'g_arcShotSteps', 'int16_t', 0, 'y steps over the top of the arc shot 2:0230'),
    (0x01b4, 'g_puffFrames', 'int16_t', 0, 'frames of the puff (2:0540, 2:05aa)'),
    (0x01f0, 'g_shotFallSteps', 'int16_t', 0, 'y steps of an enemy falling off the screen when shot'),
    (0x022c, 'g_stretchDelays', 'int16_t', 0, 'frame delays of the stretcher 2:24e2'),
    (0x0256, 'g_stretchSteps', 'int16_t', 0, 'y steps of the stretcher 2:24e2'),
    (0x0280, 'g_quitting', 'int16_t', None, 'quitting (WM_CLOSE, WM_DESTROY, Exit)'),
    (0x0282, 'g_busy', 'int16_t', None, 'inside a tick or a paint; the timer does nothing while set'),
    (0x0284, 'g_paused', 'int16_t', None, 'paused'),
    (0x0286, 'g_menuOpen', 'int16_t', None, 'a menu is open (WM_MENUSELECT)'),
    (0x0288, 'g_suspended', 'int16_t', None, 'a dialog is open or the window is minimised: ticks do nothing'),
    (0x028a, 'g_skipFrames', 'int16_t', None, '[Speed] SkipFrames'),
    (0x028c, 'g_skipFrameToggle', 'int16_t', None, 'flips every tick when skipping frames'),
    (0x028e, 'g_fancyWipes', 'int16_t', None, '[Display] FancyWipes'),
    (0x0290, 'g_cheatMode', 'int16_t', None, 'cheat mode (keys 1 to 6); nothing sets it'),
    (0x0292, 'g_remapPal', 'int16_t', None, '[Display] RemapPal'),
    (0x0294, 'g_energyBar', 'int16_t', None, '[Display] EnergyBar'),
    (0x0296, 'g_longJump', 'int16_t', None, 'long jump in progress (thrown by a spring board)'),
    (0x0298, 'g_soundDevice', 'int16_t', None, 'a sound device exists'),
    (0x029a, 'g_titleMusicCount', 'int16_t', None, 'title music plays when 2 (every third title); set to 2 on death and restart'),
    (0x029e, 'g_inactive', 'int16_t', None, 'the window is inactive (WM_ACTIVATE)'),
    (0x02a0, 'g_dllTimerOn', 'int16_t', None, 'the MICRO1.DLL timer is running'),
    (0x02a2, 'g_winTimerOn', 'int16_t', None, 'the SetTimer timer is running'),
    (0x02a6, 'g_timerMs', 'uint16_t', None, '[Speed] Timer: ms per tick'),
    (0x02a8, 'g_dllTimerOk', 'int16_t', None, 'MICRO1.DLL timer usable (else Set Speed is greyed)'),
    (0x02ae, 'g_aboutEggCount', 'int16_t', None, 'About Music / About Programmer count; past 6 shows the Monolith egg'),
    (0x02b0, 'g_longJumpCount', 'int16_t', None, 'frames of the long jump (ends past 0x14)'),
    (0x02b2, 'g_2b2', 'int16_t', None, 'set from g_2b4 by IDM_DBG_FASTEST, never read'),
    (0x02b4, 'g_2b4', 'int16_t', None, 'initial 250; only copied into g_2b2'),
    (0x02b6, 'g_numRuns', 'int16_t', None, '[Use] NumRuns'),
    (0x02b8, 'g_newNumRuns', 'int16_t', None, '[Use] NewNumRuns'),
    (0x02c2, 'g_keyLeft', 'uint16_t', None, 'Left key state'),
    (0x02c4, 'g_keyRight', 'uint16_t', None, 'Right key state'),
    (0x02c6, 'g_keyUp', 'uint16_t', None, 'Up key state'),
    (0x02c8, 'g_keyDown', 'uint16_t', None, 'Down key state'),
    (0x02ca, 'g_keyJump', 'uint16_t', None, 'jump key (Space), 0 while latched'),
    (0x02cc, 'g_keyFire', 'uint16_t', None, 'fire key (Insert), 0 while latched'),
    (0x02ce, 'g_keyFire2', 'uint16_t', None, 'fire key (Z), 0 while latched'),
    (0x02d0, 'g_jumpLatch', 'int16_t', None, 'jump key latch (set by the player, cleared when Space is up)'),
    (0x02d2, 'g_fireLatch', 'int16_t', None, 'fire key (Insert) latch'),
    (0x02d4, 'g_fireLatch2', 'int16_t', None, 'fire key (Z) latch'),
    (0x02d6, 'g_stillFrames', 'int16_t', None, 'frames the player has stood still (past 10000 he dies)'),
    (0x02d8, 'g_debugDelay', 'int16_t', None, 'debug frame delay (menu 802 to 805), 0 to 500'),
    (0x02da, 'g_2da', 'int16_t', None, 'set to 1 by IDM_DBG_FASTEST, never read'),
    (0x02dc, 'g_vehicleImage', 'uint16_t', None, 'next vehicle image (0x17 to 0x19)'),
    (0x02de, 'g_vehiclePasses', 'int16_t', None, 'vehicle passes; the demo ends at 1 or more'),
    (0x02e0, 'g_inGame', 'int16_t', None, 'a game is being played'),
    (0x02e2, 'g_musicPokesEnding', 'int16_t', None, 'the music ending pokes the ending sprite g_2b92'),
    (0x02e4, 'g_demoRunning', 'int16_t', None, 'the demo is running'),
    (0x02e6, 'g_titleShowing', 'int16_t', None, 'the title pages are showing'),
    (0x02e8, 'g_noGame', 'int16_t', None, 'no game (title or demo): game commands do nothing'),
    (0x02ea, 'g_powerUp', 'int16_t', None, 'power-up in use (0 to 5)'),
    (0x02ec, 'g_powerUpFrames', 'int16_t', None, 'power-up frames left'),
    (0x0300, 'g_rasterCaps', 'int16_t', None, 'GetDeviceCaps RASTERCAPS'),
    (0x0302, 'g_paletteDevice', 'int16_t', None, 'palette device (RASTERCAPS & RC_PALETTE)'),
    (0x0304, 'g_aboutProgCount', 'int16_t', None, 'About Programmer count'),
    (0x0306, 'g_aboutMusicCount', 'int16_t', None, 'About Music count'),
    (0x0a0e, 'g_springFrames', 'int16_t', 0, 'spring-board frames after it throws (2:6394)'),
    (0x0a2e, 'g_blockOnFrames', 'int16_t', 0, 'frames 1 to 7 of the come-and-go block before the tile becomes f26 (2:6666)'),
    (0x0a50, 'g_blockOffFrames', 'int16_t', 0, 'frames 7 to 1 of the come-and-go block before the tile becomes f28 (2:6666)'),
    (0x0a72, 'g_monolithFrames', 'int16_t', 0, 'the Monolith frames (2:690C)'),
    (0x0aa8, 'g_decorFrames', 'int16_t', 0, 'frames of the animated decoration 2:6866'),
    (0x0ac0, 'g_endingAnim', 'int16_t', 0, 'the closing MicroMan animation (2:690C; 99 is a pause)'),
    (0x0c24, 'g_walkSpeed', 'int16_t', None, 'walking speed (x step)'),
    (0x0c26, 'g_climbSpeed', 'int16_t', None, 'climbing speed (y step)'),
    (0x0c2c, 'g_playerJumpSteps', 'int16_t', 0, 'player\'s jump-up y steps (sprite f78)'),
    (0x0c38, 'g_playerFallSteps', 'int16_t', 0, 'player\'s fall y steps (sprite f84)'),
    (0x0c48, 'g_walkFrames', 'int16_t', 0, 'player\'s walking frames'),
    (0x0c88, 'g_climbUpFrames', 'int16_t', 0, 'player\'s frames climbing up a ladder'),
    (0x0ca8, 'g_climbDownFrames', 'int16_t', 0, 'player\'s frames climbing down a ladder'),
    (0x0cc8, 'g_hurtFrames', 'int16_t', 0, 'player\'s flashing frames when hit (2:74BA)'),
    (0x0ce0, 'g_deathFallSteps', 'int16_t', 0, 'y steps of the dead player falling off the screen (2:7572)'),
    (0x0d1c, 'g_shotDropSteps', 'int16_t', 0, 'x steps of a shot that hit dropping away (2:8056)'),
    (0x0d4c, 'g_soundOn', 'int16_t', None, '[Sound] SoundOn'),
    (0x0d4e, 'g_useWaveMix', 'int16_t', None, '[Sound] UseWaveMix'),
    (0x0d50, 'g_waveMixOn', 'int16_t', None, 'WaveMix in use'),
    (0x0d52, 'g_waveDevice', 'int16_t', None, 'a wave output device exists'),
    (0x0d54, 'g_waveMixActive', 'int16_t', None, 'WaveMix activated (WaveMixActivate state)'),
    (0x0d56, 'g_waveMix', 'HWAVEMIX', None, 'the WaveMix session'),
    (0x0d58, 'g_extraWaveCount', 'int16_t', None, 'count of g_2ba8'),
    (0x0d5a, 'g_soundInst', 'HINSTANCE', None, 'instance given to the sound init (WAVE resources)'),
    (0x0d5c, 'g_soundWnd', 'HWND', None, 'window given to the sound init'),
    (0x12d0, 'g_mixPlayParams', 'MIXPLAYPARAMS', None, 'WaveMix play parameters'),
    (0x12e2, 'g_effectWaves', 'LPMIXWAVE', 24, 'WaveMix waves of effects 1 to 23'),
    (0x1346, 'g_winDirPath', 'char', 0, 'folder of the Windows folder; written by splitpath, never read'),
    (0x13c6, 'g_mainWnd', 'HWND', None, 'the main window'),
    (0x13c8, 'g_titleCountdown', 'int16_t', None, 'title countdown in ticks'),
    (0x13cc, 'g_iniBuf', 'char', 0, 'sprintf buffer for the INI writes'),
    (0x15cc, 'g_winDrive', 'char', 0, 'drive of the Windows folder; written by splitpath, never read'),
    (0x15d2, 'g_15d2', 'int16_t', None, 'only cleared at startup'),
    (0x15d4, 'g_15d4', 'int16_t', None, 'only cleared at startup'),
    (0x165a, 'g_wndDC', 'HDC', None, 'the window DC'),
    (0x16dc, 'g_timerId', 'UINT', None, 'SetTimer id'),
    (0x16e0, 'g_winDir', 'char', 0x80, 'Windows folder'),
    (0x1760, 'g_modulePath', 'char', 0x80, 'module path'),
    (0x17e4, 'g_exeExt', 'char', 0, 'extension of g_1760; written by splitpath, never read'),
    (0x17ea, 'g_exeDir', 'char', 0, 'folder of g_1760; written by splitpath, never read'),
    (0x186a, 'g_titleStage', 'int16_t', None, 'title stage (-1 restart, 1 to 3 pages, past 3 the demo)'),
    (0x186c, 'g_viewRect', 'RECT', None, 'the view in the window'),
    (0x1878, 'g_waveData', 'void *', 24, 'locked WAVE resources (non-WaveMix sounds)'),
    (0x18de, 'g_planes', 'int16_t', None, 'GetDeviceCaps PLANES'),
    (0x18e0, 'g_realMode', 'int16_t', None, 'real mode; set, never read'),
    (0x18e2, 'g_screenHeight', 'int16_t', None, 'screen height; set, never read'),
    (0x18ec, 'g_exeName', 'char', 0, 'name of g_1760; written by splitpath, never read'),
    (0x18fb, 'g_exeDrive', 'char', 0, 'drive of g_1760; written by splitpath, never read'),
    (0x1900, 'g_iniPath', 'char', 0x80, 'the INI file path'),
    (0x1988, 'g_1988', 'int16_t', None, 'only cleared at startup'),
    (0x198e, 'g_accel', 'HACCEL', None, 'the accelerators (MainAcc)'),
    (0x1990, 'g_gsfImage', 'uint8_t', 0xf16, 'the MICRO1.GSF image (saved games)'),
    (0x28a6, 'g_waveMixIniPath', 'char', 0xfa, 'path of WAVEMIX.INI'),
    (0x29a6, 'g_invulnFrames', 'int16_t', None, 'frames left of invulnerability (-1 none); set by power-up 5 and after a hit'),
    (0x29a8, 'g_demoCountdown', 'int16_t', None, 'demo countdown (624 at start, 10 when the music ends); only decremented'),
    (0x29b0, 'g_numColours', 'int16_t', None, 'display colours (1 << max(planes, bitspixel))'),
    (0x29b2, 'g_wap', 'WAP *', None, 'the WAP context'),
    (0x29b6, 'g_player', 'WAPSPRITE *', None, 'the player sprite'),
    (0x29ba, 'g_jumpLength', 'int16_t', None, 'jump length (7, 0x1C with power-up 2, 0x26 by cheat 2)'),
    (0x29bc, 'g_saveSlot', 'int16_t', None, 'slot picked in the save/restore dialogs (1 to 10, 0 none)'),
    (0x29be, 'g_29be', 'int16_t', None, 'only cleared at startup'),
    (0x29c0, 'g_musicFile', 'char', 0, 'the current music file'),
    (0x2ac0, 'g_win310', 'int16_t', None, 'Windows 3.10 or later; set, never read'),
    (0x2ac6, 'g_waveRes', 'HGLOBAL', 24, 'WAVE resource handles (non-WaveMix sounds)'),
    (0x2b7a, 'g_screenWidth', 'int16_t', None, 'screen width; set, never read'),
    (0x2b7c, 'g_instance', 'HINSTANCE', None, 'the instance'),
    (0x2b7e, 'g_2b7e', 'int16_t', None, 'only cleared at startup'),
    (0x2b8c, 'g_titlePage', 'int16_t', None, 'title page showing, 1 or 2'),
    (0x2b90, 'g_charWidth', 'int16_t', None, 'average character width; set, never read'),
    (0x2b92, 'g_endingSprite', 'WAPSPRITE *', None, 'the ending sprite (2:690C)'),
    (0x2b96, 'g_moveY', 'int16_t', None, 'scratch y for moving the player'),
    (0x2b98, 'g_moveX', 'int16_t', None, 'scratch x for moving the player'),
    (0x2b9a, 'g_textHeight', 'int16_t', None, 'system font height + descent (sizes the window)'),
    (0x2b9c, 'g_bitsPixel', 'int16_t', None, 'GetDeviceCaps BITSPIXEL'),
    (0x2ba8, 'g_extraWaves', 'LPMIXWAVE', 256, 'WAV files opened by 2:8476'),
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
    for i, (a, name, t, n, c) in enumerate(GLOBALS):
        nxt = GLOBALS[i + 1][0] if i + 1 < len(GLOBALS) else END
        es = size_of(t)
        if n == 0:
            n = (nxt - a) // es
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
