Worker A: 1:0000-1:179A, 2:A220-2:A970 (`src/wap/A_pages.c`)
==============================================================

> These are the conversion's working notes, written while everything still had offset names
> (`sub_1_9dea`, `g_29a6`, `f1c`...), and before the source files were renamed. [docs/NAMES.md](../NAMES.md)
> gives the real name of each. Where a note and the comments in `src/wap/wap.h` or `src/game/data.h`
> disagree, the comments are the later, checked reading.

(a) Functions
-------------

All in the original order. Names in the C are those of `decomp/symbols.txt` or `sub_S_OOOO`; the
proposed names are for the rename.

| Address | Proposed name | Prototype | What |
|---|---|---|---|
| 1:0000 | WAP_InitPages | `BOOL WAP_InitPages(WAP *w, RECT rc, HDC hdc, int16_t arg)` | View rect, page buffers, their BITMAPINFOs, row offsets. RECT passed by value (the game pushes the 4 words). Width must be a multiple of 4, sides <= 0x500 |
| 1:0346 | WAP_ShowPage | `BOOL sub_1_0346(WAP *w, uint16_t page)` | SetDIBitsToDevice of page 1/2 to the view; if a wipe is pending (f2626) uses sub_1_0a48 once and clears it. Page 0 -> TRUE, >2 -> FALSE |
| 1:03f0 | WAP_CopyPage | `BOOL sub_1_03f0(WAP *w, uint16_t from, uint16_t to)` | Copies page from->to (pixels, f37a8/4 dwords, and the 1024-byte colour area); to==0 shows `from` |
| 1:0602 | WAP_Update | `BOOL sub_1_0602(WAP *w)` | Per frame. If f2624 (full redraw): pat count = 0, frees sprites flagged f1c&1 (class counter--, total f85ea--, f00=-1), every live sprite's rect fd2..fde -> fe4..ff0 and fd4=-1; shows page 1, copies page 2 -> 1, clears f2624. Else sub_1_3c74(w) then sub_1_70c8(w) |
| 1:0780 | WAP_LoadPage | `BOOL WAP_LoadPage(WAP *w, LPCSTR name, int16_t page)` | Loads an 8-bit BMP of the view's exact size, BI_RGB or BI_RLE8, into page 1/2. Reads the BMP colours into the colour table then overwrites it with indices 0..255 |
| 1:0a48 | WAP_WipePage | `BOOL sub_1_0a48(WAP *w, int16_t page, int16_t effect)` | Shows a page with a wipe 1..6 (99 = random `ms_rand() % 6 + 1`); 0 or >6 shows it straight; page not 1/2 -> TRUE doing nothing. Called by the game with 99 (Fancy Wipes) or 0 |
| 1:11a6 | WAP_SetWipe | `BOOL sub_1_11a6(WAP *w, int16_t effect)` | f2626 = effect (wipe for the next sub_1_0346) |
| 1:11c8 | WAP_InitPats | `BOOL WAP_InitPats(WAP *w, uint16_t arg)` | GlobalAlloc(GMEM_FIXED, 0xA000): 0x400 pats of 0x28 bytes |
| 1:1226 | WAP_AddPat | `WAPPAT *sub_1_1226(WAP *w, int16_t x, int16_t y, int16_t image, int16_t frame)` | Appends a pat; NULL if 0x400 already. No NULL check of w |
| 1:12b4 | WAP_DrawPats | `uint16_t sub_1_12b4(WAP *w)` | Draws all pats on page 1: f0c&1 -> sub_1_1336 (RLE), else sub_1_179a; returns the sum of their results |
| 1:1336 | WAP_DrawPatRLE | `BOOL sub_1_1336(WAP *w, WAPPAT *pat)` | Unpacks an RLE8 image frame centred at (x,y) onto page 1 (no clipping: rejected if not wholly inside), stores its rect in f18..f26, and unless f0a&1 copies the rect to page 2 |
| 2:a220 | WAP_MergeRects | `BOOL sub_2_a220(const int16_t *a, uint16_t ka, const int16_t *b, uint16_t kb, int16_t dx, int16_t dy, int16_t *out)` | If rects a and b (l,t,r,b; l==-1 = none) have each edge within dx/dy: out = union l,t,r,b,w,h and min(ka,kb) (unsigned); TRUE. Probably used on sprites' dirty rects (d2/d4..de) |
| 2:a30c | WAP_LoadPageRLE | `BOOL sub_2_a30c(WAP *w, HFILE f, const BITMAPINFOHEADER *bih, int16_t page)` | Reads biSizeImage bytes into a temp GlobalAlloc buffer, unpacks RLE8 into page 1/2 |
| 2:a602 | WAP_Init | `WAP *WAP_Init(HWND hwnd, int16_t arg)` | Allocates (GMEM_FIXED 0x8F2C) and zeroes the context's fields; f8f28 = display has RC_PALETTE. NULL if hwnd is 0 |
| 2:a77a | WAP_Done | `void sub_2_a77a(WAP *w)` | Frees image handles, f1d06, pages, f262a, room handles, the sprite block, the context |

