How MicroMan is put together
============================

What is known about the original, from the binaries. Offsets are `segment:offset` in MICRO1.EXE.

The files
---------

| File | What it is |
|---|---|
| MICRO1.EXE | The game, a 16-bit Windows 3.1 NE executable, plus its resources |
| MICRO1.DLL | `GTIMER`, a small timer DLL (exports TIMER_EXIST/INIT/DONE/GETMIN/GETMAX/PROCESS) |
| WAVEMIX.DLL | Microsoft's WaveMix 1.x (Angel Diaz, 1993), a stock DLL for mixing WAVs |
| MICRO1.IMG | Every sprite and tile image: a 256-colour palette (RGBQUAD) then an offset table |
| MICRO1.RMP | The rooms (maps) |
| MICRO1.PG1, .PG2 | 512x320 8-bit RLE8 BMPs: the backdrop pages |
| MICRO1.M01 to .M04 | Standard MIDI files: the music (title, game, ending, "Monolith" dialog) |
| MICRO1.WAV | 8-bit mono 11025 Hz: the start-up sound |
| MICRO1.GSF | The saved games, ten slots ("(empty)") |
| MICRO1.INI | Settings, written by the game |

MICRO1.EXE
----------

Linked by Microsoft LINK 5.60, which came with Visual C++ 1.5 (C compiler 8.00c). No debug
information. Three segments:

| Segment | Size | What |
|---|---|---|
| 1 (code) | 0xBF38 | The WAP engine ("Windows Animation Package", also by Brian Goble) |
| 2 (code) | 0xA96F | The game (0000-8A04), the Microsoft C run-time (8A04-A220), more WAP (A220-end) |
| 3 (data) | 0x2FB0 | DGROUP: globals, strings, stack 10 KB, local heap 8 KB |

WinMain is at 2:31A0, the main window procedure (MAINWNDPROC, exported) at 2:3698, the start-up code
(`__astart`) at 2:895A.

Every WAP call takes a far pointer to the WAP context (the global at DS:29B2) first. The game's
start-up (2:3800 on) calls, in order, with the error message it shows when one fails:

| Address | Call |
|---|---|
| 2:A602 | WAP_Init |
| 1:3D26 | WAP_InitImages |
| 1:0000 | WAP_InitPages |
| 1:11C8 | WAP_InitPats |
| 1:82C4 | WAP_InitRooms |
| 1:416E | WAP_InitSprites |
| 1:AD2A | WAP_InitPal |
| 1:0780 | WAP_LoadPage (micro1.pg1, then micro1.pg2) |
| 1:4108 | WAP_LoadImage (micro1.img) |
| 1:8314 | WAP_LoadRooms (micro1.rmp) |

Windows functions used
----------------------

Small: drawing is all `SetDIBitsToDevice` of 8-bit DIBs with a palette (`CreatePalette`,
`RealizePalette`); input is `GetAsyncKeyState`; timing is the GTIMER DLL or `SetTimer`; sound effects
are WAVE resources (GAME01WAV to GAME23WAV) through WaveMix or `sndPlaySound`; music is MIDI through
MCI (`mciSendString("open %s type sequencer alias CurMusic")`); settings through
`Get/WritePrivateProfileString`; files through `_lopen`/`_lread`; huge pointers (`__AHINCR`) into
`GlobalAlloc` memory for the images. `decomp/tools/win16_ordinals.txt` has the whole list.

Resources
---------

`mmtool.py res` writes them out. The menu (command ids in brackets):

- Game: New (505), End (417), Restart (827), Pause (806), Save (1313), Restore (1312), Exit (510)
- Animation: Skip Frames (810), Set Speed (943)
- Sound: Sounds (823), Music (942), Mix Effects (106)
- Display: Fancy Wipes (830), Energy Bar (840), Refresh (829)
- Help: Quick Reference (304), New Features (1314), The Story (845), Registering (842),
  Engine Availability (841), About WAP (512), About Music (105), About MicroMan (831),
  About Programmer (832)

Dialogs: ABOUTMICROMAN, ABOUTWAP, ABOUTPROGRAMMER, QUICKREF, REGISTRATION, GAMEEND, SOURCECODE,
STORY, SAVEGAME, RESTOREGAME, SETANISPEED, NEWFEATURES, ABOUTMUSIC, ABOUTMONOLITH.

Settings (MICRO1.INI)
---------------------

| Section | Key | Default | What |
|---|---|---|---|
| Speed | SkipFrames | 0 | draw every other frame |
| Speed | Timer | 45 (Fast) | ms per tick: 25 Fastest, 35, 45, 55 Medium, 65, 75, 85 Slowest |
| Sound | SoundOn | 1 | sound effects |
| Sound | Music | 1 | MIDI music |
| Sound | UseWaveMix | 1 | mix effects (WaveMix) instead of one at a time |
| Display | FancyWipes | 1 | wipes between pages |
| Display | RemapPal | 1 | remap the images to the palette |
| Display | EnergyBar | 1 | the energy bar |
| Use | NumRuns | 0 | runs, +1 each time |
| Use | NewNumRuns | 0 | 0: shows New Features and the speed dialog; past 40 the registration reminder |

The port keeps the file as `micro1.ini` next to the saves, and its own settings in `microman.ini`
(`[Port]` section: Fullscreen, Scale, Smooth, Volume, MusicVolume, EffectsVolume, SoundFont), which
the Port Settings panel (F9) changes.
