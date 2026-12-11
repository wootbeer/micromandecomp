Converting MicroMan to C
========================

How the C in `src/` is written from the disassembly (`python decomp/tools/mmtool.py list`).

The rules
---------

- One C function per original function, in the original's order, each headed by its address:
  `/* 1:3d26 */`. A function's name comes from `decomp/symbols.txt`, or is `sub_S_OOOO` until it has
  one.
- The logic is the original's, bugs too. Write it as the programmer would have: loops, `if`/`else`,
  `switch`, struct fields, array indexing, not registers and gotos. A bug that is kept gets a comment
  saying so.
- Plain C99, `<stdint.h>` types. Where 16-bit behaviour matters (wrap-around, signed/unsigned
  compares, `int` overflow, `>>` of signed values) use `int16_t`/`uint16_t` and keep it exact. Longs
  are `int32_t`/`uint32_t`.
- Far and huge pointers are plain pointers (`uint8_t *`). Huge-pointer arithmetic (`__AHINCR`,
  `__AHSHIFT`) is just pointer arithmetic.
- Windows calls keep their Windows names and arguments (`src/sys/win16.h`). `MakeProcInstance` and
  `FreeProcInstance` stay, the dialog procedures are passed as they are.
- The C run-time calls are the C library's: 2:9D32 `sprintf`, 2:9EAC `_splitpath` (write
  `w16_splitpath`), 2:9E60 `srand` and 2:9E78 `rand` (write `ms_srand` and `ms_rand`: Microsoft's
  generator, which the game's behaviour depends on). The rest of the run-time (2:8A04 to 2:A220) is
  not converted.
- String literals in place of their data offsets.
- Calling convention: WAP functions are far `pascal`-less C functions taking the context first. The
  original passes arguments on the stack left to right at increasing `bp` offsets: `[bp+6]` is the
  first argument of a far function, `[bp+4]` of a near one; a far pointer takes 4 bytes, a long 4.

Names until things are understood
---------------------------------

While the conversion is spread over several people (or several agents), names of things not yet
understood are made from their offsets, so everyone's code fits together; they are renamed across
the whole source once the picture is clear:

| What | Type | Unknown field or variable |
|---|---|---|
| The WAP context (`GlobalAlloc` 0x8F2C bytes, the far pointer at DS:29B2) | `WAP *w` | `w->f2616` |
| An image record, 0x1C bytes, 256 of them at WAP+0x104 | `WAPIMAGE *img` = `&w->images[i]` | `img->f08` |
| A room record, 0x1E bytes, 256 at WAP+0x67CA | `WAPROOM *room` = `&w->rooms[i]` | `room->f12` |
| A sprite, 0xF6 bytes, up to 64 in the block at WAP+0x85EC | `WAPSPRITE *spr` | `spr->f0c` |
| A global in the data segment | | `g_29b2` |
| A local | | anything readable |

Offsets are lower-case hex without leading zeros beyond what the original shows: `f08`, `f2616`,
`f0c`. Offsets past 0x7FFF in the context show as negative in the listing (`es:[si - 0x70d8]` is
`f8f28`, 0x10000 - 0x70D8). Arrays inside a record are named by their start (`w->f2f70[i]`).

Known so far
------------

WAP context (`WAP`):

| Offset | Field |
|---|---|
| 0000 | ? |
| 0002 | images count limit (WAP_InitImages' argument) |
| 0104 | `WAPIMAGE images[256]` |
| 2616 | `RECT view` (WAP_InitPages: left, top, right, bottom) |
| 261E, 2620 | view width, height (each at most 0x500; width a multiple of 4) |
| 2622 | WAP_InitPages' last argument |
| 2632 | `LOGPALETTE` (version 0x300, 256 entries) |
| 2F3A, 2F3C | `HGLOBAL`s of the two page buffers |
| 2F3E | the `HDC` the game draws on |
| 2F40, 2F44 | the two page buffers: `uint8_t *` of (width) x (height + 1) bytes, bottom-up |
| 2F48 | `BITMAPINFO_PAL` for buffer 1 (width x height, 8 bits, DIB_PAL_COLORS) |
| 3374 | `BITMAPINFO_PAL` for buffer 2 |
| 37A8 | width * height (long), 37AC width |
| 37AE | row offsets: `uint32_t rowofs[0x500]`, row y at (height - 1 - y) * width (bottom-up DIB) |
| 4BB0 | WAP_InitPats' argument; 4BB2 the 40 KB pattern buffer; 4BB6 its handle |
| 4BB8, 4BBA | 0 and 0xFFFF after WAP_InitRooms; 4BC8 its argument |
| 67CA | `WAPROOM rooms[256]` |
| 85CA | WAP_InitSprites' last argument |
| 85CC to 85D8 | the sizes of the 7 sprite classes (WAP_InitSprites' arguments), 85DA their total (at most 64) |
| 85EC | the sprite block (`WAPSPRITE *`); 85F0 to 860C pointers to the start of each class; 8610 the block's handle |
| 8612 | palette device (RC_PALETTE), 8614 to 861E palette state (WAP_InitPal) |
| 8E24 | `uint8_t remap[256]` (colour remap table, starts as the identity) |
| 8F24 | the context's own `HGLOBAL`; 8F26 WAP_Init's first argument (the HWND); 8F28 palette device; 8F2A WAP_Init's second argument |

The full layouts are in `src/wap/wap.h` (`WAP`, `WAPIMAGE`, `WAPPAT`, `WAPTILE`, `WAPOBJ`,
`WAPROOM`, `WAPSPRITE`), and what each field means in the reports in `docs/fields/`. In short:

Image (`WAPIMAGE`, 0x1C bytes): 00 number, 02 frames, 04 width, 06 height, 10 frame offsets, 14 frame
sizes, 18 the RLE8 frames.

Pat (`WAPPAT`, 0x28 bytes, the 1024 at 4BB2): an image drawn once at a place, and the rectangle it
changed; drawn by 1:179A.

Sprite (`WAPSPRITE`, 0xF6 bytes): 00 id (-1: free), 04 x, 06 y, 0C image (1-based), 0E frame
(1-based), 1C flags (1: remove), 1E draw flags (1 uncompressed, 2 vflip, 4 hflip, 8 both, 0x20 hidden,
0x80 blink), 50 energy, 9E the room object, A2 the behaviour now, A6 the default, AA when hit, B2 when
killed, BA to C0 clip rectangle (-1: the view), D2 to DE the rectangle drawn, E4 to F0 the one before.

Records read from files keep their exact layout (`WAPTILE`, `WAPOBJ`, checked by `_Static_assert` in
`src/wap/sprite_io.c`); the others are native structures, and the player sprite in a save slot is
converted by `wap_sprite_pack`/`wap_sprite_unpack`.

Checking
--------

Every file must build without warnings (`cmake --build build`), and the game must still run clean
under AddressSanitizer and UBSan:

```
cmake -S . -B build-asan -DCMAKE_BUILD_TYPE=Debug -DCMAKE_C_FLAGS="-fsanitize=address,undefined"
cmake --build build-asan
```

`MICROMAN_SCRIPT=file` runs a test script: lines of `ms action`, where the action is `shot x.bmp`,
`key VK`, `keydown VK`, `keyup VK`, `cmd ID` (a menu command) or `quit`.
