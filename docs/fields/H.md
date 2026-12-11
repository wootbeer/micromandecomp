Group H: 2:3698 to 2:5644 (`src/game/H_wndproc.c`)
=================================================

> These are the conversion's working notes, written while everything still had offset names
> (`sub_1_9dea`, `g_29a6`, `f1c`...), and before the source files were renamed. [docs/NAMES.md](../NAMES.md)
> gives the real name of each. Where a note and the comments in `src/wap/wap.h` or `src/game/data.h`
> disagree, the comments are the later, checked reading.

(a) Functions
-------------

| Address | Name | Prototype | What |
|---|---|---|---|
| 2:3698 | `MainWndProc` (exported MAINWNDPROC, ordinal 1) | `LRESULT MainWndProc(HWND, UINT, WPARAM, LPARAM)` | The main window procedure. WM_CREATE: sound and music init, first-run/nag dialogs, srand, WAP init and loading, registers the 27 sprite behaviours, timer set-up, title start. WM_TIMER: the game clock (title pages, demo, one frame of play). WM_COMMAND: menu, accelerators and internal commands. WM_CLOSE: shutdown and the INI writes. Esc minimises (boss key). |
| 2:5294 | `DlgAbout` (DLGABOUT, ordinal 2) | `BOOL DlgAbout(HWND, UINT, WPARAM, LPARAM)` | OK/Cancel-only dialogs: NEWFEATURES, REGISTRATION, ABOUTMUSIC, ABOUTWAP, ABOUTMICROMAN, ABOUTPROGRAMMER, SOURCECODE, GAMEEND, STORY |
| 2:52C4 | `DlgAboutMonolith` (DLGABOUTMONOLITH, ordinal 7) | same | Easter egg: one of five lines by `ms_rand() % 10`, plays MICRO1.M04 through MCI alias `midi`; on close (OK, Cancel or a click) sends IDM_MUSIC twice to restart the game music |
| 2:53EC | `DlgQuickRef` (DLGQUICKREF, ordinal 3) | same | identical code to DlgAbout |
| 2:541C | `DlgSetAniSpeed` (DLGSETANISPEED, ordinal 4) | same | Timer rate 25/35/45/55/65/75/85 ms; OK restarts the timer, Default sets 55 ms |

All WAP/game calls are cdecl (caller pops); the dialog procs and MainWndProc are pascal (`retf 0xa`).
Every WM_COMMAND path ends in DefWindowProc (the original jumps to it after each command); the other
handled messages return 0 except WM_QUERYOPEN, WM_KEYDOWN (non-Esc), WM_SYSCOMMAND and unhandled ones,
which return DefWindowProc's result.

Exported names for other groups: 1:BBA0 is GAME_DLGLOADSELECT (ordinal 5), 1:BAC0 is
GAME_DLGSAVESELECT (ordinal 6).

(b) Fields
----------

| Field | C type | Meaning |
|---|---|---|
| `WAP.f4bba` | `int16_t` | current room number (0 at start-up, title and demo; passed to sub_1_8bfc on WM_PAINT to redraw the room). WAP_InitRooms sets it 0xFFFF |
| `WAPSPRITE.fa2` | far code pointer, `SPRITEPROC` | the sprite's behaviour callback (End sets the player's to sub_2_7572, game over). The original stores offset at A2, segment at A4 |
| `WAPSPRITE.f1c` | `uint16_t` | flags; cheat 5 ORs in 0x10 (a byte OR on the low byte) |
| `WAPSPRITE.f1e` | `uint16_t` | flags; cheat 5 ORs in 0x80 (byte OR on the low byte) |
| `WAPSPRITE.f50` | `int16_t` | cheat 6 sets 10 (lives? energy?) on the player |
| `WAPSPRITE.f2a` | `int16_t` | set to 10 on the sprite g_2b92 when the music ends (a countdown) |

(c) Globals
-----------

Initial values from segment 3; others are 0.

