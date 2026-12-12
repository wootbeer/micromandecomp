/* D_drawsprite.c: WAP engine, 1:4CD8: drawing a sprite's RLE8 frame onto page 1, clipped.
 *
 * The frames are BI_RLE8 as in B_drawpat.c. The original has the decoder written out four times,
 * once per orientation; they differ only in the x and row directions, so here they are one. */
#include "wap.h"

/* the four copies of the decoder in the original */
enum {
    RLE_ASIS,       /* 1:4E48: rows from the bottom up, x left to right */
    RLE_VFLIP,      /* 1:4EE2: rows from the top down (upside down) */
    RLE_HFLIP,      /* 1:6800: x right to left (mirrored) */
    RLE_BOTH        /* 1:57A1: both */
};

/* 1:4EA5 and its copies: skips one coded row without drawing; returns 0 at the end of the bitmap */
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

/* Draws the rows from `row`, stepping `rowstep` (-1 up, +1 down) until past `rowlimit`, each
 * from x `xstart` in direction `dir` (-1 or +1), clipped. Returns 1.
 * near and far are the clip edges in the drawing direction: DNEAR(pos) < 0 is before the near
 * edge, DFAR(pos) > 0 past the far one. */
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
                    /* and out past the far edge too */
                    uint8_t m = (uint8_t)(1 - DFAR(pos));
                    uint8_t i;
                    for (i = 0; i < m; i++) {
                        page[pos] = *src++;
                        pos += dir;
                    }
                    /* original bug: skips n0 - m source bytes where n1 - m are left, so the rest
                     * of the row is read from too far on */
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

/* 1:4cd8: draws a sprite's frame onto page 1, centred on (x, y), clipped to its clip rectangle
 * (the whole view when clip_left is -1), and records the rectangle drawn (drawn_left -1: none).
 * Frames past the image's count are mirrored, then upside down, then both. draw_flags: 2 upside
 * down, 4 mirrored, 2|4 or 8 both, 0x80 blinking (drawn every other call; 0x100 is the phase).
 * Returns 0 when there is nothing to draw, else 1. */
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
    spr->drawn_row = w->height - spr->drawn_height - ytop;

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
