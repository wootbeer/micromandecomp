Group G: 2:0000 to 2:3698 (`src/game/G_game.c`)
=================================================

> These are the conversion's working notes, written while everything still had offset names
> (`sub_1_9dea`, `g_29a6`, `f1c`...), and before the source files were renamed. [docs/NAMES.md](../NAMES.md)
> gives the real name of each. Where a note and the comments in `src/wap/wap.h` or `src/game/data.h`
> disagree, the comments are the later, checked reading.

The first 31 functions are sprite behaviours (`WAPSPRITE.fa2`), each `int proc(WAPSPRITE *spr)`
returning 1, cdecl. They are found by their offsets in `push 0x...` before calls to 1:432E
(WAP_AddSprite) and in the stores to `fa2`/`faa`/`fb2`. A behaviour sees `f70 == 1` on its first
call (AddSprite sets it) and sets itself up. Then come WinMain (pascal, `retf 0xa`), an unused
RegisterClass helper and InitInstance (cdecl).

(a) Functions
-------------

| Address | Proposed name | Prototype | What |
|---|---|---|---|
| 2:0000 | `Walker8` | `int sub_2_0000(WAPSPRITE *spr)` | walks between f22 and f24 (frames 1-8, 75% chance of skipping 5-8); 50 x 32, two hit boxes (fc2..fd0) |
| 2:0122 | `ShotStraight` | `int sub_2_0122(WAPSPRITE *spr)` | enemy shot, image 0x15 frame 4: 8 px/frame in f56 (4/6) or 7+7 diagonals (7 9 1 3); removed 10 px off screen |
| 2:0230 | `ShotArc` | `int sub_2_0230(WAPSPRITE *spr)` | a shot thrown up (f2a frames, 5-20 random), over the top with table g_1a2, then falling |
| 2:0336 | `ShotBobbing` | `int sub_2_0336(WAPSPRITE *spr)` | level shot that bobs in y by table g_17e |
| 2:03dc | `ShotVector` | `int sub_2_03dc(WAPSPRITE *spr)` | shot moving by (f58, f5a) each frame |
| 2:043e | `OnTouchPause` | `int sub_2_043e(WAPSPRITE *spr)` | default touched-proc (`faa`): f6a 1 -> 2: puff at (f52, f54), pause; next time back to `fa6` |
| 2:04bc | `OnTouchPuff` | `int sub_2_04bc(WAPSPRITE *spr)` | touched-proc: puff at (f52, f54), `fa2 = fa6` and runs it at once |
| 2:0540 | `PuffSound` | `int sub_2_0540(WAPSPRITE *spr)` | puff, image 0x1A, sound 0x16, frames from g_1b4 |
| 2:05aa | `Puff` | `int sub_2_05aa(WAPSPRITE *spr)` | short puff, four frames, no sound |
| 2:0608 | `OnShotFall` | `int sub_2_0608(WAPSPRITE *spr)` | default shot-proc (`fb2`): sound 3, f1c bit 4, f20 bit 14, puffs 50 frames, falls by g_1f0, removed |
| 2:0740 | `OnShotBoss` | `int sub_2_0740(WAPSPRITE *spr)` | shot-proc for big ones: 55 frames of puffs, falls, flashes via sub_1_9dea(…, 15, …), more puffs at the right |
| 2:0990 | `OnShotReturn` | `int sub_2_0990(WAPSPRITE *spr)` | shot-proc: two puffs, falls, then comes back from the left at the height it was hit (f0a) |
| 2:0b0c | `FloorGunner` | `int sub_2_0b0c(WAPSPRITE *spr)` | rises out of the floor for f2a frames, fires f2c (2-4) sub_2_0122 shots, sinks back |
| 2:0d26 | `Opener3` | `int sub_2_0d26(WAPSPRITE *spr)` | opens (frames 1-5), up to three sub_2_03dc shots aimed at the player's height, closes |
| 2:10d8 | `PatrolShooter` | `int sub_2_10d8(WAPSPRITE *spr)` | walks f26..f28; when level with the player turns, closes in, fires sub_2_0336 |
| 2:1352 | `PatrolShooter2` | `int sub_2_1352(WAPSPRITE *spr)` | as 2:10d8 with speed f08, wanders near the player at random |
| 2:15d4 | `Flyer` | `int sub_2_15d4(WAPSPRITE *spr)` | flies across from a random side at 6 px/frame |
| 2:16d0 | `HomingMissile` | `int sub_2_16d0(WAPSPRITE *spr)` | image 0x21: steers to `f9a` for f36 frames (turn delay f38), then straight; puff on arrival |
| 2:1954 | `JumpBoss` | `int sub_2_1954(WAPSPRITE *spr)` | jumps between heights f22/f24 (tables g_154/g_12a), walks f26..f28, fires homing missiles |
| 2:1c50 | `Thrower` | `int sub_2_1c50(WAPSPRITE *spr)` | stands, steps or ducks, throws sub_2_0230 arcs |
| 2:1e2c | `Walker3` | `int sub_2_1e2c(WAPSPRITE *spr)` | walks f22..f24 at 3 px/frame |
| 2:1f0e | `Opener4Way` | `int sub_2_1f0e(WAPSPRITE *spr)` | hidden (f1e bit 5) 50-150 frames, opens frames 1-8, four diagonal sub_2_0122 shots, closes |
| 2:2126 | `Magnet` | `int sub_2_2126(WAPSPRITE *spr)` | while |dy| < 25 drags the player's x towards it by 0-3 px/frame (more when nearer); 200-300 frames on, then rests |
| 2:2240 | `FlyInMissiles` | `int sub_2_2240(WAPSPRITE *spr)` | flies in along f56 to coordinate f22, waits f2a (35), two homing missiles, waits f2c (35), flies off along f5c |
| 2:24e2 | `Stretcher` | `int sub_2_24e2(WAPSPRITE *spr)` | ceiling (or floor, f1e bit 1) thing that stretches out by g_256/g_22c, fires two diagonal shots, draws back; clip rect fba..fc0 |
| 2:276e | `Drifter` | `int sub_2_276e(WAPSPRITE *spr)` | drifts to a random point (0x80-0x180, 0x40-0xC8), opens, one sub_2_03dc shot aimed at the player, closes |
| 2:2b2e | `PatrolMissiles` | `int sub_2_2b2e(WAPSPRITE *spr)` | patrols f26+16..f28-16 at speed 1-2, pauses 10 frames per turn, two homing missiles every 50-80 frames |
| 2:2d7a | `Vehicle` | `int sub_2_2d7a(WAPSPRITE *spr)` | crosses the screen; image cycles 0x17/0x18/0x19 (g_2dc) with its own y, gun offset, speed; may fire a homing missile mid-screen; restarts and counts g_2de per pass |
| 2:2fb0 | `MirrorXY` | `int sub_2_2fb0(WAPSPRITE *spr)` | copy of the player's image/frame at (0x1FE - x, 0x13E - y), flipped both ways |
| 2:3052 | `MirrorX` | `int sub_2_3052(WAPSPRITE *spr)` | copy of the player at (0x1FE - x, y), flipped left-right |
| 2:30f0 | `MirrorY` | `int sub_2_30f0(WAPSPRITE *spr)` | copy of the player at (x, 0x13E - y), flipped top-bottom |
| 2:31a0 | `WinMain` (symbols.txt) | `int PASCAL WinMain(HINSTANCE, HINSTANCE, LPSTR, int)` | one instance (else FindWindow + SetActiveWindow), RegisterClass, InitInstance, title music micro1.m01, sounds micro1.wav, message loop with TranslateAccelerator(g_13c6, g_198e) |
| 2:32ac | `InitApplication` | `BOOL sub_2_32ac(HINSTANCE)` | registers the same window class; never called (WinMain does it inline) |
| 2:330a | `InitInstance` | `BOOL sub_2_330a(HINSTANCE, int nCmdShow)` | builds the INI path from GetModuleFileName, reads 10 settings, CreateWindow 544 x (g_2b9a + 176) * 2, sets menu checks/greys, ShowWindow |

