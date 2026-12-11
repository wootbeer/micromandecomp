Group F: 1:92F2 to 1:BF38 (src/wap/F_sprites.c)
================================================

> These are the conversion's working notes, written while everything still had offset names
> (`sub_1_9dea`, `g_29a6`, `f1c`...), and before the source files were renamed. [docs/NAMES.md](../NAMES.md)
> gives the real name of each. Where a note and the comments in `src/wap/wap.h` or `src/game/data.h`
> disagree, the comments are the later, checked reading.

Sprite movement against the room's tiles, platforms, the palette, the remap of images and pages,
MICRO1.GSF and its dialogs, the MCI music. 38 functions, all converted, in the original order.

a. Functions
------------

| Address | Proposed name | Prototype | What it does |
|---|---|---|---|
| 1:92F2 | WAP_MoveSprite | `int16_t (WAP *w, WAPSPRITE *spr, int16_t x, int16_t y)` | Moves a sprite towards (x, y) by its state f70 (2 stand, 3 walk, 4 jump, 5 fall, 6 ladder, 7 duck): walls, floors, ceilings, ladders, platforms; writes f04/f06. Always 1 |
| 1:9886 | WAP_LadderAt | `BOOL (WAP *w, int16_t x, int16_t y, int16_t *outx)` | Ladder tile (flag 4, rect f0a) at a view pixel; *outx its centre line |
| 1:9990 | WAP_OnFloor | `BOOL (WAP *w, WAPSPRITE *spr, int16_t x, int16_t y, int16_t *outy)` | Platform (1:AB3E) or solid/ladder-top tile under the feet; *outy the standing y |
| 1:9D7E | WAP_GetTile | `uint16_t (WAP *w, int16_t tx, int16_t ty)` | Current room's map entry at tile coords (clamped) |
| 1:9DEA | WAP_SetTile | `BOOL (WAP *w, int16_t tx, int16_t ty, uint16_t value)` | Changes a map entry and adds a pattern drawing it (pattern f0c bit 0); 0 if the pattern list is full |
| 1:9EDE | WAP_DrawUnderTile | `BOOL (WAP *w, int16_t tx, int16_t ty)` | Pattern for the linked (under) room's tile at (tx, ty), pattern f0a and f0c bit 0 |
| 1:9FC6 | WAP_TileRect | `void (WAP *w, int16_t x, int16_t y, const RECT *tilerect, RECT *out)` | A tile-relative rectangle moved to the tile holding (x, y); left -1 = whole tile |
| 1:A056 | WAP_HitWallRight | `BOOL (WAP *w, WAPSPRITE *spr, int16_t x, int16_t y, int16_t *outx)` | Right side in a wall? 0 and *outx against it; else 1, *outx = x |
| 1:A1DC | WAP_HitWallLeft | same | Left side |
| 1:A35E | WAP_HitCeiling | `BOOL (WAP *w, WAPSPRITE *spr, int16_t x, int16_t y, int16_t *outy)` | Head in a ceiling? 0 and *outy under it; else 1 |
| 1:A580 | WAP_ClimbUp | same | On a ladder, moving up: *outy, or f70 = 2 (on top) / 5 (off it). Always 1 |
| 1:A8B0 | WAP_ClimbDown | same | On a ladder, moving down. Always 1 |
| 1:AB3E | WAP_OnPlatform | same | Stands on a class 0 or 2 sprite with f1c bit 6? links rider/platform |
| 1:AD2A | WAP_InitPal | `BOOL (WAP *w, int16_t arg)` | Palette device?, no palettes, LOGPALETTE header, identity remap |
| 1:ADBC | WAP_LoadPal | `BOOL (WAP *w, LPCSTR path)` | First 0x400 bytes of the file (MICRO1.IMG) are the palette; create, select, realize |
| 1:AEB0 | WAP_RealizePal | `BOOL (WAP *w)` | Select + realize the current palette again |
| 1:AF24 | WAP_RestorePal | `BOOL (WAP *w)` | Select the original palette, delete the game's |
| 1:AF8E | WAP_Remap16 | `BOOL (WAP *w)` | Remap table for 16-colour displays (nearest VGA colour) |
| 1:B1D4 | WAP_IdentityPal | `BOOL (WAP *w)` | Identity palette for 256-colour displays (static colours kept), remap = nearest index |
| 1:B3CC | WAP_RemapImages | `BOOL (WAP *w)` | All RLE8 image frames through the remap |
| 1:B52E | WAP_RemapPage | `BOOL (WAP *w, int16_t page)` | Page 1 or 2 through the remap (RLE8 or raw f37a8 bytes) |
| 1:B6A4 | WAP_RemapPages | `BOOL (WAP *w)` | Both pages |
| 1:B91E | GsfCreate | `BOOL (const char *name)` | All 10 slots "(empty)", write the file |
| 1:B980 | GsfRead | `BOOL (const char *name)` | Read the file into g_1990; 0 if missing/short |
| 1:B9D2 | GsfWrite | `BOOL (const char *name)` | Write g_1990 to the file |
| 1:BA16 | SaveGameDialog | `int16_t (HWND hwnd, HINSTANCE inst)` | Dialog "SAVEGAME"; returns the slot (1..10) or 0 |
| 1:BA58 | RestoreGameDialog | `int16_t (HWND hwnd, HINSTANCE inst)` | Dialog "RESTOREGAME"; 0 for none or an "(empty)" slot |
| 1:BAC0 | SaveGameDlgProc | `BOOL (HWND, UINT, WPARAM, LPARAM)` | Edits 0x44C..0x455 (names), buttons 0x4B0..0x4B9; IDOK uses the focused edit; the name typed is stored (max 0x7F) |
| 1:BBA0 | RestoreGameDlgProc | same | Same ids, nothing read back |
| 1:BC38 | SaveSlot | `BOOL (int16_t slot)` | Slot 1..10 in g_1990 <- room, g_29ba, g_02ea, g_02ec, g_29a6, the player sprite |
| 1:BC9E | LoadSlot | `BOOL (int16_t slot)` | The reverse; 2:6AB8 on the player, wipe 0x63 if g_028e, WAP_SetRoom, WAP_DelSprites(0x62), WAP_SpawnRoomObjects |
| 1:BD72 | MusicInit | `void (HINSTANCE inst, HWND hwnd)` | Stores both; no MIDI device: g_0040 = g_003e = 0 |
| 1:BDA0 | MusicClose | `void (void)` | "close all" |
| 1:BDBE | MusicPlay | `void (const char *file)` | Open file as CurMusic, play from 0 with notify |
| 1:BE46 | MusicClose2 | `void (void)` | Same code as 1:BDA0 (the game calls this one more) |
| 1:BE64 | MusicReplay | `void (void)` | Play CurMusic from 0 (on MM_MCINOTIFY); reopen if that fails |
| 1:BEE0 | MusicPause | `void (void)` | Nested pause count g_0042; first one stops |
| 1:BF0A | MusicResume | `void (void)` | Last resume plays on ("play CurMusic notify") |

