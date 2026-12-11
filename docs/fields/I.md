# Part I: MICRO1.EXE 2:5644 to 2:8A04 (`src/game/I_objects.c`)

> These are the conversion's working notes, written while everything still had offset names
> (`sub_1_9dea`, `g_29a6`, `f1c`...), and before the source files were renamed. [docs/NAMES.md](../NAMES.md)
> gives the real name of each. Where a note and the comments in `src/wap/wap.h` or `src/game/data.h`
> disagree, the comments are the later, checked reading.

There are 50 functions. `decomp/functions.txt` lists 41. The other nine are inside its "2:5796" entry
(2:5828 to 2:597E): they are never called, and nothing refers to them.

## (a) Functions

| Address | Proposed name | Prototype | What it does |
|---|---|---|---|
| 2:5644 | GetSystemInfo | `int16_t (void)` | Clears the machine flags. Sets g_18e0 in real mode (no WF_STANDARD and no WF_ENHANCED). Reads the display's bits per pixel, planes and RASTERCAPS (and whether it is a palette device), the number of colours (`1 << min(8, max(bpp, planes))`) and the text metrics of the desktop DC. Reads the screen size and whether Windows is 3.10 or later. Splits the Windows folder and the module's path with `_splitpath`. Returns 0 on any failure. |
| 2:5796 | SetGameTimer | `int16_t (int16_t ms)` | Runs the game clock every ms milliseconds. It uses GTIMER (MICRO1.DLL) when g_02a8 is set and ms is not 55, and `SetTimer(hwnd, 1, 55)` otherwise or if TIMER_INIT fails. Stores ms in g_02a6. |
| 2:5828 | AskYesNo | `int16_t (const char *caption, const char *text)` | MessageBox with MB_YESNO and MB_ICONQUESTION. Returns 1 for IDYES. Not called. |
| 2:584E | Delay | `void (int16_t seconds)` | Busy-waits on GetTickCount. Not called. |
| 2:587E | InfoBox | `void (const char *text)` | MessageBox(NULL, text, "MicroMan", MB_ICONASTERISK). Not called. |
| 2:5894 | DebugText | `void (const char *text)` | DrawText into the rectangle (10,10)-(50,30) on the WAP's DC (w->f2f3e). Not called. |
| 2:58E0 | ErrorBox | `void (const char *text)` | MessageBox with MB_ICONHAND. Not called. |
| 2:58F8 | DebugInt | `void (const char *text, int16_t v)` | `"%s   %i"` in a message box. Not called. |
| 2:5926 | DebugLong | `void (const char *text, uint32_t v)` | `"%s   %lu"` in a message box. Not called. |
| 2:5956 | FileExists | `int16_t (const char *path)` | Opens the file with `_lopen` and closes it. Not called. |
| 2:597E | ReplaceExt | `int16_t (char *name, const char *ext)` | Cuts name at its '.' and appends ext. Not called. Has a bug, see (f). |
| 2:59FC | Random | `int16_t (int16_t lo, int16_t hi)` | `ms_rand() % (hi-lo+1) + lo` (signed). |
| 2:5A18 | Chance | `int16_t (int16_t percent)` | `ms_rand() % 100 < percent`. |
| 2:5A34 | PlatformMove | `int (WAPSPRITE *)` | Moving platform (image 0x16, frames 1 to 4). Goes f22 steps in direction f56, then turns back. Carries the sprite standing on it (f92) while that sprite has f74 bit 0x40. |
| 2:5BAA | PlatformStopping | `int (WAPSPRITE *)` | As above, but stands still while something is on it. |
| 2:5CE0 | PlatformRiding | `int (WAPSPRITE *)` | As above, but moves only while something is on it. |
| 2:5E6A | PowerUp | `int (WAPSPRITE *)` | Power-up item: spins through frames 1 to 4. Its touch procedure is 2:5EAC. |
| 2:5EAC | PowerUpTouch | `int (WAPSPRITE *)` | Gives power-up f26 (1 to 5) for g_02ec frames (950; 1900 for kind 1, 1900 for kind 4). Kind 2 sets the high jump (g_29ba = 0x1C). Kind 5 makes the player invulnerable (f1c 0x10, f1e 0x80, g_29a6). Plays sounds 5 to 9 and removes the item. |
| 2:5F54 | EnergyBar | `int (WAPSPRITE *)` | The energy bar (image 0x30 at 14,10). Its frame (1 to 11) steps toward player f50+1. It is hidden while g_0294 is 0. |
| 2:5FEE | Teleporter | `int (WAPSPRITE *)` | Teleporter: random frame 1 to 4 and random delay. Its touch procedure is 2:6066. |
| 2:6066 | TeleporterTouch | `int (WAPSPRITE *)` | Teleports the player. State 0x16: the player's clip box (fba to fc0) shrinks for 20 frames, then the player moves to (f26, f28). State 0xD: the box grows back. If f26 is 999, this is the end of the game: the player is removed and the ending sprite 2:690C is created. |
| 2:62E4 | EnergyItem | `int (WAPSPRITE *)` | Energy item: image 0x37 (6 frames) or 0x38 (9 frames). Its touch procedure is 2:633C. |
| 2:633C | EnergyTouch | `int (WAPSPRITE *)` | Energy +3 (image 0x37) or +7 (image 0x38), capped at 10. Plays sound 13. |
| 2:6394 | Springboard | `int (WAPSPRITE *)` | Pressed down in two steps by its rider (f92), then throws the rider up 22 pixels as a long jump (g_0296). Plays sound 15. Bounces using table 0A0E. |
| 2:65B4 | SaveDisk | `int (WAPSPRITE *)` | Sets up the hit box. Its touch procedure is 2:6602. |
| 2:6602 | SaveDiskTouch | `int (WAPSPRITE *)` | Moves the player by (f26, f28) and sends WM_COMMAND 1311 (probably Save Game) to the main window. Then moves the player back and removes the item. |
| 2:6666 | FlipTile | `int (WAPSPRITE *)` | Animates (tables 0A2E and 0A50), then sets the room tile under it to f26, then back to f28. It repeats after a delay: f22, or random when f22 is 0. |
| 2:67CC | TileFlicker | `int (WAPSPRITE *)` | Invisible. In 1 of 100 frames it sets a random tile (x and y 0 to 15) whose value is 1 to 3 to a random value from 1 to 4. |
| 2:6866 | Decoration | `int (WAPSPRITE *)` | Image 0x2C at (256,55). Animates with table 0AA8 at a random pace. |
| 2:690C | Ending | `int (WAPSPRITE *)` | The end sequence. Image 0x2D (frames from 0A72) is the Monolith. Images 0x2B, 0x2E and 0x2F with table 0AC0 are the closing animation. Stops the music (sub_1_be46) and plays MICRO1.M03 at count 0x276. Posts WM_COMMAND 844. When the time runs out or the jump or fire key is pressed, it resets the game globals and removes itself. |
| 2:6AB8 | PlayerInit | `int (WAPSPRITE *)` | Sets up the player sprite: tables, procedures (fa2 = fa6 = 2:6BC4, faa = 2:74BA, fb2 = 2:7572), boxes. |
| 2:6BC4 | PlayerProc | `int (WAPSPRITE *)` | The player; see the f70 states in (b). It handles the power-up time running out, death from falling more than 500 or standing more than 10000 frames, and the materialise effect (state 0x63). It reads the keys, moves into the next room at the view's edges, fires, jumps, climbs, and moves with collision (sub_1_92f2). It sets the image and boxes for the state. |
| 2:742E | Shot | `int (WAPSPRITE *)` | The player's straight shot (image 0x15, or 0x29 for the big one). |
| 2:74BA | PlayerHurt | `int (WAPSPRITE *)` | The player's touched procedure. Flashes image 5 (table 0CC8, sound 20), then gives 50 frames of invulnerability (g_29a6). |
| 2:7572 | PlayerDie | `int (WAPSPRITE *)` | The player's shot procedure, i.e. death. Sound 2. Explosions for 25 frames (state 0xC), then falls off the screen (table 0CE0, state 0xA). Then sends WM_COMMAND 839 and starts the ending sprite 2:690C. |
| 2:7722 | DemoPlayer | `int (WAPSPRITE *)` | The title-screen demo: presses random keys, then calls PlayerProc. Energy 1000; touch 2:043E, shot 2:0608. |
| 2:78F8 | HomingShot | `int (WAPSPRITE *)` | Power-up 4's shot (image 0x23, 8 directions). Steers at target f9a, picked with sub_1_4816(w, 666). Bursts (proc 2:05AA) after f36 frames or on reaching the target. |
| 2:7BF0 | PlayerFire | `int (WAPSPRITE *player)` | Fires by power-up g_02ea: 1 big shot (image 0x29, f64 = 4), 3 three-way shot, 4 homing shot, any other value one shot. Plays sound 19 and shows the firing picture for 9 frames. Returns 0 if no sprite is free. |
| 2:8056 | ShotHit | `int (WAPSPRITE *)` | A shot that hit something drops away in an arc (table 0D1C). Plays sound 21. |
| 2:80DE | SoundInit | `void (HINSTANCE, HWND)` | See (e). If there is no WAVEMIX.INI in the Windows folder, writes one with the defaults. Opens the WaveMix session and the 23 resources, and opens 8 channels. Without WaveMix, sndPlaySound is used. |
| 2:82F0 | SoundDone | `void (void)` | Stops and frees all sound. |
| 2:8426 | FreePlayedFiles | `void (void)` | Frees the WAV files opened by 2:8476. |
| 2:8476 | PlayWavFile | `void (const char *path)` | Plays a WAV file: WaveMix (WMIX_FILE, up to 256) or sndPlaySound async. |
| 2:850C | SndPlayFile | `void (const char *path)` | sndPlaySound(path, SND_ASYNC) if sound is on. |
| 2:852A | PlaySfx | `void (int16_t n)` | Plays effect n (1 to 23): through WaveMix, or as resource "GameNNWav" of type "WAVE" with sndPlaySound(SND_ASYNC or SND_MEMORY). |
| 2:8658 | PlaySfxSnd | `void (int16_t n)` | Same as the sndPlaySound path of 2:852A, without checking g_0d4c. |
| 2:8700 | SoundPump | `void (void)` | WaveMixPump. |
| 2:871C | SoundActivate | `void (int16_t)` | WaveMixActivate, used when the window is activated or deactivated. |
| 2:8740 | SoundStop | `void (void)` | Flushes channel 0, or calls sndPlaySound(NULL). |
| 2:8772 | SetMixEffects | `void (int16_t)` | Switches between WaveMix and sndPlaySound (g_0d4e). Tears the sound down and restarts it with SoundInit. |