Window class (both copies): style 0x28 = CS_OWNDC | CS_DBLCLKS, MainWndProc (2:3698), icon
"MicroManIcon", IDC_ARROW, background COLOR_APPWORKSPACE + 1 (13), menu "MicroManMenu", class
"MicroManClass". Window: "MicroMan - Adventure 1", WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX
(0x00CA0000), CW_USEDEFAULT position.

Menu constants used (same names and values as H_wndproc.c, in an `#ifndef IDM_NEW` block to move to
game.h): IDM_NEW 505 (guard only), IDM_MIXEFFECTS 106, IDM_SKIPFRAMES 810, IDM_SOUNDS 823,
IDM_FANCYWIPES 830, IDM_ENERGYBAR 840, IDM_MUSIC 942, and new **IDM_828 828**: greyed by
InitInstance when there is no sound device but not in the MICROMANMENU resource (a removed item).
Also defined locally if win16.h lacks them: CS_DBLCLKS 0x0008, CS_OWNDC 0x0020,
COLOR_APPWORKSPACE 12 (please add to win16.h).

(b) Fields
----------

WAPSPRITE (all `int16_t`/`uint16_t` as listed; "u" = the code compares it unsigned):

| Off | C type | Meaning (from this range) |
|---|---|---|
| 04, 06 | int16_t | x, y (centre). View 512 x 320; shots removed beyond -10 / 0x20A / 0x14A |
| 08 | int16_t | speed (x step), or target x in 2:276e |
| 0A | int16_t | saved y (2:0990), or target y in 2:276e |
| 0C | uint16_t | image |
| 0E | uint16_t | frame (u) |
| 10, 12 | uint16_t | width, height (u, used with `shr`) |
| 16 | int16_t | delay before the proc runs again |
| 1C | uint16_t | flags: 1 remove, 0x10 not hittable (hit/being hit), 0x04 with 0x10 while hidden in floor (2:0b0c), 0x80 (2:0d26 closed) |
| 1E | uint16_t | flags: 1 drawn unclipped, 2 flipped top-bottom, 4 flipped left-right (facing right), 0x20 not drawn |
| 20 | uint16_t | flags: 0x4000 set when shot (2:0608) |
| 22, 24 | uint16_t | per-behaviour limits (u in walkers; compared signed after a cast in 2:2240); f22 also speed in 2:2d7a and current delay in 2:24e2 |
| 26, 28 | uint16_t | patrol limits left/right (u) |
| 2A | int16_t | counter (rise time, wait; 9999 = forever in 2:0230) |
| 2C | uint16_t | counter (shot count, wait) (u) |
| 2E | uint16_t | index into a movement table |
| 32 | uint16_t | counter (2:2126 active time, 2:1c50) |
| 34 | int16_t | counter |
| 36, 38 | int16_t | counters; on homing missiles f36 = frames of homing, f38 = turn delay |
| 50 | int16_t | energy (2:2b2e adds 25) |
| 52, 54 | int16_t | where a touched puff appears |
| 56 | uint16_t | direction, keypad style (2, 8, 4, 6; 7 9 1 3) |
| 58, 5A | int16_t | dx, dy per frame (2:03dc, 2:16d0) |
| 5C | uint16_t | facing (4 / 6; 2 / 8 in 2:2240) |
| 5E, 60 | int16_t | gun offset from x, y |
| 64 | uint16_t | set to 1 by shots (damage?) |
| 6A | uint16_t | touch state 1, 2 (2:043e) |
| 70 | uint16_t | state; 1 = new |
| 72, 74 | uint16_t | set 0 at set-up |
| 7C, 7E, 80, 88, 8A, 8C | uint16_t | set at set-up (5, 0, 10 / 2, 0, 8): probably two hit-box-like quads |
| 9A | WAPSPRITE * | target (the player, g_29b6) of a homing missile |
| A2, A6 | SPRITEPROC | current proc / proc to go back to |
| AA | SPRITEPROC | proc when touched (default 2:043e) |
| B2 | SPRITEPROC | proc when shot (default 2:0608) |
| BA, BC, BE, C0 | uint16_t | clip rectangle left, top, right, bottom (0, 0, 0x1FF, 0x13F) |
| C2..C8, CA..D0 | uint16_t | two rectangles (hit boxes?) set at set-up |