Static helpers in the C (code the original repeats inline): `tile_at` (the clamp-and-look-up
sequence found in every collision function), `remap_rle8` (the RLE8 walk of 1:B3CC/B52E/B6A4),
`put16`/`get16` (little-endian words in the GSF image).

b. Fields
---------

WAP context:

| Offset | C type | Meaning |
|---|---|---|
| 0104 | `WAPIMAGE images[256]` | f00 id (-1 none), f02 `uint16_t` frame count, f10 `uint32_t *` frame offsets into f18, f18 `uint8_t *` pixels (each frame RLE8) |
| 1D12 | `PALETTEENTRY f1d12[256]` | the identity palette's entries (1:B1D4) |
| 261E, 2620 | `int16_t` | view width, height (clamps in the collision code, signed compares) |
| 2F3E | `HDC` | the game's DC (SelectPalette/RealizePalette on it) |
| 2F40, 2F44 | `uint8_t *` | page 1, 2 buffers |
| 2F48, 3374 | `BITMAPINFO_PAL` | their headers; biCompression (2F58, 3384) == 1 (BI_RLE8) means the buffer is RLE8 |
| 37A8 | `int32_t` | raw page size in bytes (signed compares) |
| 4BAE, 4BB2 | | pattern count / list (via sub_1_1226) |
| 4BBA | `uint16_t` | current room, 1-based (map = rooms[f4bba - 1].f14) |
| 4BBC | `uint16_t` | tile height in pixels |
| 4BBE | `uint16_t` | tile width in pixels |
| 4BC4 | `uint16_t` | map height in tiles (unsigned clamp in 9D7E/9DEA/9EDE) |
| 4BC6 | `uint16_t` | map width in tiles (map row stride) |
| 4FCA | `WAPTILE f4fca[256]` | tile records; map value v (1-based) -> f4fca[v - 1] |
| 67CA | `WAPROOM rooms[256]` | f02 `int16_t` tile image, f0c `uint16_t` linked "under" room (1-based, 0 none), f14 `uint16_t *` map |
| 85CC, 85D0 | `uint16_t` | sizes of sprite classes 0 and 2 |
| 85F0, 85F8 | `WAPSPRITE *` | start of classes 0 and 2 (the platforms are searched there) |
| 8612 | `int16_t` | 1 if the screen is a palette device (RC_PALETTE) |
| 8614 | `HPALETTE` | the current game palette |
| 8616 | `HPALETTE` | the previous one (set by WAP_LoadPal, never deleted) |
| 8618 | `HPALETTE` | the palette that was selected before the first SelectPalette (restored by 1:AF24) |
| 861A | `int16_t` | WAP_InitPal's argument (not used here) |
| 861C | `LOGPALETTE` | version 0x300, 0x100 entries; the entries (8620, 0x400 bytes) are the game's colours from MICRO1.IMG |
| 8E24 | `uint8_t f8e24[256]` | colour remap table |
| 8F26 | `HWND` | the main window (wParam of the WM_PALETTECHANGED broadcast) |

