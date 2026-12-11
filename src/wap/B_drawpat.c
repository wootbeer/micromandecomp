/* B_drawpat.c: WAP pat drawing (clipped RLE8) and showing the pats, 1:179A to 1:3D26 of MICRO1.EXE.
 *
 * 1:179A draws one sprite into the work page (WAP+2F40) and records the rectangle it covered;
 * 1:3C74 sends the recorded rectangles to the screen.
 *
 * The sprite images are BMP-style RLE8, stored bottom row first. Each code is two bytes (a, b):
 *   a != 0        a run: a pixels of colour b
 *   0, 0          end of the row
 *   0, 1          end of the image
 *   0, 2, dx, dy  skip: move dx pixels along the row (dy is read and ignored)
 *   0, n (n >= 3) n literal pixels follow, padded to an even count
 * Every pixel of a run or a literal is written, colour 0 too: transparency is the skips. The
 * original has one blitter per flip, with the clipping written out for each; they are the two row
 * walkers below (left-to-right and right-to-left), walking the rows up or down.
 */
#include <string.h>

#include "wap.h"

/* end of a row, or of the image */
enum { ROW_END, IMAGE_END };

/* Reads one row's codes without drawing them; IMAGE_END at an end-of-image code. */
static int skip_row(const uint8_t **pp)
{
    const uint8_t *p = *pp;
    uint8_t a, b;

    for (;;) {
        a = *p++;
        b = *p++;
        if (a != 0)
            continue;
        if (b == 2) {
            p += 2;
        } else if (b == 1) {
            *pp = p;
            return IMAGE_END;
        } else if (b == 0) {
            break;
        } else {
            p += b;
            if (b & 1)
                p++;
        }
    }
    *pp = p;
    return ROW_END;
}

/* Skips the rest of a row whose current code (a, b) has not been handled yet. */
static int skip_rest_of_row(const uint8_t **pp, uint8_t a, uint8_t b)
{
    const uint8_t *p = *pp;

    for (;;) {
        if (a == 0) {
            if (b == 2) {
                p += 2;
            } else if (b == 1) {
                *pp = p;
                return IMAGE_END;
            } else if (b == 0) {
                break;
            } else {
                p += b;
                if (b & 1)
                    p++;
            }
        }
        a = *p++;
        b = *p++;
    }
    *pp = p;
    return ROW_END;
}

/* The page offsets of a row's clip edges and of its first pixel. */
static void row_start(WAP *w, WAPPAT *spr, int16_t row, int16_t firstx, int32_t *clipl,
                      int32_t *clipr, int32_t *x)
{
    int32_t base = (int32_t)w->row_offset[row];

    *clipl = base + spr->clip_left;
    *clipr = base + spr->clip_right;
    *x = base + firstx;
}

/* Draws rows left to right, from `row` stepping by `step` (-1 up the page, +1 down) while the row
 * has not passed `last`, starting each row at column `firstx`. Returns at the end of the image or
 * past the last row. (The original works out the next row's offsets before testing it against
 * `last`; here that is done only for rows drawn, so the row table is never read out of range.) */
static void draw_rows_ltr(WAP *w, WAPPAT *spr, const uint8_t *p, int16_t row, int16_t step,
                          int16_t last, int16_t firstx)
{
    uint8_t *page = w->page1;
    int32_t clipl, clipr, x;
    uint8_t a, b, n, i, whole;

    while (step < 0 ? row >= last : row <= last) {
        row_start(w, spr, row, firstx, &clipl, &clipr, &x);
        /* one row */
        for (;;) {
            a = *p++;
            b = *p++;
        handle:
            if (x < clipl) {
                /* left of the clip: skip what is outside, then go on at the edge */
                if (a != 0) {
                    if (x + a > clipl) {
                        a += (uint8_t)(x - clipl);
                        x = clipl;
                        goto handle;
                    }
                    x += a;
                    continue;
                }
                if (b == 0)
                    break;
                if (b == 1)
                    return;
                if (b == 2) {
                    x += *p++;
                    p++;
                    continue;
                }
                if (x + b < clipl) {
                    p += b;
                    if (b & 1)
                        p++;
                    x += b;
                    continue;
                }
                whole = b;
                p += clipl - x;
                b += (uint8_t)(x - clipl);
                x = clipl;
                if (b + clipl > clipr + 1) {
                    /* clipped on both sides. Bug kept: the source skips the literal's whole
                     * length less what was drawn, not its clipped length, so it lands
                     * (clipl - x) bytes past the literal's end */
                    n = (uint8_t)(clipr - x + 1);
                    for (i = 0; i < n; i++)
                        page[x++] = *p++;
                    p += (int16_t)(whole - n);
                } else {
                    for (i = 0; i < b; i++)
                        page[x++] = *p++;
                }
                if (whole & 1)
                    p++;
                continue;
            }
            if (x > clipr) {
                if (skip_rest_of_row(&p, a, b) == IMAGE_END)
                    return;
                break;
            }
            /* inside the clip */
            if (a != 0) {
                n = x + a > clipr ? (uint8_t)(clipr - x + 1) : a;
                for (i = 0; i < n; i++)
                    page[x++] = b;
                continue;
            }
            if (b == 2) {
                x += *p++;
                p++;
                continue;
            }
            if (b == 0)
                break;
            if (b == 1)
                return;
            if (x + b > clipr) {
                n = (uint8_t)(clipr - x + 1);
                for (i = 0; i < n; i++)
                    page[x++] = *p++;
                p += (int16_t)(b - n);
            } else {
                for (i = 0; i < b; i++)
                    page[x++] = *p++;
            }
            if (b & 1)
                p++;
        }
        row += step;
    }
}

