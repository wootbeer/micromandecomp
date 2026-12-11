/* F_sprites.c: WAP engine, 1:92F2 to 1:BF38 of MICRO1.EXE.
 *
 * Moving a sprite through the room's tiles (walls, floors, ladders, platforms), the palette
 * (WAP_InitPal, loading MICRO1.IMG's palette, the identity palette and the colour remaps), the saved
 * games file MICRO1.GSF with its two dialogs, and the MCI music. See docs/fields/F.md for the fields
 * and the GSF format.
 */
#include "game.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>


/* the functions of this file, in order */
int16_t sub_1_92f2(WAP *w, WAPSPRITE *spr, int16_t x, int16_t y);
BOOL sub_1_9886(WAP *w, int16_t x, int16_t y, int16_t *outx);
BOOL sub_1_9990(WAP *w, WAPSPRITE *spr, int16_t x, int16_t y, int16_t *outy);
uint16_t sub_1_9d7e(WAP *w, int16_t tx, int16_t ty);
BOOL sub_1_9dea(WAP *w, int16_t tx, int16_t ty, uint16_t value);
BOOL sub_1_9ede(WAP *w, int16_t tx, int16_t ty);
void sub_1_9fc6(WAP *w, int16_t x, int16_t y, const RECT *tilerect, RECT *out);
BOOL sub_1_a056(WAP *w, WAPSPRITE *spr, int16_t x, int16_t y, int16_t *outx);
BOOL sub_1_a1dc(WAP *w, WAPSPRITE *spr, int16_t x, int16_t y, int16_t *outx);
BOOL sub_1_a35e(WAP *w, WAPSPRITE *spr, int16_t x, int16_t y, int16_t *outy);
BOOL sub_1_a580(WAP *w, WAPSPRITE *spr, int16_t x, int16_t y, int16_t *outy);
BOOL sub_1_a8b0(WAP *w, WAPSPRITE *spr, int16_t x, int16_t y, int16_t *outy);
BOOL sub_1_ab3e(WAP *w, WAPSPRITE *spr, int16_t x, int16_t y, int16_t *outy);
BOOL WAP_InitPal(WAP *w, int16_t arg);
BOOL sub_1_adbc(WAP *w, LPCSTR path);
BOOL sub_1_aeb0(WAP *w);
BOOL sub_1_af24(WAP *w);
BOOL sub_1_af8e(WAP *w);
BOOL sub_1_b1d4(WAP *w);
BOOL sub_1_b3cc(WAP *w);
BOOL sub_1_b52e(WAP *w, int16_t page);
BOOL sub_1_b6a4(WAP *w);
BOOL sub_1_b91e(const char *name);
BOOL sub_1_b980(const char *name);
BOOL sub_1_b9d2(const char *name);
int16_t sub_1_ba16(HWND hwnd, HINSTANCE inst);
int16_t sub_1_ba58(HWND hwnd, HINSTANCE inst);
BOOL sub_1_bac0(HWND dlg, UINT msg, WPARAM wParam, LPARAM lParam);
BOOL sub_1_bba0(HWND dlg, UINT msg, WPARAM wParam, LPARAM lParam);
BOOL sub_1_bc38(int16_t slot);
BOOL sub_1_bc9e(int16_t slot);
void sub_1_bd72(HINSTANCE inst, HWND hwnd);
void sub_1_bda0(void);
void sub_1_bdbe(const char *file);
void sub_1_be46(void);
void sub_1_be64(void);
void sub_1_bee0(void);
void sub_1_bf0a(void);

/* --- helpers for code the original repeats inline -------------------------------------------- */

/* The tile record under the view pixel (x, y): the point is clamped into the view (signed
 * compares), then the current room's map gives the tile number v (1-based) and the record is
 * f4fca[v - 1]. A map entry of 0 reads the 0x18 bytes before f4fca, as the original does. */
static WAPTILE *tile_at(WAP *w, int16_t x, int16_t y)
{
    uint16_t idx;
    uint16_t v;

    if (x < 0)
        x = 0;
    if (y < 0)
        y = 0;
    if (!(w->f261e > x))
        x = (int16_t)(w->f261e - 1);
    if (!(w->f2620 > y))
        y = (int16_t)(w->f2620 - 1);
    idx = (uint16_t)((uint16_t)y / w->f4bbc * w->f4bc6 + (uint16_t)x / w->f4bbe);
    v = w->rooms[(int)w->f4bba - 1].f14[idx];
    return &w->f4fca[(int)v - 1];
}

/* (x, y) inside r, edges included */
#define IN_RECT(r, x, y) ((r).left <= (x) && (r).right >= (x) && (r).top <= (y) && (r).bottom >= (y))

/* An RLE8 bitmap's pixels go through the colour remap table, in place: a count byte and a colour
 * (a run), or 0 and an escape: 0 end of line, 1 end of bitmap, 2 delta (2 bytes follow), n >= 3
 * n literal pixels padded to a word. */
static void remap_rle8(const uint8_t *remap, uint8_t *p)
{
    uint8_t count, v, n;

    for (;;) {
        count = *p++;
        v = *p;
        if (count != 0) {
            *p++ = remap[v];
            continue;
        }
        p++;
        switch (v) {
        case 0:
            break;
        case 1:
            return;
        case 2:
            p += 2;
            break;
        default:
            for (n = v; n != 0; n--, p++)
                *p = remap[*p];
            if (v & 1)
                p++;
            break;
        }
    }
}

/* little-endian words in the saved games file image */
static void put16(uint8_t *p, uint16_t v)
{
    p[0] = (uint8_t)v;
    p[1] = (uint8_t)(v >> 8);
}

static uint16_t get16(const uint8_t *p)
{
    return (uint16_t)(p[0] | p[1] << 8);
}

/* MICRO1.GSF: a word, then 10 slots of 0x182 bytes; a slot starts with its name */
#define GSF_SIZE 0xf16
#define GSF_SLOT(n) (g_1990 + 2 + (n) * 0x182)

/* --- sprites and tiles -------------------------------------------------------------------------- */

/* 1:92F2
 * Moves a sprite towards (x, y) through the tiles of the current room, by its movement state f70
 * (2 standing, 3 walking, 4 jumping, 5 falling, 6 on a ladder, 7 ducking): blocked by walls and
 * ceilings, landing on floors and platforms, catching ladders. Writes the result to f04, f06.
 * Always returns 1. */