`WAPTILE` (0x18 bytes): 00 `uint16_t` flags: 2 solid (rect 02), 4 ladder (rect 0A), 0x40 solid only
from above (skipped by the wall and ceiling tests, still a floor); 02 `RECT` solid part, 0A `RECT`
ladder part (left, top, right, bottom relative to the tile; left -1 = the whole tile); 12..17 unused.

`WAPPAT`: 0A `uint16_t` flags (bit 0 set by 1:9EDE: "under" layer), 0C `uint16_t` flags (bit 0 set
by 1:9DEA and 1:9EDE).

`WAPSPRITE` (0xF6 bytes) fields used here. Note: x is f04 and y f06 (the centre of the image), as in
E; CONVERTING.md's sprite list (02 x, 04 y) describes WAPPAT.

| Offset | C type | Meaning |
|---|---|---|
| 00 | `int16_t` | id, -1 free |
| 04, 06 | `int16_t` | x, y (centre) |
| 10, 12 | `uint16_t` | width, height (halved with an unsigned `>> 1`, quartered `>> 2`) |
| 1C | `uint16_t` | bit 6: a platform others can stand on |
| 70 | `int16_t` | movement state: 2 stand, 3 walk, 4 jump, 5 fall, 6 ladder, 7 duck |
| 74 | `uint16_t` | bit 0: may catch a ladder at its top; bit 3: at the point under its feet; bit 4: may duck (state 2 + floor -> 7); bit 6: standing on a platform (cleared at each move) |
| 76 | `uint16_t` | index into f78 |
| 78 | `int16_t *` | jump table (amount to go up per frame), ends with 0xDCBA |
| 7C | `int16_t` | jump rise per frame when f78 is NULL |
| 7E | `uint16_t` | jump frame count |
| 80 | `uint16_t` | jump length in frames when f78 is NULL (ends when f7e > f80) |
| 82 | `uint16_t` | index into f84 (stays on the last entry) |
| 84 | `int16_t *` | fall table (amount down per frame), ends with 0xDCBA |
| 88 | `uint16_t` | fall acceleration when f84 is NULL: fall = min(f88 * f8a, f8c), unsigned |
| 8A | `uint16_t` | fall frame count |
| 8C | `uint16_t` | maximum fall per frame |
| 92 | `WAPSPRITE *` | (platform) the sprite riding it, NULL when none |
| 96 | `WAPSPRITE *` | (rider) the platform it stands on (not cleared when it leaves one) |
| C2, C4, C6, C8 | `int16_t` | box left, top, right, bottom relative to the image's top left (x - w/2 + 1, y - h/2 + 1): the platform's surface for riders |
| CA, CC, CE, D0 | `int16_t` | body box left, top, right, bottom (same origin) for tile collisions |

