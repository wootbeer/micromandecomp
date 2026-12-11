/* D_drawsprite.c: 1:4CD8, drawing an RLE-compressed sprite into the back page.
 *
 * The sprite's frame is a run-length coded 8-bit bitmap in the Windows BI_RLE8 format, as stored in
 * MICRO1.IMG: pairs of bytes, (count, colour) for a run of one colour, or (0, code) for an escape:
 * 0 end of line, 1 end of bitmap, 2 a move (dx, dy), 3..255 that many literal pixels, padded to an
 * even number of bytes. The rows go bottom-up, like the DIB itself. Colour 0 runs are not skipped:
 * transparency comes from moves and short lines in the encoding.
 *
 * The original has the decoder written out four times, once per orientation (as drawn, upside down,
 * mirrored, both). They are the same code with the direction of x and of the rows changed, checked
 * instruction by instruction, so here they are one decoder with a direction for each. The quirks of
 * the original are kept and pointed out where they are.
 */
#include "wap.h"

/* the four copies of the decoder in the original */
enum {
    RLE_ASIS,       /* 1:4E48: rows from the bottom up, x left to right */
    RLE_VFLIP,      /* 1:4EE2: rows from the top down (upside down) */
    RLE_HFLIP,      /* 1:6800: x right to left (mirrored) */
    RLE_BOTH        /* 1:57A1: both */
};

/* Skip one coded line (up to its end-of-line escape) without drawing: the rows below (or above)
 * the clip rectangle. Moves are skipped whole, their dy is not followed. Returns 0 at the
 * end-of-bitmap escape. (1:4EA5 and its copies) */
static int skip_line(const uint8_t **psrc)
{
    const uint8_t *src = *psrc;
    for (;;) {
        uint8_t count = *src++;
        uint8_t code = *src++;
        if (count != 0)
            continue;               /* a run: nothing to skip but the pair */
        if (code == 2) {
            src += 2;               /* move: dx, dy */
        } else if (code == 1) {
            *psrc = src;
            return 0;               /* end of bitmap */
        } else if (code == 0) {
            break;                  /* end of line */
        } else {
            src += code;            /* literal pixels, padded to a word */
            if (code & 1)
                src++;
        }
    }
    *psrc = src;
    return 1;
}

/* Draw the coded rows from row `row` on, `rowstep` -1 (up) or +1 (down), until the row passes
 * `rowlimit`, starting each line at x `xstart` and going `dir` -1 or +1 along it, clipped to the
 * sprite's clip rectangle. Returns 1 (the value the original returns for a drawn sprite).
 *
 * pos is the offset of the next pixel in the page; near and far are the offsets of the clip
 * rectangle's edges on this line in the direction of drawing (left and right when drawing left to
 * right, the other way round when mirrored). dnear(pos) < 0 is before the near edge, dfar(pos) > 0
 * past the far one. */