/* The same, mirrored: each row is drawn right to left from column `firstx`. */
static void draw_rows_rtl(WAP *w, WAPPAT *spr, const uint8_t *p, int16_t row, int16_t step,
                          int16_t last, int16_t firstx)
{
    uint8_t *page = w->page1;
    int32_t clipl, clipr, x;
    uint8_t a, b, n, i, whole;

    while (step < 0 ? row >= last : row <= last) {
        row_start(w, spr, row, firstx, &clipl, &clipr, &x);
        for (;;) {
            a = *p++;
            b = *p++;
        handle:
            if (x > clipr) {
                /* right of the clip */
                if (a != 0) {
                    if (x - a < clipr) {
                        a += (uint8_t)(clipr - x);
                        x = clipr;
                        goto handle;
                    }
                    x -= a;
                    continue;
                }
                if (b == 0)
                    break;
                if (b == 1)
                    return;
                if (b == 2) {
                    x -= *p++;
                    p++;
                    continue;
                }
                if (x - b > clipr) {
                    p += b;
                    if (b & 1)
                        p++;
                    x -= b;
                    continue;
                }
                whole = b;
                p += x - clipr;
                b += (uint8_t)(clipr - x);
                x = clipr;
                if (clipr - b < clipl - 1) {
                    /* the same bug as draw_rows_ltr */
                    n = (uint8_t)(x - clipl + 1);
                    for (i = 0; i < n; i++)
                        page[x--] = *p++;
                    p += (int16_t)(whole - n);
                } else {
                    for (i = 0; i < b; i++)
                        page[x--] = *p++;
                }
                if (whole & 1)
                    p++;
                continue;
            }
            if (x < clipl) {
                if (skip_rest_of_row(&p, a, b) == IMAGE_END)
                    return;
                break;
            }
            if (a != 0) {
                n = x - a < clipl ? (uint8_t)(x - clipl + 1) : a;
                for (i = 0; i < n; i++)
                    page[x--] = b;
                continue;
            }
            if (b == 2) {
                x -= *p++;
                p++;
                continue;
            }
            if (b == 0)
                break;
            if (b == 1)
                return;
            if (x - b < clipl) {
                n = (uint8_t)(x - clipl + 1);
                for (i = 0; i < n; i++)
                    page[x--] = *p++;
                p += (int16_t)(b - n);
            } else {
                for (i = 0; i < b; i++)
                    page[x--] = *p++;
            }
            if (b & 1)
                p++;
        }
        row += step;
    }
}

/* 1:179a
 * Draws a sprite into the work page (WAP+2F40) and records the rectangle drawn in spr->f18 to
 * f24 (and f16, the rectangle's first scan line counted from the bottom, for SetDIBitsToDevice).
 * Unless spr->f0a bit 0 is set, the rectangle is then copied to the second page (WAP+2F44).
 * Returns 0 if the sprite is free, has no image or frame, or its frame is past four times the
 * image's frame count; 1 otherwise (spr->f18 is -1 when the sprite was wholly outside its clip). */