int16_t sub_1_92f2(WAP *w, WAPSPRITE *spr, int16_t x, int16_t y)
{
    int16_t ladderx = spr->f04;     /* the original leaves this uninitialized: see F.md (f) */
    int16_t side, floory, jumpend, fally;
    BOOL r;

    spr->f74 &= ~0x40;              /* not on a platform until 1:AB3E says so */

    /* catching a ladder: f74 bit 0 with the body's top, bit 3 with the point below its feet */
    if (((spr->f74 & 1) && spr->f70 != 6 &&
         sub_1_9886(w, spr->f04, (int16_t)(spr->f06 - (spr->f12 >> 1) + spr->fcc + 1), &ladderx)) ||
        ((spr->f74 & 8) && spr->f70 != 6 &&
         sub_1_9886(w, spr->f04, (int16_t)(spr->f06 - (spr->f12 >> 1) + spr->fd0 + 2), &ladderx))) {
        spr->f70 = 6;
        spr->f04 = ladderx;
        return 1;
    }

    if ((spr->f74 & 0x10) && spr->f70 == 2) {
        if (!sub_1_a056(w, spr, x, y, &side))
            x = side;
        if (!sub_1_a1dc(w, spr, x, y, &side))
            x = side;
        if (sub_1_9990(w, spr, x, y, &floory)) {
            spr->f70 = 7;           /* position not written */
            return 1;
        }
    }

    if (spr->f70 == 3) {            /* walking */
        if (spr->f04 < x) {
            r = sub_1_a056(w, spr, x, y, &side);
            if (!r) {
                x = side;
                spr->f70 = 2;
            }
        } else if (spr->f04 > x) {
            r = sub_1_a1dc(w, spr, x, y, &side);
            if (!r) {
                x = side;
                spr->f70 = 2;
            }
        }
        if (!sub_1_9990(w, spr, x, y, &floory)) {
            spr->f70 = 5;
            spr->f8a = 0;
            spr->f82 = 0;
        }
        if (!sub_1_a35e(w, spr, x, y, &floory)) {
            spr->f70 = 5;
            spr->f8a = 0;
            spr->f82 = 0;
            y = floory;
        }
        spr->f04 = x;
        spr->f06 = y;
        return 1;
    }

    if (spr->f70 == 4) {            /* jumping: up by the table f78 (ends at 0xDCBA) or by f7c */
        jumpend = 0;
        spr->f7e++;
        if (spr->f78 != NULL) {
            y -= spr->f78[spr->f76];
            spr->f76++;
            if (spr->f78[spr->f76] == (int16_t)0xdcba)
                jumpend = 1;
        } else {
            y -= spr->f7c;
            if (spr->f7e > spr->f80)
                jumpend = 1;
        }
        if (!sub_1_a35e(w, spr, spr->f04, y, &floory)) {
            y = floory;
            spr->f70 = 5;
            spr->f8a = 0;
            spr->f82 = 0;
        }
        if (spr->f04 < x) {
            if (!sub_1_a056(w, spr, x, y, &side))
                x = side;
        } else if (spr->f04 > x) {
            if (!sub_1_a1dc(w, spr, x, y, &side))
                x = side;
        }
        if (!sub_1_a35e(w, spr, x, y, &floory)) {
            y = floory;
            spr->f70 = 5;
            spr->f8a = 0;
            spr->f82 = 0;
        }
        if (jumpend) {
            spr->f70 = 5;
            spr->f7e = 0;
            spr->f8a = 0;
            spr->f82 = 0;
        }
    } else if (spr->f70 == 5) {     /* falling: down by the table f84, or f88 * frames up to f8c */
        spr->f8a++;
        if (spr->f84 == NULL) {
            uint16_t fall = (uint16_t)(spr->f88 * spr->f8a);
            y += fall < spr->f8c ? fall : spr->f8c;
        } else {
            y += spr->f84[spr->f82];
            spr->f82++;
            if (spr->f84[spr->f82] == (int16_t)0xdcba)
                spr->f82--;
        }
        fally = y;
        if (sub_1_9990(w, spr, x, y, &floory) && !(spr->f06 > floory)) {
            y = floory;
            spr->f70 = 2;
        }
        if (spr->f04 < x) {
            if (!sub_1_a056(w, spr, x, y, &side))
                x = side;
        } else if (spr->f04 > x) {
            if (!sub_1_a1dc(w, spr, x, y, &side))
                x = side;
        }
        if (spr->f70 != 5) {
            if (sub_1_9990(w, spr, x, y, &floory)) {
                if (!(spr->f06 > floory)) {
                    y = floory;
                    spr->f70 = 2;
                }
            } else {
                y = fally;
                spr->f70 = 5;
            }
        }
    } else if (spr->f70 == 6) {     /* on a ladder: only f06 is written */
        if (spr->f06 >= y)
            sub_1_a580(w, spr, x, y, &floory);
        else
            sub_1_a8b0(w, spr, x, y, &floory);
        spr->f06 = floory;
        return 1;
    } else {                        /* standing, ducking and the rest */
        if (!sub_1_a056(w, spr, x, y, &side))
            x = side;
        if (!sub_1_a1dc(w, spr, x, y, &side))
            x = side;
        if (sub_1_9990(w, spr, x, y, &floory))
            y = floory;
        else
            spr->f70 = 5;
        if (!sub_1_a35e(w, spr, x, y, &floory)) {
            y = floory;
            spr->f70 = 5;
            spr->f8a = 0;
            spr->f82 = 0;
        }
    }
    spr->f04 = x;
    spr->f06 = y;
    return 1;
}

/* 1:9886
 * Is there a ladder (tile flag 4, rectangle f0a) at the view pixel (x, y)? If so *outx is the
 * ladder's centre line, unless the tile's ladder rectangle is -1 (all the tile): then 1 and *outx
 * untouched. */