(b) Fields
----------

Following CONVERTING.md, with the names its "Known so far" table gives used as they are:
`images`, `view` (RECT at 2616), `rowofs` (37AE), `rooms`. Everything else `fXXXX`.

WAP context:

| Offset | C type | Meaning |
|---|---|---|
| 0000, 0002 | int16_t | zeroed by WAP_Init |
| 0104 | WAPIMAGE images[256] | |
| 1D06 | HPALETTE (GDI object) | deleted by WAP_Done; zeroed by WAP_Init |
| 2616 | RECT view | left 2616, top 2618, right 261A, bottom 261C |
| 261E, 2620 | int16_t | view width, height |
| 2622 | int16_t | WAP_InitPages' last argument (game passes 0) |
| 2624 | int16_t | full redraw wanted (sub_1_0602) |
| 2626 | int16_t | pending wipe effect (sub_1_11a6, used once by sub_1_0346) |
| 262A | HPALETTE | DeleteObject in WAP_Done; zeroed by InitPages |
| 262C | int16_t (maybe a handle) | zeroed by InitPages |
| 2632 | LOGPALETTE | palVersion 0x300, palNumEntries 0x100 (InitPages) |
| 2F3A, 2F3C | HGLOBAL | page 1, page 2 memory |
| 2F3E | HDC | the DC drawn on |
| 2F40, 2F44 | uint8_t * | page 1 (work), page 2 (background); width*(height+1) bytes |
| 2F48 | WAPBMI | page 1's BITMAPINFO (see below) |
| 3370 | ? 4 bytes | gap |
| 3374 | WAPBMI | page 2's BITMAPINFO |
| 37A0, 37A2 | int16_t | zeroed by WAP_Init |
| 37A4 | uint32_t | zeroed by WAP_Init |
| 37A8 | uint32_t | width*height (page bytes) |
| 37AC | int16_t | width (row stride) |
| 37AE | uint32_t rowofs[0x500] | row y at (height-1-y)*width |
| 4BAE | uint16_t | pat count (this frame) |
| 4BB0 | uint16_t | WAP_InitPats' argument |
| 4BB2 | WAPPAT * | pat array (0x400) |
| 4BB6 | HGLOBAL | its memory (never freed) |
| 4BB8, 4BBC..4BC6 | int16_t | zeroed by WAP_Init; 4BBA = -1 |
| 67CA | WAPROOM rooms[256] | |
| 85CA, 85CC..85D8 | int16_t | zeroed by WAP_Init |
| 85DA | int16_t | total sprite slots |
| 85DC..85E8 | int16_t x7 | live count per sprite class. Class (f18) 1 -> 85DE, 2 -> 85DC, 3 -> 85E0, 4 -> 85E2, 5 -> 85E4, 6 -> 85E6, 7 -> 85E8 (1 and 2 swapped against address order) |
| 85EA | int16_t | live sprites total |
| 85EC | WAPSPRITE * | sprite block |
| 85F0 | HGLOBAL | its memory |
| 8F24 | HGLOBAL | the context's own memory |
| 8F26 | HWND | WAP_Init's first argument |
| 8F28 | int16_t | display has a palette |
| 8F2A | int16_t | WAP_Init's second argument (game passes 0) |

**Type needed: `WAPBMI`** (0x428 bytes) = `{ BITMAPINFOHEADER bmiHeader; uint16_t bmiColors[512]; }`.
Not `BITMAPINFO_PAL`: the colour area is 1024 bytes (WAP_LoadPage reads up to 256 RGBQUADs into it,
CopyPage copies all 1024); only the first 256 words are used as DIB_PAL_COLORS indices.