WAP: only passed on (`g_29b2`), no field touched.

(c) Globals
-----------

Names follow CONVERTING.md (no leading zeros: `g_2dc`, as H uses; I_objects.c writes `g_02de` etc.
for the same variables, so one of the two needs renaming).

| Global | Type | Initial | Meaning |
|---|---|---|---|
| g_29b2 | `WAP *` | 0 | the WAP context |
| g_29b6 | `WAPSPRITE *` | 0 | the player sprite |
| g_1a2 | `int16_t[8]` | -5,-3,-2,-1,1,3,5,END | arc shot y steps (2:0230) |
| g_17e | `int16_t[17]` | 4,3,2,1,0,-1,-2,-3,-4,-3,-2,-1,0,1,2,3,END | bobbing shot y steps |
| g_1b4 | `int16_t[]` | 1,1,2,1,2,1,2,3,… (indices 0-5 used) | puff frames (2:0540) |
| g_1f0 | `int16_t[29]` | -2,-3,-4,-5,-3,-1,0,2,3,4,5,6,7,8,9,10 then 10 ×12, END | fall y steps when shot |
| g_154 | `int16_t[20]` | 8,8,8,7,8,7,7,6,7,6,6,5,6,5,5,4,5,4,4,END | jump-up steps (2:1954) |
| g_12a | `int16_t[20]` | 4,4,5,4,5,5,6,5,6,6,7,6,7,7,8,7,8,8,8,END | fall steps (2:1954) |
| g_22c | `int16_t[21]` | 3,3,2,2,2,1,1, then 0 ×13, END | 2:24e2 frame delays |
| g_256 | `int16_t[21]` | 0 ×11, 1,1,1,1, 0 ×5, END | 2:24e2 y steps |
| g_2dc | `uint16_t` | 0 | next vehicle image (0x17-0x19) |
| g_2de | `uint16_t` | 0 | vehicle passes (cleared in I) |
| g_2b7c | `HINSTANCE` | 0 | the instance |
| g_290 | `int16_t` | 0 | cheat mode (cleared by WinMain) |
| g_13c6 | `HWND` | 0 | main window |
| g_198e | `HACCEL` | 0 | accelerators (loaded by MainWndProc) |
| g_1900 | `char[0x80]` | 0 | the INI file path |
| g_28a | `int16_t` | 0 | [Speed] SkipFrames |
| g_d4c | `int16_t` | 1 | [Sound] SoundOn |
| g_3e | `int16_t` | 1 | [Sound] Music |
| g_d4e | `int16_t` | 1 | [Sound] UseWaveMix |
| g_28e | `int16_t` | 1 | [Display] FancyWipes |
| g_292 | `int16_t` | 1 | [Display] RemapPal |
| g_294 | `int16_t` | 1 | [Display] EnergyBar |
| g_2a6 | `uint16_t` | 55 | [Speed] Timer ms (default 45 from the INI read), clamped 10..10000 unsigned |
| g_2b6 | `int16_t` | 0 | [Use] NumRuns |
| g_2b8 | `int16_t` | 0 | [Use] NewNumRuns |
| g_298 | `int16_t` | 1 | a sound device exists |
| g_40 | `int16_t` | 0 | a music device exists (set by sub_2_5644 or the music init?) |
| g_2b9a | `int16_t` | 0 | system font height + descent (I_objects.c); window height = (g_2b9a + 0xB0) * 2 |