BOOL sub_1_9886(WAP *w, int16_t x, int16_t y, int16_t *outx)
{
    uint16_t cellx, celly, idx, v;
    WAPTILE *t;

    if (x < 0)
        x = 0;
    if (y < 0)
        y = 0;
    if (!(w->f261e > x))
        x = (int16_t)(w->f261e - 1);
    if (!(w->f2620 > y))
        y = (int16_t)(w->f2620 - 1);
    cellx = (uint16_t)((uint16_t)x / w->f4bbe * w->f4bbe);
    celly = (uint16_t)((uint16_t)y / w->f4bbc * w->f4bbc);
    idx = (uint16_t)((uint16_t)y / w->f4bbc * w->f4bc6 + (uint16_t)x / w->f4bbe);
    v = w->rooms[(int)w->f4bba - 1].f14[idx];
    if ((uint16_t)(v - 1) >= 0x100)
        return 0;
    t = &w->f4fca[v - 1];
    if (!(t->f00 & 4))
        return 0;
    if (t->f0a.left == -1)
        return 1;
    if ((int16_t)(t->f0a.left + cellx) > x || (int16_t)(t->f0a.right + cellx) < x ||
        (int16_t)(t->f0a.top + celly) > y || (int16_t)(t->f0a.bottom + celly) < y)
        return 0;
    *outx = (int16_t)((uint16_t)(t->f0a.left + t->f0a.right + 2 * cellx) >> 1);
    return 1;
}

/* 1:9990
 * Does the sprite, at (x, y), stand on something? First a platform sprite (1:AB3E), then the tiles
 * under its feet at a quarter of its width in from each side: a solid rectangle (flag 2), or the top
 * of a ladder (flag 4, with no ladder in the tile above). On 1, *outy is the y that puts the sprite
 * on it; otherwise *outy = y. */
BOOL sub_1_9990(WAP *w, WAPSPRITE *spr, int16_t x, int16_t y, int16_t *outy)
{
    int16_t px[2];
    int16_t py;
    WAPTILE *t;
    RECT r;
    int i;

    px[0] = (int16_t)(x - (spr->f10 >> 2) + 1);
    px[1] = (int16_t)((spr->f10 >> 2) + x - 1);
    py = (int16_t)(y - (spr->f12 >> 1) + spr->fd0 + 1 + 1);     /* just under the body's bottom */
    *outy = y;
    if (sub_1_ab3e(w, spr, x, y, outy))
        return 1;
    for (i = 0; i < 2; i++) {
        t = tile_at(w, px[i], py);
        if (t->f00 & 2) {
            sub_1_9fc6(w, px[i], py, &t->f02, &r);
            if (IN_RECT(r, px[i], py))
                goto found;
        }
        if (t->f00 & 4) {
            sub_1_9fc6(w, px[i], py, &t->f0a, &r);
            if (IN_RECT(r, px[i], py) &&
                !(tile_at(w, px[i], (int16_t)(py - w->f4bbc))->f00 & 4))
                goto found;
        }
    }
    return 0;
found:
    *outy = (int16_t)(r.top - (spr->f12 >> 1) - 1);
    return 1;
}

/* 1:9D7E
 * The current room's map entry at tile (tx, ty), clamped into the map. */
uint16_t sub_1_9d7e(WAP *w, int16_t tx, int16_t ty)
{
    if (tx < 0)
        tx = 0;
    if (ty < 0)
        ty = 0;
    if (!(w->f4bc6 > (uint16_t)tx))
        tx = (int16_t)(w->f4bc6 - 1);
    if (!(w->f4bc4 > (uint16_t)ty))
        ty = (int16_t)(w->f4bc4 - 1);
    return w->rooms[(int)w->f4bba - 1].f14[(uint16_t)(w->f4bc6 * (uint16_t)ty + tx)];
}

/* 1:9DEA
 * Changes the current room's map entry at tile (tx, ty) and adds a pattern that draws it (over the
 * linked room's tile, 1:9EDE, when the room has one). Returns 0 when the pattern list is full. */
BOOL sub_1_9dea(WAP *w, int16_t tx, int16_t ty, uint16_t value)
{
    uint16_t idx;
    int r;
    int16_t image;
    WAPPAT *pat;

    if (tx < 0)
        tx = 0;
    if (ty < 0)
        ty = 0;
    if (!(w->f4bc6 > (uint16_t)tx))
        tx = (int16_t)(w->f4bc6 - 1);
    if (!(w->f4bc4 > (uint16_t)ty))
        ty = (int16_t)(w->f4bc4 - 1);
    idx = (uint16_t)(w->f4bc6 * (uint16_t)ty + tx);
    r = (int)w->f4bba - 1;
    if (w->rooms[r].f0c != 0)
        sub_1_9ede(w, tx, ty);
    image = w->rooms[r].f02;
    w->rooms[r].f14[idx] = value;
    pat = sub_1_1226(w, (int16_t)((w->f4bbe >> 1) + w->f4bbe * (uint16_t)tx - 1),
                     (int16_t)((w->f4bbc >> 1) + w->f4bbc * (uint16_t)ty - 1), image,
                     (int16_t)value);
    if (pat == NULL)
        return 0;
    pat->f0c |= 1;
    return 1;
}

/* 1:9EDE
 * Adds a pattern for tile (tx, ty) of the current room's linked room (f0c), the layer under it.
 * Returns 0 when there is none or the pattern list is full. */
BOOL sub_1_9ede(WAP *w, int16_t tx, int16_t ty)
{
    uint16_t idx, link;
    WAPROOM *room;
    WAPPAT *pat;

    if (tx < 0)
        tx = 0;
    if (ty < 0)
        ty = 0;
    if (!(w->f4bc6 > (uint16_t)tx))
        tx = (int16_t)(w->f4bc6 - 1);
    if (!(w->f4bc4 > (uint16_t)ty))
        ty = (int16_t)(w->f4bc4 - 1);
    idx = (uint16_t)(w->f4bc6 * (uint16_t)ty + tx);
    link = w->rooms[(int)w->f4bba - 1].f0c;
    if (link == 0)
        return 0;
    room = &w->rooms[link - 1];
    pat = sub_1_1226(w, (int16_t)((w->f4bbe >> 1) + w->f4bbe * (uint16_t)tx - 1),
                     (int16_t)((w->f4bbc >> 1) + w->f4bbc * (uint16_t)ty - 1), room->f02,
                     (int16_t)room->f14[idx]);
    if (pat == NULL)
        return 0;
    pat->f0a |= 1;
    pat->f0c |= 1;
    return 1;
}

/* 1:9FC6
 * A tile's rectangle in view pixels: tilerect (relative to the tile, left -1: the whole tile) moved
 * to the tile that holds (x, y). */