int16_t WAP_DrawPat(WAP *w, WAPPAT *spr)
{
    WAPIMAGE *img;
    const uint8_t *p;
    uint16_t frame, nframes, flags;
    int16_t width, height, left, top, right, bottom, row, last;
    int hflip, vflip;
    int32_t off, r, count;

    if (spr->index == -1 || spr->image == 0 || spr->frame == 0)
        return 0;
    img = &w->images[spr->image - 1];
    frame = spr->frame - 1;
    width = img->width;
    height = img->height;
    /* (f02, f04) is the sprite's centre */
    left = spr->x - ((uint16_t)width >> 1) + 1;
    top = spr->y - ((uint16_t)height >> 1) + 1;

    if (spr->clip_left == -1) {
        /* no clip rectangle: the whole view */
        spr->clip_left = 0;
        spr->clip_top = 0;
        spr->clip_right = w->width - 1;
        spr->clip_bottom = w->height - 1;
    }
    right = width + left - 1;
    bottom = height + top - 1;
    if (spr->clip_right < left || spr->clip_bottom < top || right < spr->clip_left || bottom < spr->clip_top) {
        spr->drawn_left = -1;
        return 1;
    }

    /* the flips: bit 2 upside down, bit 4 mirrored, bit 8 or both bits both. Frames past the
     * image's count pick a flip instead: the second set mirrored, the third upside down (both if
     * bit 4 is set), the fourth both */
    flags = spr->draw_flags;
    nframes = img->frame_count;
    if (nframes <= frame) {
        frame -= nframes;
        if (frame < nframes) {
            hflip = 1;
            vflip = 0;
        } else {
            frame -= nframes;
            if (frame < nframes) {
                hflip = (flags & 4) != 0;
                vflip = 1;
            } else {
                frame -= nframes;
                if (frame >= nframes)
                    return 0;
                hflip = 1;
                vflip = 1;
            }
        }
    } else if (flags & 8) {
        hflip = 1;
        vflip = 1;
    } else if (flags & 2) {
        hflip = (flags & 4) != 0;
        vflip = 1;
    } else {
        hflip = (flags & 4) != 0;
        vflip = 0;
    }

    p = img->data + img->frame_offset[frame];
    if (!vflip) {
        /* the stored rows run bottom up: start at the bottom row, skipping those below the clip */
        row = bottom;
        last = top;
        if (spr->clip_top > last)
            last = spr->clip_top;
        while (spr->clip_bottom < row) {
            row--;
            if (skip_row(&p) == IMAGE_END)
                return 1;
        }
        spr->drawn_top = last;
    } else {
        /* upside down: the first stored row is the top one */
        row = top;
        last = bottom;
        if (spr->clip_bottom < last)
            last = spr->clip_bottom;
        while (spr->clip_top > row) {
            row++;
            if (skip_row(&p) == IMAGE_END)
                return 1;
        }
        spr->drawn_top = row;
    }

    /* the rectangle drawn, clipped */
    spr->drawn_left = spr->clip_left < left ? left : spr->clip_left;
    spr->drawn_right = spr->clip_right > right ? right : spr->clip_right;
    spr->drawn_bottom = spr->clip_bottom > bottom ? bottom : spr->clip_bottom;
    spr->drawn_width = spr->drawn_right - spr->drawn_left + 1;
    spr->drawn_height = spr->drawn_bottom - spr->drawn_top + 1;
    spr->drawn_offset = (int32_t)w->row_offset[spr->drawn_top] + spr->drawn_left;
    spr->dib_y = w->height - spr->drawn_height - spr->drawn_top;

    if (hflip)
        draw_rows_rtl(w, spr, p, row, vflip ? 1 : -1, last, right);
    else
        draw_rows_ltr(w, spr, p, row, vflip ? 1 : -1, last, left);

    if (spr->flags & 1)
        return 1;
    /* copy the rectangle to the second page, a row at a time, in whole longs: a long more than
     * the width divided by 4, so up to 4 bytes past its right edge */
    off = spr->drawn_offset;
    r = spr->drawn_top;
    if ((uint32_t)r > (uint32_t)(int32_t)spr->drawn_bottom)
        return 1;
    count = (((uint16_t)spr->drawn_width >> 2) + 1) * 4;
    for (;;) {
        memcpy(w->page2 + off, w->page1 + off, (size_t)count);
        off -= w->stride;
        r++;
        if ((uint32_t)(int32_t)spr->drawn_bottom < (uint32_t)r)
            return 1;
    }
}

/* 1:3c74
 * Sends every rectangle in the list at WAP+4BB2 (WAP+4BAE of them) from the work page to the
 * screen, skipping free entries and those drawn nowhere, and empties the list. Returns how many
 * were sent. */
int16_t WAP_ShowPats(WAP *w)
{
    WAPPAT *d = w->pats;
    uint16_t i;
    int16_t sent = 0;

    for (i = 0; i < w->pat_count; i++, d++) {
        if (d->index == -1 || d->drawn_left == -1)
            continue;
        SetDIBitsToDevice(w->hdc, d->drawn_left + w->view.left, d->drawn_top + w->view.top, d->drawn_width, d->drawn_height,
                          d->drawn_left, d->dib_y, 0, w->height, w->page1, &w->page1_info, DIB_PAL_COLORS);
        sent++;
    }
    w->pat_count = 0;
    return sent;
}