## (b) WAPSPRITE fields touched

All are `int16_t` unless marked otherwise.

| Off | Type | Meaning |
|---|---|---|
| 00 | int16 | id; -1 is a free slot (2:78F8 checks its target) |
| 04, 06 | int16 | x, y. The view is 512 x 320. A room change happens at x >= 0x201, x <= -1, y >= 0x146 and y <= -6. |
| 0C, 0E | int16 | image, frame |
| 10, 12 | int16 | width, height |
| 16 | int16 | delay in frames before the procedure is next called |
| 1C | uint16 | flags: 1 remove, 0x10 not hurt / not hit (shots pass through), 8 touchable?, 0x40 solid to stand on (platforms), 4 dying (the homing shot drops the target). 1C and 1E are written as one dword twice: `or 0x10050` (1C, 0x50 and 1E, 1) and `and 0xFF7FFFEF` (1C, ~0x10 and 1E, ~0x80). The C writes these as two word operations. |
| 1E | uint16 | flags: 1 drawn unclipped, 2 flipped top to bottom, 4 facing left (flipped left to right), 0x20 hidden, 0x80 invulnerable (blinks?) |
| 22, 24 | int16 | per procedure: platform steps; saved image and frame (2:74BA); saved f1c (teleporter); delay (2:6666) |
| 26, 28 | int16 | parameters from the room data: power-up kind; teleport target x, y (x 999 means the end); save offset; tile values (2:6666) |
| 2A | int16 | counter |
| 2E, 30 | int16 | table indexes |
| 36, 38 | int16 | timers: f36 the firing picture (player), or lifetime (homing shot); f38 steering delay |
| 50 | int16 | energy (0 to 10) |
| 56 | int16 | direction on the keypad: 4, 6, 8, 2 |
| 58, 5A | int16 | velocity x, y (shots); tile x, y (2:6666) |
| 5C | int16 | the way the player faces: 4 or 6 |
| 5E, 60 | int16 | gun offset x, y from the player's position |
| 64 | int16 | the shot's damage (1, or 4 for the big shot; 0 once it has hit) |
| 68 | int16 | walking or climbing frame index |
| 6A | uint16 | hit state: 1 normal, 2 hurt, 3 dying |
| 6C | int16 | the previous f70 (0 forces the picture to be set again) |
| 70 | int16 | state. Player: 2 stand, 3 walk, 4 jump, 5 fall, 6 ladder, 7 duck, 0x63 materialise, 0xC exploding, 0xA falling dead. Others: 1 new, 8 or 0xB idle. |
| 72 | int16 | 0 (player) |
| 74 | uint16 | player flags: 1 up held, 0x18 down held, 0x40 standing on something (set by the engine), 0x80 firing picture |
| 76 | int16 | jump: cleared to keep rising |
| 78 | `int16_t *` | jump table, g_0C2C (5,4,3,2,1) |
| 7C, 80 | int16 | 5, 10 (jump parameters for the engine) |
| 7E | int16 | jump frame count (compared with g_29BA, the jump length) |
| 82 | int16 | fall parameter, cleared |
| 84 | `int16_t *` | fall table, g_0C38 (1 to 7) |
| 88, 8C | int16 | 2, 8 (fall parameters) |
| 8A | int16 | distance fallen (more than 500 kills) |
| 92 | `WAPSPRITE *` | sprite standing on this one (set by the engine) |
| 9A | `WAPSPRITE *` | homing target |
| A2 | `SPRITEPROC` | current behaviour procedure (NULL: frozen) |
| A6 | `SPRITEPROC` | default procedure |
| AA | `SPRITEPROC` | touched (by the player) procedure |
| B2 | `SPRITEPROC` | shot (or killed) procedure |
| BA, BC, BE, C0 | int16 | a clip rectangle (left, top, right, bottom; BA -1 means none), used for the materialise and teleport effects |
| C2 to C8 | int16 | hit box (C2, C4 left and top inset; C6, C8 right and bottom) |
| CA to D0 | int16 | second box (the player's feet or touch box) |

WAP: `f2f3e` HDC, `f4bbc` tile height, `f4bbe` tile width (divisors from pixel to tile, unsigned).

## (c) Globals

The value in brackets is the non-zero initial value in segment 3; all the others start at 0.

| Global | Type | Meaning |
|---|---|---|
| 0280, 028C, 15D2, 15D4, 1988, 29BE, 2B7E | int16 | cleared by 2:5644 (meaning set elsewhere) |
| 18E0 | int16 | real mode |
| 2AC0 | int16 | Windows 3.10 or later |
| 2B9C, 18DE, 0300 | int16 | BITSPIXEL, PLANES, RASTERCAPS |
| 0302 | int16 | palette device (RASTERCAPS & RC_PALETTE) |
| 29B0 | int16 | number of colours |
| 2B9A, 2B90 | int16 | text height + descent, average character width |
| 18E2, 2B7A | int16 | screen height, width |
| 16E0 | char[0x80] | Windows folder |
| 1760 | char[0x80] | module path |
| 15CC, 1346 | char[] | drive and folder of 16E0 |
| 18FB, 17EA, 18EC, 17E4 | char[] | drive, folder, name and extension of 1760 |
| 2B7C | HINSTANCE | the instance |
| 13C6 | HWND | the main window |
| 02A8 | int16 | GTIMER present |
| 02A0 | int16 | GTIMER running |
| 02A2 | int16 | Windows timer running |
| 16DC | UINT | its id |
| 02A6 | int16 | timer ms [55] |
| 29B2 | `WAP *` | the context |
| 29B6 | `WAPSPRITE *` | the player |
| 2B92 | `WAPSPRITE *` | the ending sprite (2B92:2B94) |
| 29A6 | int16 | invulnerability frames left (-1 none) |
| 29BA | int16 | jump length (7, or 0x1C with power-up 2) |
| 02EA | int16 | power-up in use (0 to 5) |
| 02EC | int16 | power-up frames left |
| 0294 | int16 | show the energy bar [1] |
| 0296 | int16 | long jump (spring board); 02B0 its count |
| 029A | int16 | game state? set to 2 on death [2] |
| 02C2, 02C4, 02C6, 02C8 | int16 | keys left, right, up, down |
| 02CA | int16 | jump key |
| 02CC, 02CE | int16 | fire keys |
| 02D0 | int16 | jump released (or no longer rising) |
| 02D2, 02D4 | int16 | fire key 1 or 2 used |
| 02D6 | int16 | frames standing still |
| 02DE, 02E0, 02E2, 02E4, 02E6, 02E8, 0282, 186A | int16 | game-over and title flags reset by the ending (02E8 [1]); 186A set to -1 |
| 2B98, 2B96 | int16 | scratch x, y for moving the player |
| 0C24, 0C26 | int16 | walking and climbing speed [3, 3]; 0C28 and 0C2A are also [3] but are not used here |
| 0A0E, 0A2E, 0A50, 0A72, 0AA8, 0AC0, 0C2C, 0C38, 0C48, 0C88, 0CA8, 0CC8, 0CE0, 0D1C | int16[] | frame and movement tables ended by 0xDCBA; contents below |
| 0D4C | int16 | sound effects on [1] |
| 0D4E | int16 | use WaveMix (Mix Effects) [1] |
| 0D50 | int16 | WaveMix in use |
| 0D52 | int16 | a wave device exists |
| 0D54 | int16 | WaveMix active |
| 0D56 | HWAVEMIX | session |
| 0D58 | int16 | count of 2BA8 |
| 0D5A, 0D5C | HINSTANCE, HWND | given to SoundInit |
| 12D0 | MIXPLAYPARAMS | play parameters (18 bytes) |
| 12E2 | LPMIXWAVE[24] | effects 1 to 23 |
| 1878 | `void *`[24] | locked WAVE resources |
| 2AC6 | HGLOBAL[24] | their handles |
| 2BA8 | LPMIXWAVE[256] | WAV files opened by 2:8476 |
| 28A6 | char[0xFA] | path of WAVEMIX.INI |

Tables:
- 0A0E: 3,1,3,2,1,2,3,2,2,1,1,2,2,2,3
- 0A2E: 1,1,2,2,...,7,7
- 0A50: 7,7,...,1,1
- 0A72: 1 to 8, nine 1s, 8 to 1
- 0AA8: 1 to 9, 1
- 0AC0: 170 entries; values below 0x18 are image 0x2B, 0x18 and up image 0x2E, 0x29 and up image 0x2F, and 99 is a pause
- 0C2C: 5,4,3,2,1
- 0C38: 1 to 7
- 0C48: 3 to 12
- 0C88: 2,3,4,5,6,1
- 0CA8: 1,6,5,4,3,2
- 0CC8: 1,2,3,2,3,1,2,3,2,3
- 0CE0: -2,-3,-4,-5,-3,-1,0,2,3,...,9, then 10 seventeen times
- 0D1C: 6,5,5,4,4,3,3,3,2,2,2,2,1 (×7),0,0,0

## (d) Functions called outside the range (assumed prototypes)

| Address | Assumed |
|---|---|
| 1:432E | `WAPSPRITE *WAP_AddSprite(WAP *w, SPRITEPROC proc, int16_t a, int16_t cls)`. Written WAP_AddSprite to match G_game.c. It returns NULL when the class is full. |
| 1:4816 | `WAPSPRITE *sub_1_4816(WAP *w, int16_t kind)`: find a sprite; 666 means a random enemy |
| 1:9DEA | `void sub_1_9dea(WAP *w, int16_t x, int16_t y, int16_t tile)`: set a room tile |
| 1:9D7E | `int16_t sub_1_9d7e(WAP *w, int16_t x, int16_t y)`: get a room tile |
| 1:8E04 | `int16_t sub_1_8e04(WAP *w, int16_t room)`: go to a room; non-zero if it exists |
| 1:928A, 1:92BE, 1:9256, 1:9222 | `int16_t (WAP *w)`: the room to the right, left, below and above |
| 1:8BAC, 1:89E2 | `void (WAP *w)`: set up and draw the new room |
| 1:4522 | `void (WAP *w, int16_t)`: called with 0x62 on a room change (removes sprites of some classes?) |
| 1:92F2 | `void (WAP *w, WAPSPRITE *spr, int16_t x, int16_t y)`: move with collision |
| 1:BE46 | `void (void)`: stop the music |
| 1:BDBE | `void (const char *file)`: play a MIDI file |
| 2:05AA, 2:043E, 2:0608 | sprite procedures in G_game.c (explosion; the demo's touch and shot procedures) |

## (e) Sound numbers

Resources GAME01WAV to GAME23WAV (named "GameNNWav", type "WAVE", for sndPlaySound).

| n | Used for |
|---|---|
| 2 | player dies |
| 5, 6, 7, 8, 9 | power-ups 1 to 5 |
| 10 | teleport |
| 13 | energy |
| 15 | spring board |
| 18 | jump |
| 19 | fire |
| 20 | player hurt |
| 21 | shot hits |

The other numbers are played outside this range.

## (f) Doubts and notes

- **WaveMix**: every call matches win16.h. OpenWave(mix, name, inst, WMIX_RESOURCE or WMIX_FILE); OpenChannel(mix, 8, WMIX_OPENCOUNT); Flush(mix, 0, WMIX_ALL); CloseChannel(mix, 8, WMIX_ALL); Activate; FreeWave; Play(&params); CloseSession; Pump. The params at 12D0 are wSize 0x12, iChannel 0, hWndNotify 0, dwFlags 7 (CLEARQUEUE, USELRUCHANNEL, HIGHPRIORITY) and wLoops 0.
- **GTIMER**: the game calls `TIMER_INIT(ms, 3, hwnd)`, which matches the 3-argument prototype now in win16.h. The DLL's code takes 3 words (retf 6), clamps ms to timeGetDevCaps, and calls timeBeginPeriod. The game treats a return of 0 as failure.
- `SetTimer(hwnd, 1, 55, NULL)`: the id is always 1, and g_16DC keeps the return value.
- 2:5796's entry in functions.txt really holds 9 more unreferenced functions (2:5828 to 2:597E). This should be split in functions.txt.
- 2:597E: the loop's end test compares the character with 0x5D00 (`cbw; cmp ax,0x5d00`, no relocation there), which is never equal, so a name without a '.' is scanned past its end. Kept.
- 2:5EAC sets g_02ec from f28 and then overwrites it with 950 at once. Kept.
- 2:690C sets f16 = 10 at the end of table 0AC0 and then f16 = 0 straight after, and it sets g_02E2 to 0 and then to 1. Both kept.
- 2:82F0 and 2:8772 do not clear the 2AC6 resource handles after FreeResource, and 2:852A does not either when LockResource fails. A later sound would then use a freed handle. Kept.
- The free-extra-waves loop in the else branch of 2:82F0 can never run (g_0d56 is 0 there). Kept.
- The names of the field meanings in (b) come from use. The flag bits of 1C and 1E, and 74 bit 0x40, are guesses.
- WM_COMMAND ids 1311, 844 and 839 belong to the main window's menu (Save Game? and the end and game-over handling). Check them against MainWndProc.