void sub_1_9fc6(WAP *w, int16_t x, int16_t y, const RECT *tilerect, RECT *out)
{
    int16_t cx = (int16_t)((uint16_t)x / w->f4bbe * w->f4bbe);
    int16_t cy = (int16_t)((uint16_t)y / w->f4bbc * w->f4bbc);

    if (tilerect->left == -1) {
        out->left = cx;
        out->right = (int16_t)(w->f4bbe + cx - 1);
        out->top = cy;
        out->bottom = (int16_t)(cy + w->f4bbc - 1);
    } else {
        out->left = (int16_t)(cx + tilerect->left);
        out->right = (int16_t)(cx + tilerect->right);
        out->top = (int16_t)(tilerect->top + cy);
        out->bottom = (int16_t)(cy + tilerect->bottom);
    }
}

/* 1:A056
 * Moving right to x: is the body's right side in a wall (flag 2 and not 0x40)? The side is tested
 * from the body's bottom up, a tile height at a time, the top last. On a wall, *outx is the x that
 * puts the sprite against it and 0 is returned; otherwise *outx = x, 1. */
BOOL sub_1_a056(WAP *w, WAPSPRITE *spr, int16_t x, int16_t y, int16_t *outx)
{
    int16_t top = (int16_t)(y - (spr->f12 >> 1) + spr->fcc + 1);
    int16_t bottom = (int16_t)(top - spr->fcc + spr->fd0);
    int16_t px = (int16_t)((spr->f10 >> 1) - spr->f10 + spr->fce + x);
    int16_t row = bottom;
    int last = 0;
    WAPTILE *t;
    RECT r;

    if (bottom >= top) {
        do {
            t = tile_at(w, px, row);
            if ((t->f00 & 2) && !(t->f00 & 0x40)) {
                sub_1_9fc6(w, px, row, &t->f02, &r);
                if (bottom >= r.top && top <= r.bottom && r.left <= px && r.right >= px) {
                    *outx = (int16_t)(r.left - (spr->f10 >> 1) - 1);
                    return 0;
                }
            }
            row = (int16_t)(row - w->f4bbc);
            if (last)
                row = (int16_t)(top - 1);
            else if (top > row) {
                row = top;
                last = 1;
            }
        } while (top <= row);
    }
    *outx = x;
    return 1;
}

/* 1:A1DC
 * The same as 1:A056 for the body's left side, moving left. */
BOOL sub_1_a1dc(WAP *w, WAPSPRITE *spr, int16_t x, int16_t y, int16_t *outx)
{
    int16_t top = (int16_t)(y - (spr->f12 >> 1) + spr->fcc + 1);
    int16_t bottom = (int16_t)(top - spr->fcc + spr->fd0);
    int16_t px = (int16_t)(spr->fca - (spr->f10 >> 1) + x);
    int16_t row = bottom;
    int last = 0;
    WAPTILE *t;
    RECT r;

    if (bottom >= top) {
        do {
            t = tile_at(w, px, row);
            if ((t->f00 & 2) && !(t->f00 & 0x40)) {
                sub_1_9fc6(w, px, row, &t->f02, &r);
                if (bottom >= r.top && top <= r.bottom && r.left <= px && r.right >= px) {
                    *outx = (int16_t)((spr->f10 >> 1) + r.right + 1);
                    return 0;
                }
            }
            row = (int16_t)(row - w->f4bbc);
            if (last)
                row = (int16_t)(top - 1);
            else if (top > row) {
                row = top;
                last = 1;
            }
        } while (top <= row);
    }
    *outx = x;
    return 1;
}

/* 1:A35E
 * Does the sprite's head, at (x, y), hit a ceiling (flag 2 and not 0x40)? Tested just above the
 * body's top, a quarter of the width in from each side. On a hit *outy is the y under the ceiling
 * and 0 is returned; otherwise *outy = y, 1. */
BOOL sub_1_a35e(WAP *w, WAPSPRITE *spr, int16_t x, int16_t y, int16_t *outy)
{
    int16_t px[2];
    int16_t py;
    WAPTILE *t;
    RECT r;
    int i;

    px[0] = (int16_t)(x - (spr->f10 >> 2));
    px[1] = (int16_t)((spr->f10 >> 2) + x);
    py = (int16_t)(y - (spr->f12 >> 1) + spr->fcc + 1 - 1);
    *outy = y;
    for (i = 0; i < 2; i++) {
        t = tile_at(w, px[i], py);
        if ((t->f00 & 2) && !(t->f00 & 0x40)) {
            sub_1_9fc6(w, px[i], py, &t->f02, &r);
            if (IN_RECT(r, px[i], py)) {
                *outy = (int16_t)((spr->f12 >> 1) + r.bottom);
                return 0;
            }
        }
    }
    return 1;
}

/* 1:A580
 * Climbing up a ladder to (x, y). The sprite stays on the ladder (*outy set) while a ladder
 * rectangle is at its top or at its feet, or a ladder top is just under its feet (then it stands:
 * f70 = 2); off the ladder it falls (f70 = 5, *outy = y). Returns 1. */
BOOL sub_1_a580(WAP *w, WAPSPRITE *spr, int16_t x, int16_t y, int16_t *outy)
{
    int16_t py, feet;
    int found = 0;
    WAPTILE *t;
    RECT r, r2;

    *outy = y;
    py = (int16_t)(y - (spr->f12 >> 1) + spr->fcc + 1);        /* the body's top */
    t = tile_at(w, x, py);
    if (t->f00 & 4) {
        sub_1_9fc6(w, x, py, &t->f0a, &r);
        if (r.bottom >= py && r.top <= py && r.left <= x && r.right >= x)
            found = 1;
    }
    if (t->f00 & 2) {               /* under a solid part: the top is pushed below it */
        sub_1_9fc6(w, x, py, &t->f02, &r);
        if (r.bottom >= py && r.top <= py && r.left <= x && r.right >= x)
            py = (int16_t)(r.bottom + 1);
    }
    py = (int16_t)(py + spr->f12 - 1);                           /* down to the feet */
    t = tile_at(w, x, py);
    if (t->f00 & 4) {
        sub_1_9fc6(w, x, py, &t->f0a, &r);
        feet = py;
        if (r.bottom >= py && r.top <= py && r.left <= x && r.right >= x) {
            found = 1;
        } else if (r.top > py && r.left <= x && r.right >= x) {
            feet = (int16_t)(r.top - 1);
            spr->f70 = 2;
            found = 1;
        }
    } else {
        feet = py;
        /* the tile under the feet; the rectangle is placed with feet, not feet + tile height */
        t = tile_at(w, x, (int16_t)(w->f4bbc + feet));
        if (t->f00 & 4) {
            sub_1_9fc6(w, x, feet, &t->f0a, &r2);
            if (r2.left <= x && r2.right >= x) {
                feet = (int16_t)(w->f4bbc + r2.top - 1);
                spr->f70 = 2;
                found = 1;
            }
        }
    }
    if (!found)
        spr->f70 = 5;
    else
        *outy = (int16_t)(feet - (spr->f12 >> 1));
    return 1;
}

