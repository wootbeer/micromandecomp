Worker D: 1:4CD8
================

> These are the conversion's working notes, written while everything still had offset names
> (`sub_1_9dea`, `g_29a6`, `f1c`...), and before the source files were renamed. [docs/NAMES.md](../NAMES.md)
> gives the real name of each. Where a note and the comments in `src/wap/wap.h` or `src/game/data.h`
> disagree, the comments are the later, checked reading.

(a) The function
----------------

`int16_t sub_1_4cd8(WAP *w, WAPSPRITE *spr)`, proposed name **WAP_DrawSpriteRLE**.

Draws one sprite whose frame is coded in the Windows BI_RLE8 format (bottom-up rows; (count,
colour) runs; escapes 0 end of line, 1 end of bitmap, 2 move dx,dy, 3..255 literal pixels padded to
a word) into the back page `w->f2f40`, clipped to the sprite's clip rectangle. Sprite x, y is the
centre of the frame. Writes the rectangle it drew into the sprite (fd2..fe0).

Called only from 1:4968 (draw all sprites: for each sprite in use, not hidden; flag 1 picks 1:49E4,
the uncompressed blitter, otherwise this one); its return values are summed there.

Returns 0 when there is nothing to draw (sprite free, no image or frame, blink phase off, image
record empty, frame out of range); 1 otherwise, including when the sprite is entirely off its clip
rectangle (then `fd4` = -1).

Orientation: the original has the decoder four times (1:4E48 as is, 1:4EE2 upside down, 1:6800
mirrored, 1:57A1 both). Verified identical by normalised instruction diffs apart from the x and row
directions, so the C has one decoder (`draw_rows`) with a direction for x and for rows. Choice:
- frame < image frame count: flag 8 -> both; flag 2 -> upside down (both if flag 4 too); flag 4 ->
  mirrored; else as is.
- frame in [n, 2n): mirrored; [2n, 3n): upside down (both if flag 4); [3n, 4n): both; past 4n:
  return 0. (The frame is reduced into [0, n) for the frame table.)

The C was checked against a naive decode-flip-clip reference on 3000 random sprites, clips and
orientations: identical except in the original's straddle bug below (excluded from the test).

(b) Fields
----------

Sprite (`WAPSPRITE`, the 0xF6-byte record at `spr`):

| Off | Type | Meaning |
|---|---|---|
| 00 | int16_t | id, -1 free |
| 04 | int16_t | x (centre of the frame) |
| 06 | int16_t | y (centre of the frame) |
| 0C | uint16_t | image number, 1-based (0: none) |
| 0E | uint16_t | frame number, 1-based (0: none); past the frame count picks flipped copies |
| 1E | uint16_t | flags: 0x01 uncompressed image (1:49E4 draws it, seen in 1:4968), 0x02 upside down, 0x04 mirrored, 0x08 both, 0x20 hidden (1:4968), 0x80 blinking, 0x100 blink phase (toggled here) |
| BA, BC, BE, C0 | int16_t | clip rectangle left, top, right, bottom (inclusive); BA = -1: the whole view, set here to 0, 0, f261e-1, f2620-1 |
| D2 | int16_t | drawn rectangle's first row counted from the bottom of the page: f2620 - fde - fd6 |
| D4, D6, D8, DA | int16_t | drawn rectangle left, top, right, bottom (inclusive); D4 = -1 not drawn (off its clip rectangle) |
| DC, DE | int16_t | drawn rectangle width, height |
| E0 | int32_t | page offset of the drawn rectangle's top-left pixel: f37ae[fd6] + fd4 |

1:4968 also reads 1C (`& 1`: skip the sprite).

Image record (`WAPIMAGE`, 0x1C bytes, `w->images[spr->f0c - 1]`):

| Off | Type | Meaning |
|---|---|---|
| 00 | int16_t | id, -1 empty |
| 02 | uint16_t | frame count |
| 04 | uint16_t | width (frame) |
| 06 | uint16_t | height (frame) |
| 10 | uint32_t * | offsets of each frame's data from f18 |
| 18 | uint8_t * | the image's pixel data (huge pointer in the original) |

WAP context:

| Off | Type | Meaning |
|---|---|---|
| 0104 | WAPIMAGE[256] | images |
| 261E | int16_t | view width |
| 2620 | int16_t | view height |
| 2F40 | uint8_t * | back page (page buffer 1) |
| 37AE | uint32_t[0x500] | row offsets into the page, bottom-up (used as signed 32-bit) |

(c) Globals
-----------

None.

(d) Calls outside the range
---------------------------

None (no calls at all). Called by 1:4968 as `sub_1_4cd8(w, spr)`.

(e) Doubts and kept bugs
------------------------

- BUG kept: literal pixels that start before the near clip edge and run past the far one (only
  when the clip rectangle is narrower than the frame) advance the source by n0 - m instead of
  n1 - m, so the rest of that line is decoded from too far on (garbage or misaligned pixels). In
  `draw_rows`, commented.
- Moves (escape 2) only use dx; dy is ignored in every copy (the images presumably never use it).
- Rows below/above the clip rectangle are skipped by counting end-of-line escapes; an end-of-bitmap
  there returns 1 without writing fd2..fe0.
- The original re-checks the row against its limit after every drawn run; it cannot fail, kept.
- The local helpers `skip_line` and `draw_rows` are `static` in this file (they are the original's
  inlined copies, not separate functions).
- `w->f37ae[row]` is indexed with the row as is; the original's 16-bit offset arithmetic would wrap
  for rows outside 0..0x3FFF, which never occur.