c. Globals
----------

| Global | Type | Meaning | Initial value |
|---|---|---|---|
| g_003e | `int16_t` | music wanted (menu/ini); cleared when there is no MIDI device | 1 |
| g_0040 | `int16_t` | a MIDI device exists | 0 |
| g_0042 | `int16_t` | music pause nesting count | 0 |
| g_0044 | `HINSTANCE` | MusicInit's first argument (g_2b7c, the instance; unused here) | 0 |
| g_0046 | `HWND` | window that gets MM_MCINOTIFY | 0 |
| g_028e | `uint8_t` | do the wipe when loading a game (FancyWipes?) | 1 |
| g_02ea | `int16_t` | current power-up kind (saved) | 0 |
| g_02ec | `int16_t` | power-up frames left (saved) | 0 |
| g_1990 | `uint8_t[0xF16]` | the MICRO1.GSF image (see e) | bss |
| g_29a6 | `int16_t` | invulnerability frames left (saved); now `g_invulnTime` | bss |
| g_29b2 | `WAP *` | the WAP context | bss |
| g_29b6 | `WAPSPRITE *` | the player's sprite | bss |
| g_29ba | `int16_t` | jump length in frames (7, 0x1C with the high-jump power-up) (saved); now `g_jumpLength` | bss |
| g_29bc | `int16_t` | slot picked in the save/restore dialogs, 1..10, 0 none | bss |
| g_29c0 | `char[]` | the current music file name ("" none); size unknown (bss; longest written "micro1.m0x") | bss |

Strings used (DS): 0010/002D/0035 "(empty)", 0018 "SAVEGAME", 0021 "RESTOREGAME", 0048/00BA
"open %s type sequencer alias CurMusic", 006E/0094/00E0 "close all", 0078/009E/00EA "play CurMusic
from 0 notify", 0106 "stop CurMusic", 0114 "play CurMusic notify".

d. Functions called outside the range
--------------------------------------

| Address | Assumed prototype |
|---|---|
| 1:1226 | `WAPPAT *sub_1_1226(WAP *w, int16_t x, int16_t y, int16_t image, int16_t frame)` (A) |
| 1:11A6 | `BOOL sub_1_11a6(WAP *w, int16_t effect)` (A: WAP_SetWipe) |
| 1:4522 | `int16_t sub_1_4522(WAP *w, int16_t cls)` (C: WAP_DelSprites) |
| 1:89E2 | `int16_t sub_1_89e2(WAP *w)` (E: WAP_SpawnRoomObjects) |
| 1:8BFC | `BOOL sub_1_8bfc(WAP *w, uint16_t room)` (E: WAP_SetRoom) |
| 2:6AB8 | `int16_t sub_2_6ab8(WAPSPRITE *spr)` (I: sets the player sprite up) |
| 2:9D32 | `sprintf` |
| new | `void wap_sprite_pack(uint8_t *dst, const WAPSPRITE *spr)` and `void wap_sprite_unpack(WAPSPRITE *spr, const uint8_t *src)`: to be written with the WAPSPRITE definition. The original copies the sprite's 0xF6 raw bytes into the slot and back; a port's struct has wider pointers, so these must write/read the 16-bit layout little-endian (pointer fields: write 0, keep the live value on unpack; 2:6AB8 sets the procedures and tables again anyway) |