/* 1:A8B0
 * Climbing down a ladder to (x, y): on the ladder while a ladder rectangle is at the body's top or
 * feet; feet reaching a solid top stand on it (f70 = 2); otherwise it falls (f70 = 5, *outy = y).
 * Returns 1. */
BOOL sub_1_a8b0(WAP *w, WAPSPRITE *spr, int16_t x, int16_t y, int16_t *outy)
{
    int16_t py;
    int found = 0, on;
    WAPTILE *t;
    RECT r;

    *outy = y;
    py = (int16_t)(y - (spr->f12 >> 1) + spr->fcc + 1);        /* the body's top */
    t = tile_at(w, x, py);
    if (t->f00 & 4) {
        sub_1_9fc6(w, x, py, &t->f0a, &r);
        if (py <= r.bottom && py >= r.top && r.left <= x && r.right >= x)
            found = 1;
    }
    py = (int16_t)(py + spr->f12 - 1);                           /* the feet */
    t = tile_at(w, x, py);
    on = 0;
    if (t->f00 & 4) {
        sub_1_9fc6(w, x, py, &t->f0a, &r);
        on = py <= r.bottom && py >= r.top && r.left <= x && r.right >= x;
    }
    if (on) {
        found = 1;
    } else if (t->f00 & 2) {
        sub_1_9fc6(w, x, py, &t->f02, &r);
        if (py >= r.top && r.left <= x && r.right >= x) {
            py = (int16_t)(r.top - 1);
            spr->f70 = 2;
            found = 1;
        }
    }
    if (!found)
        spr->f70 = 5;
    else
        *outy = (int16_t)(py - (spr->f12 >> 1));
    return 1;
}

/* 1:AB3E
 * Does the sprite, at (x, y), stand on a platform: a live sprite of class 0 or 2 with f1c bit 6
 * whose box (fc2..fc8) holds x and overlaps the body, with its top not above the sprite's y? Then
 * the two are linked (spr->f96 the platform, platform->f92 the rider, spr->f74 bit 6), *outy is the
 * y on top of it and 1 is returned. Every other platform tested loses its rider (f92 = NULL). */
BOOL sub_1_ab3e(WAP *w, WAPSPRITE *spr, int16_t x, int16_t y, int16_t *outy)
{
    int16_t top, bottom, pl, pt, v;
    WAPSPRITE *p = NULL;
    uint16_t i, count;
    int cls;

    *outy = y;
    top = (int16_t)(y - (spr->f12 >> 1) + spr->fcc + 1);
    bottom = (int16_t)(top - spr->fcc + spr->fd0 + 1);
    for (cls = 0; cls < 2; cls++) {
        if (cls == 0) {
            p = w->f85f0;
            count = w->f85cc;
        } else {
            p = w->f85f8;
            count = w->f85d0;
        }
        for (i = 0; i < count; i++, p++) {
            if (p->f00 == -1 || !(p->f1c & 0x40))
                continue;
            pl = (int16_t)(p->f04 - (p->f10 >> 1) + 1);
            pt = (int16_t)(p->f06 - (p->f12 >> 1) + 1);
            if ((int16_t)(pl + p->fc2) <= x && (int16_t)(p->fc6 + pl) >= x &&
                (int16_t)(p->fc4 + pt) <= bottom && (int16_t)(p->fc8 + pt) >= top) {
                v = (int16_t)(pt + p->fc4 - (spr->f12 >> 1) - 1);
                if (v >= spr->f06) {
                    spr->f96 = p;
                    p->f92 = spr;
                    spr->f74 |= 0x40;
                    *outy = v;
                    return 1;
                }
            }
            p->f92 = NULL;
        }
    }
    return 0;
}

/* --- the palette -------------------------------------------------------------------------------- */

/* 1:AD2A
 * WAP_InitPal: is the screen a palette device; no palettes yet; a 256-entry LOGPALETTE; the remap
 * table the identity. */
BOOL WAP_InitPal(WAP *w, int16_t arg)
{
    HDC dc;
    int i;

    if (w == NULL)
        return 0;
    dc = GetDC(NULL);
    if (GetDeviceCaps(dc, RASTERCAPS) & RC_PALETTE)
        w->f8612 = 1;
    else
        w->f8612 = 0;
    ReleaseDC(NULL, dc);
    w->f8614 = NULL;
    w->f8616 = NULL;
    w->f8618 = NULL;
    w->f861a = arg;
    w->f861c.palNumEntries = 0x100;
    w->f861c.palVersion = 0x300;
    for (i = 0; i < 0x100; i++)
        w->f8e24[i] = (uint8_t)i;
    return 1;
}

/* 1:ADBC
 * Loads the palette: the first 0x400 bytes of the file (256 PALETTEENTRYs, MICRO1.IMG) into the
 * LOGPALETTE; on a palette device it becomes the current palette, selected and realized. The
 * previous palette is kept in f8616, not deleted. */
BOOL sub_1_adbc(WAP *w, LPCSTR path)
{
    HFILE f = HFILE_ERROR;
    UINT n;
    HPALETTE old;

    if (w == NULL || path == NULL)
        goto fail;
    f = _lopen(path, OF_READ);
    if (f == HFILE_ERROR)
        goto fail;
    _llseek(f, 0L, SEEK_SET_W16);
    n = _lread(f, w->f861c.palPalEntry, 0x400);
    _lclose(f);
    f = HFILE_ERROR;
    if (n != 0x400)
        goto fail;
    if (w->f8612) {
        w->f8616 = w->f8614;
        w->f8614 = CreatePalette(&w->f861c);
        if (w->f8614 == NULL)
            goto fail;
        old = SelectPalette(w->f2f3e, w->f8614, FALSE);
        if (old == NULL)
            goto fail;
        if (w->f8618 == NULL)
            w->f8618 = old;
        if ((int16_t)RealizePalette(w->f2f3e) > 0)
            SendMessage(HWND_BROADCAST, WM_PALETTECHANGED, (WPARAM)(uintptr_t)w->f8f26, 0);
    }
    return 1;
fail:
    if (f != HFILE_ERROR)
        _lclose(f);
    return 0;
}