INI section/key strings: "Speed"/"SkipFrames", "Sound"/"SoundOn", "Sound"/"Music",
"Sound"/"UseWaveMix", "Display"/"FancyWipes", "Display"/"RemapPal", "Display"/"EnergyBar",
"Speed"/"Timer", "Use"/"NumRuns", "Use"/"NewNumRuns".

(d) Calls outside the range (assumed prototypes)
------------------------------------------------

| Address | Prototype used | Notes |
|---|---|---|
| 1:432E | `WAPSPRITE *WAP_AddSprite(WAP *w, WAPSPRITEPROC proc, int16_t f02, int16_t cls)` | as C; always called with f02 = 1; classes 5 (enemy shots) and 6 (puffs) |
| 1:9DEA | `void sub_1_9dea(WAP *w, int16_t a, int16_t b, int16_t c)` | (g_29b2, 15, n, m): sets a room tile (WAP_SetTile): the boss's room changes after it dies |
| 1:BDBE | `void sub_1_bdbe(const char *path)` | play a MIDI file |
| 2:5644 | `int16_t sub_2_5644(void)` | first thing in InitInstance (as I_objects.c) |
| 2:59FC | `int16_t sub_2_59fc(int16_t lo, int16_t hi)` | random lo..hi |
| 2:5A18 | `int16_t sub_2_5a18(int16_t percent)` | true with that chance |
| 2:8476 | `void sub_2_8476(const char *path)` | load the sound effects |
| 2:852A | `void sub_2_852a(int16_t n)` | play sound effect n |
| 2:3698 | `LRESULT MainWndProc(HWND, UINT, WPARAM, LPARAM)` | H |
| Windows | FindWindow, SetActiveWindow, LoadIcon, LoadCursor, RegisterClass, GetMessage, TranslateAccelerator, TranslateMessage, DispatchMessage, GetModuleFileName, GetPrivateProfileInt, CreateWindow, GetMenu, CheckMenuItem, EnableMenuItem, ShowWindow | win16.h |