static int16_t draw_rows(WAP *w, WAPSPRITE *spr, const uint8_t *src, int16_t row, int16_t rowlimit,
                         int rowstep, int16_t xstart, int dir)
{
    uint8_t *page = w->page1;
    int32_t base, pos, near, far;
    uint8_t count, code;

#define DNEAR(p) (((p) - near) * dir)
#define DFAR(p) (((p) - far) * dir)

next_row:
    if (rowstep < 0 ? rowlimit > row : rowlimit < row)
        return 1;
    base = (int32_t)w->row_offset[row];
    if (dir > 0) {
        near = base + spr->clip_left;
        far = base + spr->clip_right;
    } else {
        near = base + spr->clip_right;
        far = base + spr->clip_left;
    }
    pos = base + xstart;

read_pair:
    count = *src++;
    code = *src++;

check:
    if (DNEAR(pos) < 0) {
        /* before the clip rectangle: move along without drawing */
        if (count != 0) {
            if (DNEAR(pos) + count <= 0) {
                pos += dir * count;
                goto read_pair;
            }
            /* a run that reaches into the rectangle: keep the part inside, draw it below */
            count = (uint8_t)(count + (uint8_t)DNEAR(pos));
            pos = near;
            goto check;
        }
        switch (code) {
        case 0:
            goto end_of_line;
        case 1:
            return 1;
        case 2:
            pos += dir * src[0];    /* move: dx only, dy is ignored */
            src += 2;
            goto read_pair;
        default: {
            uint8_t n0 = code;
            if (DNEAR(pos) + n0 < 0) {
                /* literal pixels all before the rectangle */
                src += n0;
                if (n0 & 1)
                    src++;
                pos += dir * n0;
            } else {
                /* literal pixels reaching into the rectangle: skip the ones before it */
                uint8_t n1 = (uint8_t)(n0 + (uint8_t)DNEAR(pos));
                src += -DNEAR(pos);
                pos = near;
                if (DFAR(pos) + n1 > 1) {
                    /* and out past the far edge too (a sprite wider than its clip rectangle) */
                    uint8_t m = (uint8_t)(1 - DFAR(pos));
                    uint8_t i;
                    for (i = 0; i < m; i++) {
                        page[pos] = *src++;
                        pos += dir;
                    }
                    /* BUG (original): steps over n0 - m source bytes where n1 - m are left, so
                     * the rest of the line is read from too far on, by the pixels skipped above. */
                    src += (int16_t)(n0 - m);
                } else {
                    uint8_t i;
                    for (i = 0; i < n1; i++) {
                        page[pos] = *src++;
                        pos += dir;
                    }
                }
                if (n0 & 1)
                    src++;
            }
            goto read_pair;
        }
        }
    }

    if (DFAR(pos) > 0) {
        /* past the clip rectangle: skip the rest of the line */
        for (;;) {
            if (count == 0) {
                if (code == 2) {
                    src += 2;
                } else if (code == 1) {
                    return 1;
                } else if (code == 0) {
                    goto end_of_line;
                } else {
                    src += code;
                    if (code & 1)
                        src++;
                }
            }
            count = *src++;
            code = *src++;
        }
    }

    /* inside the clip rectangle */
    if (count != 0) {
        /* a run of one colour */
        uint8_t n = count;
        uint8_t i;
        if (DFAR(pos) + count > 0)
            n = (uint8_t)(1 - DFAR(pos));   /* cut at the far edge */
        for (i = 0; i < n; i++) {
            page[pos] = code;
            pos += dir;
        }
    } else {
        switch (code) {
        case 0:
            goto end_of_line;
        case 1:
            return 1;
        case 2:
            pos += dir * src[0];    /* move: dx only */
            src += 2;
            break;
        default: {
            uint8_t n = code;
            uint8_t i;
            if (DFAR(pos) + n > 0) {
                uint8_t m = (uint8_t)(1 - DFAR(pos));   /* cut at the far edge */
                for (i = 0; i < m; i++) {
                    page[pos] = *src++;
                    pos += dir;
                }
                src += (int16_t)(n - m);
            } else {
                for (i = 0; i < n; i++) {
                    page[pos] = *src++;
                    pos += dir;
                }
            }
            if (n & 1)
                src++;
            break;
        }
        }
    }
    /* the original checks the row again here; it cannot have passed the limit */
    if (rowstep < 0 ? row >= rowlimit : row <= rowlimit)
        goto read_pair;
    return 1;

end_of_line:
    row += rowstep;
    goto next_row;

#undef DNEAR
#undef DFAR
}

/* 1:4cd8 */
/* Draw sprite spr, whose image is RLE-coded, into the back page (w->f2f40), clipped to the sprite's
 * clip rectangle (fba..fc0, the whole view when fba is -1). The sprite's x, y (f04, f06) is the
 * centre of the frame. The rectangle actually drawn goes in fd4..fe0 (fd4 -1: off its clip
 * rectangle). The frame (f0e) picks the orientation as well: frames past the image's count are
 * the mirrored copies, then the upside-down ones, then both. Flags (f1e): 2 upside down, 4
 * mirrored, 2|4 or 8 both; 0x80 blinking: drawn every other call (0x100 is the phase).
 * Returns 1 when the sprite was considered (drawn, or off its rectangle), 0 when there is nothing
 * to draw. */