/* 1:AEB0
 * Selects and realizes the current palette again (on activation, after a dialog). */
BOOL sub_1_aeb0(WAP *w)
{
    HPALETTE old;

    if (w == NULL || !w->f8612)
        return 0;
    old = SelectPalette(w->f2f3e, w->f8614, FALSE);
    if (old == NULL)
        return 0;
    if (w->f8618 == NULL)
        w->f8618 = old;
    if ((int16_t)RealizePalette(w->f2f3e) > 0)
        SendMessage(HWND_BROADCAST, WM_PALETTECHANGED, (WPARAM)(uintptr_t)w->f8f26, 0);
    return 1;
}

/* 1:AF24
 * Puts the original palette back and deletes the game's. */
BOOL sub_1_af24(WAP *w)
{
    if (w == NULL || !w->f8612)
        return 0;
    SelectPalette(w->f2f3e, w->f8618, FALSE);
    if ((int16_t)RealizePalette(w->f2f3e) > 0)
        SendMessage(HWND_BROADCAST, WM_PALETTECHANGED, (WPARAM)(uintptr_t)w->f8f26, 0);
    DeleteObject(w->f8614);
    return 1;
}

/* 1:AF8E
 * The remap table for a 16-colour display: each palette entry rounded to the nearest of the 16
 * standard VGA colours (greys near C0C0C0 to it), remap[i] its palette index. */
BOOL sub_1_af8e(WAP *w)
{
    static const uint8_t vga[16][4] = {     /* red, green, blue, index */
        { 0x00, 0x00, 0x00, 0x00 }, { 0x00, 0x00, 0x80, 0x04 }, { 0x00, 0x80, 0x00, 0x02 },
        { 0x00, 0x80, 0x80, 0x06 }, { 0x80, 0x00, 0x00, 0x01 }, { 0x80, 0x00, 0x80, 0x05 },
        { 0x80, 0x80, 0x00, 0x03 }, { 0x80, 0x80, 0x80, 0x0c }, { 0xc0, 0xc0, 0xc0, 0x07 },
        { 0x00, 0x00, 0xff, 0x10 }, { 0x00, 0xff, 0x00, 0x0e }, { 0x00, 0xff, 0xff, 0x12 },
        { 0xff, 0x00, 0x00, 0x0d }, { 0xff, 0x00, 0xff, 0x11 }, { 0xff, 0xff, 0x00, 0x0f },
        { 0xff, 0xff, 0xff, 0x13 },
    };
    uint8_t c[3];
    uint8_t idx = 0;        /* kept from the previous entry when none matches; the original's
                               first value is whatever was on the stack */
    int i, k, j;

    if (w == NULL)
        return 0;
    for (i = 0; i < 0x100; i++) {
        c[0] = w->f861c.palPalEntry[i].peRed;
        c[1] = w->f861c.palPalEntry[i].peGreen;
        c[2] = w->f861c.palPalEntry[i].peBlue;
        if (abs(c[0] - 0xc0) < 0x10 && abs(c[1] - 0xc0) < 0x10 && abs(c[2] - 0xc0) < 0x10) {
            c[0] = c[1] = c[2] = 0xc0;
        } else {
            for (k = 0; k < 3; k++)
                c[k] = c[k] > 0xc0 ? 0xff : c[k] > 0x60 ? 0x80 : 0;
        }
        for (j = 0; j < 16; j++)
            if (c[0] == vga[j][0] && c[1] == vga[j][1] && c[2] == vga[j][2])
                idx = vga[j][3];
        w->f8e24[i] = idx;
    }
    return 1;
}

/* 1:B1D4
 * The identity palette (256-colour displays): the system palette with the static colours kept and
 * the rest PC_NOCOLLAPSE; remap[i] the index nearest the game's colour i, f1d12 the new palette's
 * entries. It replaces the current palette. */
BOOL sub_1_b1d4(WAP *w)
{
    LOGPALETTE lp;
    PALETTEENTRY pe;
    HDC dc;
    HPALETTE pal, old, sel;
    int16_t nstatic, half;
    int i;

    if (w == NULL || !w->f8612)
        return 0;
    dc = GetDC(NULL);
    if (dc == NULL)
        return 0;
    if (GetDeviceCaps(dc, SIZEPALETTE) != 0x100)
        return 0;                   /* the DC is not released: kept */
    if (GetSystemPaletteUse(dc) == SYSPAL_STATIC)
        nstatic = (int16_t)GetDeviceCaps(dc, NUMCOLORS);
    else
        nstatic = 2;
    lp.palVersion = 0x300;
    lp.palNumEntries = 0x100;
    GetSystemPaletteEntries(dc, 0, 0x100, lp.palPalEntry);
    half = (int16_t)(nstatic / 2);
    if ((int16_t)(0x100 - half) > half)
        for (i = half; i < 0x100 - half; i++)
            lp.palPalEntry[i].peFlags = PC_NOCOLLAPSE;
    pal = CreatePalette(&lp);
    ReleaseDC(NULL, dc);
    for (i = 0; i < 0x100; i++)
        w->f8e24[i] = (uint8_t)GetNearestPaletteIndex(pal,
            (DWORD)w->f861c.palPalEntry[i].peRed | (DWORD)w->f861c.palPalEntry[i].peGreen << 8 |
            (DWORD)w->f861c.palPalEntry[i].peBlue << 16);
    for (i = 0; i < 0x100; i++) {
        GetPaletteEntries(pal, i, 1, &pe);
        w->f1d12[i] = pe;
    }
    old = w->f8614;
    w->f8614 = pal;
    if (w->f8612) {
        sel = SelectPalette(w->f2f3e, w->f8614, FALSE);
        if (sel != NULL) {
            if (w->f8618 == NULL)
                w->f8618 = sel;
            if ((int16_t)RealizePalette(w->f2f3e) > 0)
                SendMessage(HWND_BROADCAST, WM_PALETTECHANGED, (WPARAM)(uintptr_t)w->f8f26, 0);
        }
    }
    DeleteObject(old);
    return 1;
}