| Global | Type | Init | Meaning |
|---|---|---|---|
| g_3e | int16 | 1 | Music on (INI [Sound] Music) |
| g_280 | int16 | 0 | quitting (set by WM_CLOSE, WM_DESTROY, Exit) |
| g_282 | int16 | 0 | busy: inside a tick or a paint; the timer does nothing while set |
| g_284 | int16 | 0 | paused (Pause, and while a confirm box is up) |
| g_286 | int16 | 0 | a menu is open (WM_MENUSELECT) |
| g_288 | int16 | 0 | a dialog is open / minimised: the timer does nothing |
| g_28a | int16 | 0 | Skip Frames ([Speed] SkipFrames) |
| g_28c | int16 | 0 | skip-frames toggle, flips every tick |
| g_28e | int16 | 1 | Fancy Wipes ([Display] FancyWipes); passed as 99 (wipe) or 0 to sub_1_0a48 |
| g_290 | int16 | 0 | cheat mode (keys 1 to 6); 0 in the shareware, nothing here sets it |
| g_292 | int16 | 1 | Remap palette ([Display] RemapPal) |
| g_294 | int16 | 1 | Energy Bar ([Display] EnergyBar) |
| g_298 | int16 | 1 | a sound device exists (Sounds and Mix Effects do nothing without it) |
| g_29a | int16 | 2 | title-music counter: the title music plays when it is 2 (every third title), then 0 |
| g_29e | int16 | 0 | the window is inactive (WM_ACTIVATE) |
| g_2a0 | int16 | 0 | the MICRO1.DLL timer is running |
| g_2a2 | int16 | 0 | the SetTimer timer is running |
| g_2a6 | uint16 | 55 | timer rate in ms ([Speed] Timer); compared unsigned |
| g_2a8 | int16 | 0 | MICRO1.DLL's timer usable (exists and its minimum <= 25 ms); else Set Speed is greyed |
| g_2ae | int16 | 0 | About Music / About Programmer count: past 6 the Monolith egg shows instead; reset after 21 Monolith shows |
| g_2b2 | int16 | 0 | set from g_2b4 by IDM_DBG_FASTEST |
| g_2b4 | int16 | 250 | |
| g_2b6 | int16 | 0 | NumRuns ([Use] NumRuns), +1 per run |
| g_2b8 | int16 | 0 | NewNumRuns ([Use]): <= 0 shows New Features and the speed dialog; > 40 shows Registration at start |
| g_2c2, g_2c4, g_2c6, g_2c8 | uint16 | 0 | Left, Right, Up, Down: GetAsyncKeyState & 0xFFFE |
| g_2ca | uint16 | 0 | Space (jump): GetAsyncKeyState & 0x8000, 0 while latched |
| g_2cc | uint16 | 0 | Insert (fire): GetAsyncKeyState, 0 while latched |
| g_2ce | uint16 | 0 | 'Z' (fire): GetAsyncKeyState, 0 while latched |
| g_2d0, g_2d2, g_2d4 | int16 | 0 | latches for Space, Insert, Z: set elsewhere (by the player code), cleared here when the key is up |
| g_2d6 | int16 | 0 | cleared on pause/refresh/menu changes |
| g_2d8 | int16 | 1 | debug frame delay (802 to 805), 0 to 500 |
| g_2da | int16 | 1 | set by IDM_DBG_FASTEST |
| g_2de | int16 | 0 | the demo is over (>= 1 ends it); cleared at restart and demo start |
| g_2e0 | int16 | 0 | a game is being played |
| g_2e2 | int16 | 0 | with g_2b92: music end pokes that sprite |
| g_2e4 | int16 | 0 | the demo is running |
| g_2e6 | int16 | 0 | the title pages are showing |
| g_2e8 | int16 | 1 | no game (title/demo): End, Pause, Restart, cheats do nothing |
| g_2ea | int16 | 0 | power-up type (cheats set 1 to 5) |
| g_2ec | int16 | 0 | power-up time (cheats set 950) |
| g_302 | int16 | 0 | (with g_29b0 == 256) palette device remapping possible; set elsewhere |
| g_304 | int16 | 0 | About Programmer count (from the 2nd, plays sound 17 first) |
| g_306 | int16 | 0 | About Music count (from the 2nd, plays sound 23 first) |
| g_d4c | int16 | 1 | Sounds on ([Sound] SoundOn) |
| g_d4e | int16 | 1 | Use WaveMix ([Sound] UseWaveMix) |
| g_13c6 | HWND | | the main window |
| g_13c8 | int16 | | title countdown in ticks (longer at faster timer rates) |
| g_13cc | char[] | | sprintf buffer for the INI writes |
| g_165a | HDC | | the window's DC (GetDC at create; BeginPaint's DC is stored too, as the original does) |
| g_16dc | uint16 | | SetTimer's id |
| g_186a | int16 | | title stage: -1 restart the title, 1 to 3 pages, past 3 the demo |
| g_186c | RECT | | the view in the window: {15, 15, 526, 334}, passed by value to WAP_InitPages |
| g_1900 | char[] | | the INI file's path (micro1.ini, set elsewhere) |
| g_198e | HACCEL | | the accelerators (MainAcc) |
| g_29a6 | int16 | | invulnerability frames left; cheat 5 sets it from g_2ec |
| g_29a8 | int16 | | demo countdown (624 at start; 10 when the music ends) |
| g_29b0 | int16 | | display colours (256 enables the palette paths); set elsewhere |
| g_29b2 | `WAP *` | | the WAP context |
| g_29b6 | `WAPSPRITE *` | | the player sprite (set on Restore; on New it is set elsewhere, likely by sub_2_6bc4) |
| g_29ba | int16 | | jump length in frames: 7 at title start, 0x26 by cheat 2 |
| g_2b7c | HINSTANCE | | the instance |
| g_2b8c | int16 | | which page shows on the title, 1 or 2 |
| g_2b92 | `WAPSPRITE *` | | a sprite poked when the music ends (g_2e2) |