(e) Doubtful, and changes needed elsewhere
------------------------------------------

- **Proc type**: C.md has `typedef void (*WAPSPRITEPROC)(WAPSPRITE *)`, but every behaviour here
  returns 1 (`mov ax, 1`). G_game.c keeps `int` returns; game.h needs
  `typedef int (*WAPSPRITEPROC)(WAPSPRITE *)` (or the procs become void) or the stores to
  fa2/faa/fb2 and AddSprite calls warn.
- Capstone prints 0x98/0x99 as `cwde`/`cdq` in this 16-bit code; they are `cbw`/`cwd`, so
  `cwd; xor ax, dx; sub ax, dx` is a 16-bit abs (helper `dist16`).
- 2:330a: the loop that cuts the module name at its '.' also tests `c != 0x5D00` (bytes 3D 00 5D)
  on a sign-extended char, which is never false: a name without a '.' is read past its end. Kept.
  The SkipFrames default is AX, which is 0 on every path.
- 2:24e2: two `sub_2_59fc` results are thrown away (the compiler dropped dead stores to f16, which
  is then set to f22). The calls stay because they move the random generator.
- 2:2240: off-screen sets `f1c = 1` (assignment), where all other procs OR the bit in. Kept.
- 2:276e: an aimed shot's x speed defaults to -8 (left) when the player is within 25 px in x,
  even if the player is to the right. Kept.
- 2:2126 only sets up faa/fb2 on f70 == 1; the f70 == 0xB restart skips them (same code otherwise).
- Helpers `fire_shot`, `fire_missile_pair`, `aim_speed`, `mirror_init` are static in G_game.c for
  repeated inline code; the AddSprite call comes before the reads of the firing sprite in the
  original, after them in `fire_shot` (AddSprite does not touch the firing sprite, so the same).
- IDM 828 is greyed but no menu item has that id.
- Global names: H uses `g_298`, I uses `g_02de`; G now follows the rule (no leading zeros).
- Proposed names in (a) are guesses from behaviour; the sprite types still need matching to the
  object kinds the levels create (I's table at WM_CREATE registers 27 behaviours).