/* 1:B3CC
 * Every frame of every image goes through the remap table (the frames are RLE8). */
BOOL sub_1_b3cc(WAP *w)
{
    WAPIMAGE *img;
    uint32_t n;
    int k;

    if (w == NULL)
        return 0;
    img = w->images;
    for (k = 0x100; k != 0; k--, img++) {
        if (img->f00 == -1 || img->f02 == 0)
            continue;
        for (n = 0; n < img->f02; n++)
            remap_rle8(w->f8e24, img->f18 + img->f10[n]);
    }
    return 1;
}

/* 1:B52E
 * Page 1 or 2 goes through the remap table: RLE8 when its BITMAPINFO says so, otherwise its
 * width * height bytes. */
BOOL sub_1_b52e(WAP *w, int16_t page)
{
    uint8_t *buf;
    BITMAPINFO_PAL *bmi;
    uint32_t n;

    if (w == NULL)
        return 0;
    if (page == 2) {
        buf = w->f2f44;
        bmi = &w->f3374;
    } else if (page == 1) {
        buf = w->f2f40;
        bmi = &w->f2f48;
    } else
        return 0;
    if (bmi->bmiHeader.biCompression == BI_RLE8)
        remap_rle8(w->f8e24, buf);
    else
        for (n = 0; n < w->f37a8; n++)
            buf[n] = w->f8e24[buf[n]];
    return 1;
}

/* 1:B6A4
 * Both pages through the remap table (1:B52E for page 1, then page 2). */
BOOL sub_1_b6a4(WAP *w)
{
    uint32_t n;

    if (w == NULL)
        return 0;
    if (w->f2f48.bmiHeader.biCompression == BI_RLE8)
        remap_rle8(w->f8e24, w->f2f40);
    else
        for (n = 0; n < w->f37a8; n++)
            w->f2f40[n] = w->f8e24[w->f2f40[n]];
    if (w->f3374.bmiHeader.biCompression == BI_RLE8)
        remap_rle8(w->f8e24, w->f2f44);
    else
        for (n = 0; n < w->f37a8; n++)
            w->f2f44[n] = w->f8e24[w->f2f44[n]];
    return 1;
}

/* --- the saved games file ------------------------------------------------------------------------ */

/* 1:B91E
 * Empties the 10 slots ("(empty)") and writes the saved games file. */
BOOL sub_1_b91e(const char *name)
{
    uint8_t *slot;
    HFILE f;

    for (slot = GSF_SLOT(0); slot < g_1990 + GSF_SIZE; slot += 0x182)
        memcpy(slot, "(empty)", 8);
    if (name == NULL)
        return 0;
    f = _lcreat(name, 0);
    if (f == HFILE_ERROR)
        return 0;
    _llseek(f, 0L, SEEK_SET_W16);
    _lwrite(f, g_1990, GSF_SIZE);
    _lclose(f);
    return 1;
}

/* 1:B980
 * Reads the saved games file; 0 if it is missing or short. */
BOOL sub_1_b980(const char *name)
{
    HFILE f = HFILE_ERROR;
    UINT n;

    if (name != NULL) {
        f = _lopen(name, OF_READ);
        if (f != HFILE_ERROR) {
            n = _lread(f, g_1990, GSF_SIZE);
            _lclose(f);
            if (n >= GSF_SIZE)
                return 1;
        }
    }
    if (f != HFILE_ERROR)
        _lclose(f);                 /* a short file is closed twice: kept */
    return 0;
}

/* 1:B9D2
 * Writes the saved games file. */
BOOL sub_1_b9d2(const char *name)
{
    HFILE f;

    if (name == NULL)
        return 0;
    f = _lcreat(name, 0);
    if (f == HFILE_ERROR)
        return 0;
    _llseek(f, 0L, SEEK_SET_W16);
    _lwrite(f, g_1990, GSF_SIZE);
    _lclose(f);
    return 1;
}

/* 1:BA16
 * The "Save game" dialog: returns the slot picked (1 to 10), 0 for none. */
int16_t sub_1_ba16(HWND hwnd, HINSTANCE inst)
{
    FARPROC proc = MakeProcInstance((FARPROC)sub_1_bac0, inst);

    if (proc == NULL)
        return 0;
    DialogBox(inst, "SAVEGAME", hwnd, (DLGPROC)proc);
    FreeProcInstance(proc);
    return g_29bc;
}

/* 1:BA58
 * The "Restore game" dialog: returns the slot picked (1 to 10), 0 for none or an empty slot. */
int16_t sub_1_ba58(HWND hwnd, HINSTANCE inst)
{
    FARPROC proc = MakeProcInstance((FARPROC)sub_1_bba0, inst);

    if (proc == NULL)
        return 0;
    DialogBox(inst, "RESTOREGAME", hwnd, (DLGPROC)proc);
    FreeProcInstance(proc);
    /* g_29bc 0: the original compares the 8 bytes at DS:1810 (before the slots); 0 either way */
    if (g_29bc == 0 || memcmp(GSF_SLOT(g_29bc - 1), "(empty)", 8) == 0)
        return 0;
    return g_29bc;
}

/* 1:BAC0
 * The "Save game" dialog procedure: edits 0x44C to 0x455 hold the slot names, buttons 0x4B0 to
 * 0x4B9 save to a slot; OK saves to the slot whose edit has the focus. The name typed is kept. */
BOOL sub_1_bac0(HWND dlg, UINT msg, WPARAM wParam, LPARAM lParam)
{
    HWND focus;
    int16_t i;

    (void)lParam;
    switch (msg) {
    case WM_INITDIALOG:
        g_29bc = 0;
        for (i = 0; i < 10; i++)
            SetDlgItemText(dlg, 0x44c + i, (LPCSTR)GSF_SLOT(i));
        SetFocus(dlg);
        return 1;
    case WM_COMMAND:
        if (wParam == IDOK) {
            focus = GetFocus();
            for (i = 0; i < 10; i++) {
                if (GetDlgItem(dlg, 0x44c + i) == focus) {
                    GetDlgItemText(dlg, 0x44c + i, (LPSTR)GSF_SLOT(i), 0x7f);
                    g_29bc = (int16_t)(i + 1);
                    break;
                }
            }
            EndDialog(dlg, 0);
            return 1;
        }
        if (wParam == IDCANCEL) {
            EndDialog(dlg, 0);
            return 1;
        }
        if (wParam >= 0x4b0 && wParam < 0x4ba) {
            GetDlgItemText(dlg, (int)(wParam - 0x4b0 + 0x44c), (LPSTR)GSF_SLOT(wParam - 0x4b0), 0x7f);
            g_29bc = (int16_t)(wParam - 0x4b0 + 1);
            EndDialog(dlg, 0);
            return 1;
        }
        return 0;
    }
    return 0;
}