INI sections, from the strings: [Speed] SkipFrames and Timer, [Sound] SoundOn, Music, UseWaveMix,
[Display] FancyWipes, EnergyBar, RemapPal, [Use] NumRuns and NewNumRuns. (docs/NOTES.md has
"[Animation]" and "[Timer] Speed": that is wrong, the section is "Speed".)

Menu and command ids (defined at the top of the C file, under `#ifndef IDM_NEW`; move them to game.h):
105 ABOUTMUSIC, 106 MIXEFFECTS, 304 QUICKREF (F1), 417 END (^E), 505 NEW (^N), 510 EXIT (^X),
512 ABOUTWAP, 802 to 805 DBG_SLOWER/FASTER/NORMAL/FASTEST (not in the shareware menu; frame delay
g_2d8), 806 PAUSE (^P), 810 SKIPFRAMES (^K), 823 SOUNDS (^S), 827 RESTART (^R), 829 REFRESH (^F),
830 FANCYWIPES (^W), 831 ABOUTMICROMAN, 832 ABOUTPROGRAMMER, 833/837/834/835/836/846 CHEAT1 to 6
(keys 1, 2, 3, 4, 5, 6), 838 GAMESTARTED and 839 GAMESTOPPED (internal), 840 ENERGYBAR (^B),
841 ENGINE, 842 REGISTER, 843 NOTHING, 844 GAMEEND (internal, the end), 845 STORY, 942 MUSIC (^M),
943 SETSPEED (^A), 1311 SAVEPICKUP (internal), 1312 RESTORE (^L), 1313 SAVE, 1314 NEWFEATURES,
1490 MONOLITH (internal).
Dialog controls: SETANISPEED 805 Fastest (25 ms), 803 Faster (35), 1300 Fast (45), 1304 Medium
(55), 1301 Slow (65), 802 Slower (75), 1305 Slowest (85), 1306 Default; ABOUTMONOLITH 401 the text.

(d) Calls outside the range (assumed prototypes)
------------------------------------------------

`SPRITEPROC` is assumed `int (*)(WAPSPRITE *)` (sub_2_6bc4 is called directly with the player).