Windows: GetDC, ReleaseDC, GetDeviceCaps, CreatePalette, SelectPalette, RealizePalette, SendMessage,
DeleteObject, GetSystemPaletteUse, GetSystemPaletteEntries, GetNearestPaletteIndex,
GetPaletteEntries, _lopen, _lcreat, _llseek, _lread, _lwrite, _lclose, MakeProcInstance,
FreeProcInstance, DialogBox, EndDialog, SetDlgItemText, GetDlgItemText, GetDlgItem, GetFocus,
SetFocus, midiOutGetNumDevs, mciSendString. `HWND_BROADCAST` (0xFFFF) is not in win16.h: the file
defines it if missing; it should go there.

e. MICRO1.GSF (saved games), 3862 = 0xF16 bytes, read and written whole
-------------------------------------------------------------------------

```
0x0000  word   never written by the game (0 in the shipped file)
0x0002  10 slots x 0x182 bytes:
        +0x00  char[0x80]  name, NUL-terminated ("(empty)" = free; the save dialog stores up to 126 chars)
        +0x80  word  room number (WAP f4bba)
        +0x82  word  unused
        +0x84  word  g_29ba  jump length
        +0x86  word  g_02ea  power-up kind
        +0x88  word  g_02ec  power-up frames left
        +0x8A  word  g_29a6  invulnerability frames
        +0x8C  0xF6 bytes  the player's WAPSPRITE as in memory (16-bit layout, far pointers included,
               which are meaningless when loaded; 2:6AB8 resets the procedures and tables)
0x0F16  end
```

Little-endian. "Save" (menu) = SaveGameDialog, SaveSlot, GsfWrite; "Restore" = RestoreGameDialog,
LoadSlot. At start-up GsfRead, and GsfCreate when that fails. The shipped file has all 10 slots
"(empty)", the rest zero.

f. Doubtful / notes
-------------------

- Tile number 0 in a map makes the collision code read f4fca[-1] (WAP+4FB2, inside the f4bca
  procedure table); only 1:9886 checks `v - 1 < 0x100`. Kept (`tile_at`). A port should treat 0
  as an empty tile with flags 0; check the RMP maps never hold 0.
- 1:92F2: when 1:9886 returns 1 for a ladder tile whose rect left is -1, it does not write *outx and
  the original sets f04 from an uninitialized local. The C starts it at spr->f04 (no movement).
- 1:92F2: state 2 with f74 bit 4 and a floor sets f70 = 7 and returns without writing f04/f06; state 6
  writes only f06. Both kept.
- 1:A580: the tile under the feet is looked up at feet + tile height, but its rectangle is placed
  with 1:9FC6 at feet (the tile above), then tile height is added to its top. Same result when the
  feet are in a tile-aligned spot; kept as is.
- 1:A35E: the y under a ceiling is f12/2 + rect bottom (ignores fcc). Kept.
- 1:AB3E: every flagged platform that is not stood on gets f92 = NULL, including ones another sprite
  was riding (the last sprite tested wins). Kept.
- 1:AF8E: the index for a colour matching no VGA colour (e.g. FF8000) is the previous entry's; for
  entry 0 the original's is stack garbage; the C uses 0.
- 1:B1D4: when SIZEPALETTE is not 256 the screen DC is not released. Kept.
- 1:B980: a short read closes the file twice. Kept.
- 1:BA58: with g_29bc 0 the original compares DS:1810; the result is 0 either way, so the C tests
  g_29bc first.
- 1:BE64 tests only the low word of mciSendString's DWORD; the C uses LOWORD.
- CONVERTING.md says "85EC the sprite block, 85F0 its handle": 85F0 is class 0's start pointer (as E
  and C use it); the block's handle is at 8610 (C_images.c).
- The `WAPTILE` rectangles are `RECT`s in the C (`&t->f02`, `&t->f0a` are passed to 1:9FC6).