int16_t WAP_DrawSprite(WAP *w, WAPSPRITE *spr)
{
    WAPIMAGE *img;
    uint16_t frame, nframes, flags;
    int16_t width, height, left, top, right, bottom;
    int16_t ytop, ybot, row;
    const uint8_t *src;
    int variant;

    if (spr->id == -1 || spr->image == 0 || spr->frame == 0)
        return 0;
    if (spr->draw_flags & 0x80) {
        if (spr->draw_flags & 0x100) {
            spr->draw_flags &= ~0x100;
            return 0;
        }
        spr->draw_flags |= 0x100;
    }

    frame = spr->frame - 1;
    img = &w->images[spr->image - 1];
    width = img->width;
    height = img->height;
    left = spr->x - (int16_t)((uint16_t)width >> 1) + 1;
    top = spr->y - (int16_t)((uint16_t)height >> 1) + 1;

    if (spr->clip_left == -1) {
        spr->clip_left = 0;
        spr->clip_top = 0;
        spr->clip_right = w->width - 1;
        spr->clip_bottom = w->height - 1;
    } else if (spr->clip_left > spr->clip_right || spr->clip_top > spr->clip_bottom) {
        goto off;
    }
    if (spr->clip_right < left || spr->clip_bottom < top)
        goto off;
    right = width + left - 1;
    if (right < spr->clip_left)
        goto off;
    bottom = height + top - 1;
    if (bottom < spr->clip_top)
        goto off;

    if (img->slot == -1)
        return 0;

    /* which of the four copies, and the frame within the image */
    flags = spr->draw_flags;
    nframes = img->frame_count;
    if (frame < nframes) {
        if (flags & 8)
            variant = RLE_BOTH;
        else if (flags & 2)
            variant = (flags & 4) ? RLE_BOTH : RLE_VFLIP;
        else if (flags & 4)
            variant = RLE_HFLIP;
        else
            variant = RLE_ASIS;
    } else {
        frame -= nframes;
        if (frame < nframes) {
            variant = RLE_HFLIP;
        } else {
            frame -= nframes;
            if (frame < nframes) {
                variant = (flags & 4) ? RLE_BOTH : RLE_VFLIP;
            } else {
                frame -= nframes;
                if (frame >= nframes)
                    return 0;
                variant = RLE_BOTH;
            }
        }
    }

    src = img->data + img->frame_offset[frame];

    if (variant == RLE_ASIS || variant == RLE_HFLIP) {
        /* the coded rows start at the bottom: skip those below the rectangle */
        ytop = top;
        if (spr->clip_top > top)
            ytop = spr->clip_top;
        row = bottom;
        if (spr->clip_bottom < bottom) {
            do {
                row--;
                if (!skip_line(&src))
                    return 1;
            } while (spr->clip_bottom < row);
        }
        ybot = row;
    } else {
        /* upside down: the bottom coded row is drawn at the top; skip those above the rectangle */
        ybot = bottom;
        if (bottom > spr->clip_bottom)
            ybot = spr->clip_bottom;
        row = top;
        if (spr->clip_top > top) {
            do {
                row++;
                if (!skip_line(&src))
                    return 1;
            } while (spr->clip_top > row);
        }
        ytop = row;
    }

    /* the rectangle drawn */
    spr->drawn_left = spr->clip_left >= left ? spr->clip_left : left;
    spr->drawn_top = ytop;
    spr->drawn_right = spr->clip_right <= right ? spr->clip_right : right;
    spr->drawn_bottom = spr->clip_bottom <= bottom ? spr->clip_bottom : bottom;
    spr->drawn_width = spr->drawn_right - spr->drawn_left + 1;
    spr->drawn_height = spr->drawn_bottom - spr->drawn_top + 1;
    spr->drawn_ofs = (int32_t)w->row_offset[spr->drawn_top] + spr->drawn_left;
    spr->drawn_row = w->height - spr->drawn_height - ytop;  /* its first row counted from the bottom of the page */

    switch (variant) {
    case RLE_ASIS:
        return draw_rows(w, spr, src, ybot, ytop, -1, left, 1);
    case RLE_VFLIP:
        return draw_rows(w, spr, src, ytop, ybot, 1, left, 1);
    case RLE_HFLIP:
        return draw_rows(w, spr, src, ybot, ytop, -1, right, -1);
    default:
        return draw_rows(w, spr, src, ytop, ybot, 1, right, -1);
    }

off:
    spr->drawn_left = -1;
    return 1;
}
