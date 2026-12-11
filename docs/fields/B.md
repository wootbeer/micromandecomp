# Worker B report — MICRO1.EXE 1:179A-1:3D26 (`src/wap/B_draw.c`)

> These are the conversion's working notes, written while everything still had offset names
> (`sub_1_9dea`, `g_29a6`, `f1c`...), and before the source files were renamed. [docs/NAMES.md](../NAMES.md)
> gives the real name of each. Where a note and the comments in `src/wap/wap.h` or `src/game/data.h`
> disagree, the comments are the later, checked reading.

## (a) Functions

| Address | Proposed name | Prototype | Description |
|---|---|---|---|
| 1:179A | `WAP_DrawSprite` | `int16_t sub_1_179a(WAP *w, WAPSPRITE *spr);` | Clips sprite `spr` to its clip rect (or the whole view), decodes the frame's RLE8 data onto the work page (`f2f40`) with optional horizontal/vertical flip, stores the drawn rect in the sprite, and (unless `spr->f0a & 1`) copies the drawn rows to the second page (`f2f44`). Returns 0 if nothing to draw / bad frame, 1 otherwise (including fully clipped, `f18 = -1`). |
| 1:3C74 | `WAP_FlushDirtyRects` | `int16_t sub_1_3c74(WAP *w);` | Sends each live dirty rect in `w->f4bb2[0..f4bae-1]` to the window DC with `SetDIBitsToDevice` from the work page, clears the count, returns how many were sent. |

Static helpers (no original address; they express the duplicated cases as loops):
`skip_row`, `skip_rest_of_row`, `row_start`, `draw_rows_ltr`, `draw_rows_rtl`.

Image data format: BMP-style RLE8, bottom row first. `(a!=0, b)` = run of a pixels colour b;
`(0,0)` end of row; `(0,1)` end of image; `(0,2,dx,dy)` skip dx pixels (dy ignored);
`(0,n>=3)` n literal bytes, padded to even. All run/literal pixels are written (colour 0
included); transparency comes only from skips.

Flip selection: frame numbers past the image's frame count select flipped copies
(`n..2n-1` H, `2n..3n-1` V, `3n..4n-1` HV; beyond that returns 0). Otherwise `spr->f0c`:
8 = H+V, 2 = V (plus H if 4), 4 = H.

## (b) Fields touched

WAPIMAGE (0x1C bytes, `w->images[n-1]` at WAP+0x104+(n-1)*0x1C):

| Off | Type | Meaning |
|---|---|---|
| 0x02 | uint16_t | frame count |
| 0x04 | int16_t | width |
| 0x06 | int16_t | height |
| 0x10 | uint32_t * | per-frame offsets into f18 |
| 0x18 | uint8_t * | RLE pixel data |

WAPSPRITE (0xF6 bytes):

| Off | Type | Meaning |
|---|---|---|
| 0x00 | int16_t | id; -1 = free slot |
| 0x02 | int16_t | centre x |
| 0x04 | int16_t | centre y |
| 0x06 | int16_t | image number, 1-based (0 = none) |
| 0x08 | uint16_t | frame number, 1-based (0 = none) |
| 0x0A | uint16_t | flags; bit0 = don't copy to second page (guess) |
| 0x0C | uint16_t | flip flags: 2 V, 4 H, 8 H+V |
| 0x0E-0x14 | int16_t x4 | clip rect left/top/right/bottom; left = -1 means whole view (filled in) |
| 0x16 | int16_t | DIB source y of the drawn rect (counted from bottom) |
| 0x18-0x1E | int16_t x4 | drawn rect left/top/right/bottom; f18 = -1 = nothing drawn |
| 0x20 | int16_t | drawn width |
| 0x22 | int16_t | drawn height |
| 0x24 | int32_t | page offset of drawn rect's top-left |

WAPDIRTY (new type, 0x28-byte records; same layout as WAPSPRITE 0x00-0x27): f00, f16, f18, f1a, f20, f22 used as above.

WAP:

| Off | Type | Meaning |
|---|---|---|
| 0x104 | WAPIMAGE[] | image table |
| 0x2616 | int16_t | view left (window x) |
| 0x2618 | int16_t | view top (window y) |
| 0x261E | int16_t | view width |
| 0x2620 | int16_t | view height |
| 0x2F3E | HDC | window DC |
| 0x2F40 | uint8_t * | work page (bottom-up DIB) |
| 0x2F44 | uint8_t * | second (background) page |
| 0x2F48 | BITMAPINFO_PAL | DIB header + palette indices |
| 0x37AC | uint16_t | page row stride |
| 0x37AE | uint32_t[] | page offset of each row y |
| 0x4BAE | uint16_t | dirty rect count |
| 0x4BB2 | WAPDIRTY * | dirty rect list |

## (c) Globals

None.

## (d) Calls outside the range

- `SetDIBitsToDevice` (win16.h prototype), `memcpy`.

## (e) Doubts

- Kept bug: in the left/right pre-clip, a literal clipped on both sides advances the data
  pointer by `whole - n` with 16-bit signed arithmetic and over-advances (as the original).
- The original computes the next row's offsets before testing the row against the last row;
  the C does it only for rows that are drawn (same output, no out-of-range table read).
- A redundant mid-row row-limit test (1:2053 / 1:30E9) is omitted: it is always true there.
- Clip/edge comparisons are signed 32-bit on page offsets; copy-back loop compares are
  unsigned on sign-extended values, kept as such.
- Copy-back copies `(w>>2)+1` longs per row, i.e. up to 4 bytes past the right edge.
- `f0a` bit0 meaning and the WAPDIRTY type are inferred, not confirmed.
- Callers: 1:179A from 1:1311, 1:8DC9, 1:9049, 1:91F9 (each after 1:1336); 1:3C74 from 1:0764.