**New type: `WAPPAT`** (0x28 bytes, in the pat array at 4BB2). The record CONVERTING.md describes as
"Sprite (00 id, 02 x, 04 y, 06 image, 08 frame, 0C flags, 0E-14 clip, 18 drawn state)" is this pat:
1:179A (worker B) takes a WAPPAT * as its second argument. Fields:

| Offset | C type | Meaning |
|---|---|---|
| 00 | int16_t | index (-1 = none) |
| 02, 04 | int16_t | x, y (centre: drawn from x - w/2 + 1) |
| 06, 08 | int16_t | image, frame (1-based) |
| 0A | int16_t | flags: 1 = draw on page 1 only (not into page 2) |
| 0C | int16_t | flags: 1 = image is RLE8 |
| 0E | int16_t | -1 on add (clip rect start, see B) |
| 16 | int16_t | height - rect height - top (bottom-up row of the rect) |
| 18, 1A, 1C, 1E | int16_t | rect drawn: left, top, right, bottom (18 = -1 on add) |
| 20, 22 | int16_t | its width, height |
| 24 | int32_t | page offset of its top-left pixel |

Image record (`WAPIMAGE`):

| Offset | C type | Meaning |
|---|---|---|
| 04, 06 | int16_t | width, height |
| 0A, 0C, 0E | HGLOBAL | memory freed by WAP_Done |
| 10 | uint32_t * | frame offsets table |
| 18 | uint8_t * | pixels (frame = f18 + f10[frame-1]) |

Room record (`WAPROOM`): 12, 18 `HGLOBAL` (freed by WAP_Done).

Sprite (`WAPSPRITE`, used by sub_1_0602):

| Offset | C type | Meaning |
|---|---|---|
| 00 | int16_t | -1 = free |
| 18 | int16_t | class 1..7 |
| 1C | int16_t | flag 1 = delete at the next full redraw |
| 20 | int16_t | flags: 2 and 0x2000 both set -> tell f9e |
| 52 | uint16_t | flags; byte 53 bit 0x40 set by another sprite's deletion (written as `f52 |= 0x4000`) |
| 9E | WAPSPRITE * (assumed) | linked object (far pointer) |
| A2 | uint32_t | cleared on delete |
| D2 | int16_t | copied to E4 |
| D4..DA | int16_t x4 | this frame's rect (l,t,r,b); D4 = -1 after |
| DC, DE | int16_t | its width, height |
| E4..F0 | int16_t | last frame's (copies of D2..DE) |

(c) Globals
-----------

None used in this range.

(d) Calls outside the range
---------------------------

| Address | Prototype assumed |
|---|---|
| 1:179a | `int sub_1_179a(WAP *w, WAPPAT *pat)` (draw a non-RLE pat; result summed as a count) |
| 1:3c74 | `void sub_1_3c74(WAP *w)` |
| 1:70c8 | `void sub_1_70c8(WAP *w)` |
| 2:9e78 | `ms_rand()` |

(e) Doubtful / notes
--------------------

- WAP_Done: a handle is set to 0 only when GlobalFree *fails* (kept, commented). With w NULL it
  still dereferences w at the end (kept). The pat buffer (4BB6) is never freed.
- RLE8 decoders (1336, A30C): delta (0,2) applies the x byte only, the y byte is skipped. At the
  last end-of-line the row pointer steps to rowofs[-1] (read, not used); C does the same pointer
  step.
- 1336's copy to page 2 copies (width/4)+1 dwords per row from an unaligned start: up to 4 bytes
  past the rect; the page buffers' spare row covers the last one. Written with memcpy of 4 bytes.
- Wipe 4: the right column steps when `width-1 > left` (compares the wrong variable; harmless, kept).
  Wipe 6: the box's sides cross and the negative sizes go to SetDIBitsToDevice: the shim must draw
  nothing for w <= 0 or h <= 0.
- WAP_LoadPage requires biWidth == view width and biHeight == view height (positive, bottom-up).
- In sub_1_0602 the class switch maps class 1 to 85DE and 2 to 85DC; check against whoever
  increments them (worker C/F) before naming.