| Address | Assumed prototype | Guess |
|---|---|---|
| 2:A602 | `WAP *WAP_Init(HWND, int)` | |
| 1:3D26 | `BOOL WAP_InitImages(WAP *, int)` | |
| 1:0000 | `BOOL WAP_InitPages(WAP *, RECT, HDC, int)` | RECT by value (two dwords) |
| 1:11C8 | `BOOL WAP_InitPats(WAP *, int)` | |
| 1:82C4 | `BOOL WAP_InitRooms(WAP *, int)` | |
| 1:416E | `BOOL WAP_InitSprites(WAP *, int, int, int, int, int, int, int, int)` | called (3, 1, 6, 15, 6, 5, 2, 0): seven class sizes then 0 |
| 1:AD2A | `BOOL WAP_InitPal(WAP *, int)` | |
| 1:ADBC | `void sub_1_adbc(WAP *, const char *)` | load the palette from micro1.img |
| 1:0780 | `BOOL WAP_LoadPage(WAP *, const char *, int page)` | |
| 1:4108 | `BOOL WAP_LoadImage(WAP *, const char *)` | |
| 1:8314 | `BOOL WAP_LoadRooms(WAP *, const char *)` | |
| 1:0A48 | `void sub_1_0a48(WAP *, int page, int wipe)` | show a page; wipe 99 = fancy wipe |
| 1:0346 | `void sub_1_0346(WAP *, int page)` | show a page, plain |
| 1:B1D4, 1:B3CC, 1:B6A4, 1:AF8E, 1:AEB0, 1:AF24 | `void (WAP *)` | palette: remap, ..., realize (AEB0), free (AF24) |
| 1:86D6 | `void sub_1_86d6(WAP *, SPRITEPROC, int kind)` | register a sprite kind's behaviour |
| 1:432E | `WAPSPRITE *sub_1_432e(WAP *, SPRITEPROC, int, int)` | WAP_AddSprite (proc, 4 or 1, class 1/3/7?) |
| 1:4522 | `void sub_1_4522(WAP *, int)` | remove sprites of a class (99 = all?, 7) |
| 1:8BFC | `void sub_1_8bfc(WAP *, int room)` | go to/draw a room (1 new game, 75 the demo) |
| 1:89E2 | `void sub_1_89e2(WAP *)` | |
| 1:11A6 | `void sub_1_11a6(WAP *, int)` | (wipe 99) |
| 1:B52E | `void sub_1_b52e(WAP *, int page)` | |
| 1:48FE, 1:12B4, 1:4968, 1:0602, 1:75AE | `void (WAP *)` | one frame: move, ..., draw sprites, show, rooms |
| 2:A77A | `void sub_2_a77a(WAP *)` | WAP_Done (free everything) |
| 2:80DE | `void sub_2_80de(HINSTANCE, HWND)` | sound init |
| 1:BD72 | `void sub_1_bd72(HINSTANCE, HWND)` | music init |
| 1:B980 | `BOOL sub_1_b980(const char *)` | read the saved-games file |
| 1:B91E | `void sub_1_b91e(const char *)` | create it |
| 1:B9D2 | `void sub_1_b9d2(const char *)` | write it |
| 1:BA16 | `int sub_1_ba16(HWND, HINSTANCE)` | save-slot dialog, slot or <= 0 |
| 1:BA58 | `int sub_1_ba58(HWND, HINSTANCE)` | restore-slot dialog |
| 1:BC38 | `BOOL sub_1_bc38(int slot)` | store the game into the slot |
| 1:BC9E | `void sub_1_bc9e(int slot)` | restore the game from the slot |
| 2:871C | `void sub_2_871c(BOOL)` | WaveMixActivate |
| 2:8700 | `void sub_2_8700(void)` | WaveMixPump |
| 2:82F0 | `void sub_2_82f0(void)` | sound shutdown |
| 2:8426 | `void sub_2_8426(void)` | |
| 2:852A | `void sub_2_852a(int)` | play sound effect n |
| 2:8658 | `void sub_2_8658(int)` | play sound effect n (sndPlaySound) |
| 2:8476 | `void sub_2_8476(const char *)` | play a WAV file (micro1.wav) |
| 2:8772 | `void sub_2_8772(BOOL)` | switch WaveMix on/off (updates g_d4e) |
| 1:BDBE | `void sub_1_bdbe(const char *)` | play a MIDI file |
| 1:BE46 | `void sub_1_be46(void)` | stop/close the music |
| 1:BE64 | `void sub_1_be64(void)` | play it again from the start |
| 1:BEE0, 1:BF0A | `void (void)` | pause / resume the music |
| 1:BDA0 | `void sub_1_bda0(void)` | MCI close all |
| sprite behaviours | `int sub_2_xxxx(WAPSPRITE *)` | kinds 1 to 27: 2:0000, 2FB0, 5A34, 3052, 30F0, 6666, 0B0C, 0D26, 10D8, 1352, 15D4, 1954, 5E6A, 5FEE, 5BAA, 5CE0, 1C50, 1E2C, 1F0E, 2126, 2240, 24E2, 62E4, 276E, 6394, 2B2E, 65B4; also 2:7572 (game over), 2:6BC4 (player), 2:5F54, 2:7722, 2:2D7A, 2:6866 (the demo) |

(e) Doubtful, and changes needed elsewhere
------------------------------------------

- **win16.h's `TIMER_INIT` is wrong**: the game calls it pascal as `TIMER_INIT(ms, 3, hwnd)` (pushes
  rate, 3, then the HWND). It must be `BOOL TIMER_INIT(UINT ms, UINT ?, HWND w)`; the C is written
  that way. Check the meaning of the 3 in MICRO1.DLL.
- WM_QUERYOPEN (0x13) is not in win16.h; the C defines it when missing.
- The callback type of sprite behaviours (`SPRITEPROC`) is assumed; check against group G/I.
- The `FARPROC` casts of the dialog procedures (`(FARPROC)DlgAbout`) convert a function pointer to
  `void *`: fine on every target, but not strict ISO C.
- Kept quirks: WM_PAINT stores the (already ended) paint DC in g_165a and leaves g_282 set when
  quitting; WM_CLOSE releases g_165a, which may be that paint DC; the Monolith dialog opens MCI alias
  `midi` and never closes it; New Game does not store the player sprite pointer (Restore does).
- 802 to 805 appear in neither the shareware menu nor the accelerators: debug commands kept as is.
