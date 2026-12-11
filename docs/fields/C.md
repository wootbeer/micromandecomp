Group C: 1:3D26-1:4CD8, 1:70C8-1:75AE (images and sprites)
==========================================================

> These are the conversion's working notes, written while everything still had offset names
> (`sub_1_9dea`, `g_29a6`, `f1c`...), and before the source files were renamed. [docs/NAMES.md](../NAMES.md)
> gives the real name of each. Where a note and the comments in `src/wap/wap.h` or `src/game/data.h`
> disagree, the comments are the later, checked reading.

File: `src/wap/C_images.c`. Compiles with `gcc -std=c99 -Wall -Wextra -fsyntax-only` against a scratch
`wap.h` holding the fields below.

(a) Functions
-------------

| Addr | Name | Prototype | What |
|---|---|---|---|
| 1:3D26 | WAP_InitImages | `int WAP_InitImages(WAP *w, int16_t limit)` | f0002 = limit; the 256 image records empty (f00 = -1, handles 0, pointers NULL) |
| 1:3D7C | WAP_ReadImage | `int WAP_ReadImage(WAP *w, LPCSTR file, uint16_t index, uint16_t slot)` | loads directory entry `index` (1-based) of an IMG file into `images[slot-1]`: header, frame table, frames; 1 ok |
| 1:4108 | WAP_LoadImage | `int WAP_LoadImage(WAP *w, LPCSTR file)` | checks the file opens, then WAP_ReadImage(i, i) for i = 1..256; returns the number loaded (name from the game's error string) |
| 1:416E | WAP_InitSprites | `int WAP_InitSprites(WAP *w, uint16_t n2, uint16_t n1, uint16_t n3, uint16_t n4, uint16_t n5, uint16_t n6, uint16_t n7, int16_t f85ca)` | allocates the sprite block (total <= 64, 0xF6 each), all free, and the per-class start pointers |
| 1:432E | WAP_AddSprite | `WAPSPRITE *WAP_AddSprite(WAP *w, WAPSPRITEPROC proc, int16_t f02, int16_t cls)` | first free sprite of class `cls` (1-7), initialised, behaviour `proc`; NULL if none (name from the game's error string "WAP_AddSprite(Player) failed") |
| 1:4522 | WAP_DelSprites | `int WAP_DelSprites(WAP *w, int16_t cls)` | frees all sprites of a class; 98 = classes 2-6, 99 = 1-7; returns how many |
| 1:475E | WAP_DelSprite | `int WAP_DelSprite(WAP *w, WAPSPRITE *spr)` | frees one sprite (class count--, linked flag, f00 = -1, proc NULL, f85ea--) |
| 1:4816 | WAP_RandomSprite | `WAPSPRITE *WAP_RandomSprite(WAP *w, int16_t key)` | key must be 666; random live class-3 sprite with !(f1c & 4) and f50 > 0, scanning from a random start in a random direction |
| 1:48FE | WAP_MoveSprites | `int WAP_MoveSprites(WAP *w)` | for each live sprite with a proc: f16 == 0 ? proc(spr) : f16--; returns procs run |
| 1:4968 | WAP_DrawSprites | `int WAP_DrawSprites(WAP *w)` | each live sprite without f1c&1 or f1e&0x20: f1e&1 ? WAP_DrawSpriteNoClip : sub_1_4cd8 |
| 1:49E4 | WAP_DrawSpriteNoClip | `int WAP_DrawSpriteNoClip(WAP *w, WAPSPRITE *spr)` | decodes the frame's RLE8 onto page 1, centred at (f04, f06); not drawn (0) unless wholly inside the view; sets the rect fields fd2-fe0 |
| 1:70C8 | WAP_ShowSprites | `int WAP_ShowSprites(WAP *w)` | SetDIBitsToDevice of each sprite's old and new rects (merged via sub_2_a220 when within 10 px), old = new; then restores page 1 from page 2 under each drawn sprite; frees sprites with f1c&1 |
| 1:748A | WAP_ForgetSprites | `int WAP_ForgetSprites(WAP *w)` | the bookkeeping of WAP_ShowSprites without drawing: frees f1c&1 sprites, old = new, new rect = none |

Two static helpers stand for code the original repeats inline: `sprite_class` (the switch on class
giving start/size/count) and `sprite_free` (the freeing sequence in 475E, 70C8, 748A).

(b) Fields
----------

WAP context:

| Off | Type | Meaning |
|---|---|---|
| 0000 | uint16_t | images loaded (WAP_ReadImage ++) |
| 0002 | int16_t | WAP_InitImages' argument (game passes 0) |
| 0104 | WAPIMAGE[256] | images |
| 2616 | RECT | view: .left, .top are added to sprite rects for the window position |
| 261E, 2620 | uint16_t | view width, height |
| 2F3E | HDC | |
| 2F40, 2F44 | uint8_t * | page 1 (drawn on, shown), page 2 (background) |
| 2F48 | BITMAPINFO_PAL | page 1's header for SetDIBitsToDevice |
| 37AC | uint16_t | width (row stride) |
| 37AE | uint32_t[0x500] | row offsets, row y at [y] |
| 85CA | int16_t | WAP_InitSprites' last argument (game passes 0) |
| 85CC, 85CE, 85D0, 85D2, 85D4, 85D6, 85D8 | uint16_t | sizes of classes 2, 1, 3, 4, 5, 6, 7 (that order) |
| 85DA | int16_t | total sprites (compared signed in the loops) |
| 85DC, 85DE, 85E0..85E8 | int16_t | per-class counts for classes 2, 1, 3, 4, 5, 6, 7; only ever decreased or zeroed here |
| 85EA | int16_t | live sprites |
| 85EC | WAPSPRITE * | the block (loops start here) |
| 85F0, 85F4, 85F8, 85FC, 8600, 8604, 8608 | WAPSPRITE * | first sprite of class 2, 1, 3, 4, 5, 6, 7 |
| 860C | WAPSPRITE * | the block (again; WAP_RandomSprite uses this one) |
| 8610 | HGLOBAL | the block's handle |

Image record (`WAPIMAGE`, 0x1C):

| Off | Type | Meaning |
|---|---|---|
| 00 | int16_t | slot number 0-based; -1 empty |
| 02 | uint16_t | frames |
| 04 | uint16_t | width |
| 06 | uint16_t | height |
| 08 | uint16_t | IMG entry 0x1A (always 0) |
| 0A, 0C, 0E | HGLOBAL | handles of the offset table, size table, pixel data |
| 10 | uint32_t * | frame offsets into the data |
| 14 | uint32_t * | frame sizes |
| 18 | uint8_t * | the frames, RLE8 |

Sprite (`WAPSPRITE`, 0xF6):

| Off | Type | Meaning |
|---|---|---|
| 00 | int16_t | index within its class; -1 free |
| 02 | int16_t | WAP_AddSprite's 3rd argument (the game's kind of object?) |
| 04, 06 | int16_t | x, y of the centre (left = x - w/2 + 1) |
| 0C | uint16_t | image, 1-based (0 = none) |
| 0E | uint16_t | frame, 1-based (0 = none) |
| 16 | int16_t | wait: proc not run while non-zero, counted down each move |
| 18 | int16_t | class 1-7 |
| 1C | uint16_t | flags: 1 = to be removed (not drawn, freed at the next show), 4 = excluded from WAP_RandomSprite |
| 1E | uint16_t | flags: 1 = draw with WAP_DrawSpriteNoClip, 0x20 = not drawn |
| 20 | uint16_t | flags: 0x2000 and 2 together = on freeing, set 0x4000 in f9e->f52 |
| 50 | int16_t | > 0 to be picked by WAP_RandomSprite (energy?) |
| 52 | uint16_t | flags (0x4000 set by a linked sprite going) |
| 64, 6A, 70, 76, 82 | int16_t | AddSprite: 0, 1, 1, 0, 0 |
| 78, 84, 8E, 92, 96 | int32_t | AddSprite: 0 |
| 9E | WAPSPRITE * | linked sprite |
| A2 | WAPSPRITEPROC | current behaviour, called with the sprite |
| A6 | WAPSPRITEPROC | the behaviour given to AddSprite |
| AA, B2 | 32-bit | AddSprite: 0 (could be pointers: written `= 0` so either works) |
| BA | int16_t | AddSprite: -1 |
| D2 | int16_t | scan line of the rect's top for SetDIBitsToDevice (view height - h - top) |
| D4 | RECT | rect drawn now (left -1: none) |
| DC, DE | uint16_t | its width, height |
| E0 | uint32_t | offset in the pages of its top-left pixel |
| E4 | int16_t | D2 last time |
| E6 | RECT | rect drawn last time (left -1: none) |
| EE, F0 | uint16_t | its width, height |

`typedef void (*WAPSPRITEPROC)(WAPSPRITE *);` (the return value is not used).

(c) Globals
-----------

None.

(d) Calls outside the range
---------------------------

- `int sub_1_4cd8(WAP *w, WAPSPRITE *spr)` (group D: the clipped sprite draw)
- `int sub_2_a220(const RECT *a, int16_t adib, const RECT *b, int16_t bdib, int16_t maxdx, int16_t maxdy, int16_t *out)` (group A).
  From its code: 0 if either rect's left is -1 or any of |a.left-b.left|, |a.right-b.right| > maxdx or
  |a.top-b.top|, |a.bottom-b.bottom| > maxdy; else out[0..3] = the union rect, out[4] = width,
  out[5] = height, out[6] = min(adib, bdib) (unsigned), returns 1. Called with `&spr->fd4, spr->fd2,
  &spr->fe6, spr->fe4, 10, 10`.
- `ms_rand`, `memcpy`, the Windows functions in win16.h.

(e) MICRO1.IMG
--------------

Little-endian. 252,440 bytes.

| Offset | Size | What |
|---|---|---|
| 0 | 0x400 | the palette, 256 RGBQUAD (read by WAP_InitPal / the palette code, not here) |
| 0x400 | 256 x 0x2E | the directory, entry n (0-based) at 0x400 + n*0x2E |
| 0x3200 | | the images |

Directory entry (0x2E):

| Off | Type | What |
|---|---|---|
| 00 | int16 | its own number n, or -1 for none (46 used: 0-4, 9, 19-58) |
| 02 | uint16 | frames |
| 04 | char[22] | name ("Player Walking", "Robo Dog", "Save Disk Icon"...; garbage after the NUL) |
| 1A | uint16 | 0 |
| 1C | uint16 | width |
| 1E | uint16 | height |
| 20 | 6 bytes | 0 |
| 26 | uint32 | file offset of the frame table |
| 2A | uint32 | bytes of the frame table plus all frames (the game allocates this much for the frames alone) |

At the frame table: `frames` x uint32 file offsets, then `frames` x uint32 sizes; the frames follow.
Each frame is a bottom-up Windows RLE8 bitmap (BI_RLE8) of width x height: `n c` run of n pixels
of colour c; `00 00` end of line; `00 01` end of picture; `00 02 dx dy` skip dx pixels
(transparent; WAP ignores dy); `00 n` (n >= 3) n literal pixels padded to an even byte count. All
379 frames end in `00 01`.

Images by number (as `slot`/image 1-based = number + 1): 0 Player Walking 15f 24x34, 1 Player
Shooting, 2 Player Climbing, 3 Plr Climb/Shoot, 4 Player Hit, 9 (Room Patterns) 54f 32x20,
19 Player Shots, 20 Enemy Shots, 21 Elevator, 22 Robo Dog, 23 Big Tank, 24 Robot, 25 Explo Flash,
26-28 Fade Blocks, 29 Hidden Shooter, 30 Wall Shooter, 31 Spin Rocket, 32-34 Seekers, 35-39
"P" "J" "F" "G" "S" Powerups, 40 Power Shots, 41 Transporter, 42 Game Over sign, 43 Demo sign,
44 The End sign, 45 Game Over 2, 46 Game Over sign, 47 Energy Bar, 48 Chipsey, 49 Micro Can,
50 Flip Shooter, 51 Magnet, 52 Bubble Ship, 53 Spin Shooter, 54 Small Energy, 55 Big Energy,
56 Circle Shooter, 57 Spring, 58 Save Disk Icon.

The Demo sign (image 0x2C, 9 frames of 113x43) spins about its upright axis: in some frames the
lettering reads backwards (its back face). Those frames are drawn that way in MICRO1.IMG: the demo
draws them with the unclipped routine, which never mirrors (checked in the port: frame_count 9,
frames 1 to 9 of table 0AA8).

(f) Doubts and kept bugs
------------------------

- The sprite's x, y are f04, f06 (not 02, 04 as docs/CONVERTING.md guessed); f02 is the AddSprite
  argument. The 1:179A blitter's object with image at 06 and frame at 08 is a different structure.
- WAP_AddSprite never increases the class count, so its "class full" test never fires; the count only
  goes down (clamped back to 0). Kept.
- WAP_InitSprites: the game passes 8 words (3, 1, 6, 15, 6, 5, 2, 0; `push 2` is a 32-bit push), so
  the class sizes in memory order are class 2 = 3, class 1 = 1, class 3 = 6, 4 = 15, 5 = 6, 6 = 5, 7 = 2.
  Class 1 (size 1) is surely the player.
- WAP_ReadImage: the old handles are cleared only when GlobalFree fails (it returns 0 on success);
  on failure after allocating, nothing is freed; index/slot up to 0x100 pass the check (one past the
  256 records). Kept.
- WAP_RandomSprite divides by zero if class 3 has size 0 (rand is called before the size check).
- WAP_DrawSpriteNoClip: the row counter is unsigned and runs on until `00 01`; with a picture lacking
  it and top = 0 the original would read the row offset before the table (WAP+0x37AA). All frames
  have it.
- WAP_ShowSprites restores (width/4 + 1) longs a row, so up to 4 bytes past the sprite's right edge;
  the pages are a whole row wider than that so it stays inside, as the original.
- `memcpy` needs `<string.h>`, included after wap.h.