/* 1:BBA0
 * The "Restore game" dialog procedure: as 1:BAC0, but nothing is read back from the edits. */
BOOL sub_1_bba0(HWND dlg, UINT msg, WPARAM wParam, LPARAM lParam)
{
    HWND focus;
    int16_t i;

    (void)lParam;
    switch (msg) {
    case WM_INITDIALOG:
        g_29bc = 0;
        for (i = 0; i < 10; i++)
            SetDlgItemText(dlg, 0x44c + i, (LPCSTR)GSF_SLOT(i));
        return 1;
    case WM_COMMAND:
        if (wParam == IDOK) {
            focus = GetFocus();
            for (i = 0; i < 10; i++) {
                if (GetDlgItem(dlg, 0x44c + i) == focus) {
                    g_29bc = (int16_t)(i + 1);
                    break;
                }
            }
            EndDialog(dlg, 0);
            return 1;
        }
        if (wParam == IDCANCEL) {
            EndDialog(dlg, 0);
            return 1;
        }
        if (wParam >= 0x4b0 && wParam < 0x4ba) {
            g_29bc = (int16_t)(wParam - 0x4af);
            EndDialog(dlg, 0);
            return 1;
        }
        return 0;
    }
    return 0;
}

/* 1:BC38
 * Saves the game into slot 1 to 10 (in memory; 1:B9D2 writes the file): the room, the jump power,
 * the power-up and its time, and the player's sprite. */
BOOL sub_1_bc38(int16_t slot)
{
    uint8_t *p;

    slot--;
    if (slot < 0 || slot >= 10)
        return 0;
    p = GSF_SLOT(slot);
    put16(p + 0x80, g_29b2->f4bba);
    put16(p + 0x84, (uint16_t)g_29ba);
    put16(p + 0x86, (uint16_t)g_2ea);
    put16(p + 0x88, (uint16_t)g_2ec);
    put16(p + 0x8a, (uint16_t)g_29a6);
    wap_sprite_pack(p + 0x8c, g_29b6);      /* the original copies the 0xF6 bytes as they are */
    return 1;
}

/* 1:BC9E
 * Restores the game from slot 1 to 10: the player's sprite (its procedures and tables set up again
 * by 2:6AB8), the globals, then the room is entered afresh. 0 for an empty slot. */
BOOL sub_1_bc9e(int16_t slot)
{
    uint8_t *p;

    slot--;
    if (slot < 0 || slot >= 10)
        return 0;
    p = GSF_SLOT(slot);
    if (memcmp(p, "(empty)", 8) == 0)
        return 0;
    wap_sprite_unpack(g_29b6, p + 0x8c);    /* the original copies the 0xF6 bytes as they are */
    sub_2_6ab8(g_29b6);
    g_29ba = (int16_t)get16(p + 0x84);
    g_2ea = (int16_t)get16(p + 0x86);
    g_2ec = (int16_t)get16(p + 0x88);
    g_29a6 = (int16_t)get16(p + 0x8a);
    if (g_28e)
        sub_1_11a6(g_29b2, 0x63);
    WAP_SetRoom(g_29b2, get16(p + 0x80));
    WAP_DelSprites(g_29b2, 0x62);
    WAP_SpawnRoomObjects(g_29b2);
    return 1;
}

/* --- the music (MCI sequencer, alias CurMusic) --------------------------------------------------- */

/* 1:BD72
 * Music set-up: no music without a MIDI device. */
void sub_1_bd72(HINSTANCE inst, HWND hwnd)
{
    g_44 = inst;
    g_46 = hwnd;
    g_29c0[0] = 0;
    if (midiOutGetNumDevs() == 0) {
        g_40 = 0;
        g_3e = 0;
    } else
        g_40 = 1;
}

/* 1:BDA0
 * Closes the music. */
void sub_1_bda0(void)
{
    if (g_40) {
        mciSendString("close all", NULL, 0, NULL);
        g_42 = 0;
    }
}

/* 1:BDBE
 * Plays a MIDI file from the start (MM_MCINOTIFY to g_46 when it ends). */
void sub_1_bdbe(const char *file)
{
    char buf[256];

    if (*file == 0 || !g_3e || !g_40)
        return;
    strcpy(g_29c0, file);
    sprintf(buf, "open %s type sequencer alias CurMusic", file);
    mciSendString("close all", NULL, 0, NULL);
    mciSendString(buf, NULL, 0, NULL);
    mciSendString("play CurMusic from 0 notify", NULL, 0, g_46);
    g_42 = 0;
}

/* 1:BE46
 * Closes the music (as 1:BDA0). */
void sub_1_be46(void)
{
    if (g_40) {
        mciSendString("close all", NULL, 0, NULL);
        g_42 = 0;
    }
}

/* 1:BE64
 * Plays the current music again from the start, opening it again if that fails. */
void sub_1_be64(void)
{
    char buf[256];

    if (!g_40 || !g_3e || g_29c0[0] == 0)
        return;
    if (LOWORD(mciSendString("play CurMusic from 0 notify", NULL, 0, g_46)) != 0) {
        sprintf(buf, "open %s type sequencer alias CurMusic", g_29c0);
        mciSendString("close all", NULL, 0, NULL);
        mciSendString(buf, NULL, 0, NULL);
        mciSendString("play CurMusic from 0 notify", NULL, 0, g_46);
    }
    g_42 = 0;
}

/* 1:BEE0
 * Pauses the music (nested: g_42 counts the pauses). */
void sub_1_bee0(void)
{
    if (!g_3e)
        return;
    if (g_42 == 0 && g_3e)
        mciSendString("stop CurMusic", NULL, 0, NULL);
    g_42++;
}

/* 1:BF0A
 * Ends a pause; the last one plays the music on. */
void sub_1_bf0a(void)
{
    if (g_3e && g_42 > 0 && --g_42 == 0 && g_3e)
        mciSendString("play CurMusic notify", NULL, 0, g_46);
}
