/* F_tiles.c: WAP engine, 1:92F2 to 1:BF38 of MICRO1.EXE: moving in a room against its tiles, the
 * palette, and the game's save-slot and music code at the end of the segment.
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
int16_t WAP_MoveInRoom(WAP *w, WAPSPRITE *spr, int16_t x, int16_t y);
BOOL WAP_LadderAt(WAP *w, int16_t x, int16_t y, int16_t *outx);
BOOL WAP_OnFloor(WAP *w, WAPSPRITE *spr, int16_t x, int16_t y, int16_t *outy);
uint16_t WAP_GetTile(WAP *w, int16_t tx, int16_t ty);
BOOL WAP_SetTile(WAP *w, int16_t tx, int16_t ty, uint16_t value);
BOOL WAP_DrawUnderTile(WAP *w, int16_t tx, int16_t ty);
void WAP_TileRect(WAP *w, int16_t x, int16_t y, const RECT *tilerect, RECT *out);
BOOL WAP_HitWallRight(WAP *w, WAPSPRITE *spr, int16_t x, int16_t y, int16_t *outx);
BOOL WAP_HitWallLeft(WAP *w, WAPSPRITE *spr, int16_t x, int16_t y, int16_t *outx);
BOOL WAP_HitCeiling(WAP *w, WAPSPRITE *spr, int16_t x, int16_t y, int16_t *outy);
BOOL WAP_ClimbUp(WAP *w, WAPSPRITE *spr, int16_t x, int16_t y, int16_t *outy);
BOOL WAP_ClimbDown(WAP *w, WAPSPRITE *spr, int16_t x, int16_t y, int16_t *outy);
BOOL WAP_OnPlatform(WAP *w, WAPSPRITE *spr, int16_t x, int16_t y, int16_t *outy);
BOOL WAP_InitPal(WAP *w, int16_t arg);
BOOL WAP_LoadPal(WAP *w, LPCSTR path);
BOOL WAP_RealizePal(WAP *w);
BOOL WAP_RestorePal(WAP *w);
BOOL WAP_Remap16(WAP *w);
BOOL WAP_IdentityPal(WAP *w);
BOOL WAP_RemapImages(WAP *w);
BOOL WAP_RemapPage(WAP *w, int16_t page);
BOOL WAP_RemapPages(WAP *w);
BOOL Save_CreateFile(const char *name);
BOOL Save_ReadFile(const char *name);
BOOL Save_WriteFile(const char *name);
int16_t Save_AskSaveSlot(HWND hwnd, HINSTANCE inst);
int16_t Save_AskRestoreSlot(HWND hwnd, HINSTANCE inst);
BOOL DlgSaveGame(HWND dlg, UINT msg, WPARAM wParam, LPARAM lParam);
BOOL DlgRestoreGame(HWND dlg, UINT msg, WPARAM wParam, LPARAM lParam);
BOOL Save_StoreSlot(int16_t slot);
BOOL Save_LoadSlot(int16_t slot);
void Music_Init(HINSTANCE inst, HWND hwnd);
void Music_Done(void);
void Music_Play(const char *file);
void Music_Stop(void);
void Music_Replay(void);
void Music_Pause(void);
void Music_Resume(void);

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
    if (!(w->width > x))
        x = (int16_t)(w->width - 1);
    if (!(w->height > y))
        y = (int16_t)(w->height - 1);
    idx = (uint16_t)((uint16_t)y / w->tile_height * w->map_cols + (uint16_t)x / w->tile_width);
    v = w->rooms[(int)w->room - 1].tile_map[idx];
    return &w->tiles[(int)v - 1];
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
#define GSF_SLOT(n) (g_gsfImage + 2 + (n) * 0x182)

/* --- sprites and tiles -------------------------------------------------------------------------- */

/* 1:92F2
 * Moves a sprite towards (x, y) through the tiles of the current room, by its movement state f70
 * (2 standing, 3 walking, 4 jumping, 5 falling, 6 on a ladder, 7 ducking): blocked by walls and
 * ceilings, landing on floors and platforms, catching ladders. Writes the result to f04, f06.
 * Always returns 1. */
int16_t WAP_MoveInRoom(WAP *w, WAPSPRITE *spr, int16_t x, int16_t y)
{
    int16_t ladderx = spr->x;     /* the original leaves this uninitialized: see F.md (f) */
    int16_t side, floory, jumpend, fally;
    BOOL r;

    spr->move_flags &= ~0x40;              /* not on a platform until 1:AB3E says so */

    /* catching a ladder: f74 bit 0 with the body's top, bit 3 with the point below its feet */
    if (((spr->move_flags & 1) && spr->state != 6 &&
         WAP_LadderAt(w, spr->x, (int16_t)(spr->y - (spr->height >> 1) + spr->body_top + 1), &ladderx)) ||
        ((spr->move_flags & 8) && spr->state != 6 &&
         WAP_LadderAt(w, spr->x, (int16_t)(spr->y - (spr->height >> 1) + spr->body_bottom + 2), &ladderx))) {
        spr->state = 6;
        spr->x = ladderx;
        return 1;
    }

    if ((spr->move_flags & 0x10) && spr->state == 2) {
        if (!WAP_HitWallRight(w, spr, x, y, &side))
            x = side;
        if (!WAP_HitWallLeft(w, spr, x, y, &side))
            x = side;
        if (WAP_OnFloor(w, spr, x, y, &floory)) {
            spr->state = 7;           /* position not written */
            return 1;
        }
    }

    if (spr->state == 3) {            /* walking */
        if (spr->x < x) {
            r = WAP_HitWallRight(w, spr, x, y, &side);
            if (!r) {
                x = side;
                spr->state = 2;
            }
        } else if (spr->x > x) {
            r = WAP_HitWallLeft(w, spr, x, y, &side);
            if (!r) {
                x = side;
                spr->state = 2;
            }
        }
        if (!WAP_OnFloor(w, spr, x, y, &floory)) {
            spr->state = 5;
            spr->fall_count = 0;
            spr->fall_step = 0;
        }
        if (!WAP_HitCeiling(w, spr, x, y, &floory)) {
            spr->state = 5;
            spr->fall_count = 0;
            spr->fall_step = 0;
            y = floory;
        }
        spr->x = x;
        spr->y = y;
        return 1;
    }

    if (spr->state == 4) {            /* jumping: up by the table f78 (ends at 0xDCBA) or by f7c */
        jumpend = 0;
        spr->jump_count++;
        if (spr->jump_table != NULL) {
            y -= spr->jump_table[spr->jump_step];
            spr->jump_step++;
            if (spr->jump_table[spr->jump_step] == (int16_t)0xdcba)
                jumpend = 1;
        } else {
            y -= spr->jump_rise;
            if (spr->jump_count > spr->jump_len)
                jumpend = 1;
        }
        if (!WAP_HitCeiling(w, spr, spr->x, y, &floory)) {
            y = floory;
            spr->state = 5;
            spr->fall_count = 0;
            spr->fall_step = 0;
        }
        if (spr->x < x) {
            if (!WAP_HitWallRight(w, spr, x, y, &side))
                x = side;
        } else if (spr->x > x) {
            if (!WAP_HitWallLeft(w, spr, x, y, &side))
                x = side;
        }
        if (!WAP_HitCeiling(w, spr, x, y, &floory)) {
            y = floory;
            spr->state = 5;
            spr->fall_count = 0;
            spr->fall_step = 0;
        }
        if (jumpend) {
            spr->state = 5;
            spr->jump_count = 0;
            spr->fall_count = 0;
            spr->fall_step = 0;
        }
    } else if (spr->state == 5) {     /* falling: down by the table f84, or f88 * frames up to f8c */
        spr->fall_count++;
        if (spr->fall_table == NULL) {
            uint16_t fall = (uint16_t)(spr->fall_accel * spr->fall_count);
            y += fall < spr->fall_max ? fall : spr->fall_max;
        } else {
            y += spr->fall_table[spr->fall_step];
            spr->fall_step++;
            if (spr->fall_table[spr->fall_step] == (int16_t)0xdcba)
                spr->fall_step--;
        }
        fally = y;
        if (WAP_OnFloor(w, spr, x, y, &floory) && !(spr->y > floory)) {
            y = floory;
            spr->state = 2;
        }
        if (spr->x < x) {
            if (!WAP_HitWallRight(w, spr, x, y, &side))
                x = side;
        } else if (spr->x > x) {
            if (!WAP_HitWallLeft(w, spr, x, y, &side))
                x = side;
        }
        if (spr->state != 5) {
            if (WAP_OnFloor(w, spr, x, y, &floory)) {
                if (!(spr->y > floory)) {
                    y = floory;
                    spr->state = 2;
                }
            } else {
                y = fally;
                spr->state = 5;
            }
        }
    } else if (spr->state == 6) {     /* on a ladder: only f06 is written */
        if (spr->y >= y)
            WAP_ClimbUp(w, spr, x, y, &floory);
        else
            WAP_ClimbDown(w, spr, x, y, &floory);
        spr->y = floory;
        return 1;
    } else {                        /* standing, ducking and the rest */
        if (!WAP_HitWallRight(w, spr, x, y, &side))
            x = side;
        if (!WAP_HitWallLeft(w, spr, x, y, &side))
            x = side;
        if (WAP_OnFloor(w, spr, x, y, &floory))
            y = floory;
        else
            spr->state = 5;
        if (!WAP_HitCeiling(w, spr, x, y, &floory)) {
            y = floory;
            spr->state = 5;
            spr->fall_count = 0;
            spr->fall_step = 0;
        }
    }
    spr->x = x;
    spr->y = y;
    return 1;
}

/* 1:9886
 * Is there a ladder (tile flag 4, rectangle f0a) at the view pixel (x, y)? If so *outx is the
 * ladder's centre line, unless the tile's ladder rectangle is -1 (all the tile): then 1 and *outx
 * untouched. */
BOOL WAP_LadderAt(WAP *w, int16_t x, int16_t y, int16_t *outx)
{
    uint16_t cellx, celly, idx, v;
    WAPTILE *t;

    if (x < 0)
        x = 0;
    if (y < 0)
        y = 0;
    if (!(w->width > x))
        x = (int16_t)(w->width - 1);
    if (!(w->height > y))
        y = (int16_t)(w->height - 1);
    cellx = (uint16_t)((uint16_t)x / w->tile_width * w->tile_width);
    celly = (uint16_t)((uint16_t)y / w->tile_height * w->tile_height);
    idx = (uint16_t)((uint16_t)y / w->tile_height * w->map_cols + (uint16_t)x / w->tile_width);
    v = w->rooms[(int)w->room - 1].tile_map[idx];
    if ((uint16_t)(v - 1) >= 0x100)
        return 0;
    t = &w->tiles[v - 1];
    if (!(t->flags & 4))
        return 0;
    if (t->ladder.left == -1)
        return 1;
    if ((int16_t)(t->ladder.left + cellx) > x || (int16_t)(t->ladder.right + cellx) < x ||
        (int16_t)(t->ladder.top + celly) > y || (int16_t)(t->ladder.bottom + celly) < y)
        return 0;
    *outx = (int16_t)((uint16_t)(t->ladder.left + t->ladder.right + 2 * cellx) >> 1);
    return 1;
}

/* 1:9990
 * Does the sprite, at (x, y), stand on something? First a platform sprite (1:AB3E), then the tiles
 * under its feet at a quarter of its width in from each side: a solid rectangle (flag 2), or the top
 * of a ladder (flag 4, with no ladder in the tile above). On 1, *outy is the y that puts the sprite
 * on it; otherwise *outy = y. */
BOOL WAP_OnFloor(WAP *w, WAPSPRITE *spr, int16_t x, int16_t y, int16_t *outy)
{
    int16_t px[2];
    int16_t py;
    WAPTILE *t;
    RECT r;
    int i;

    px[0] = (int16_t)(x - (spr->width >> 2) + 1);
    px[1] = (int16_t)((spr->width >> 2) + x - 1);
    py = (int16_t)(y - (spr->height >> 1) + spr->body_bottom + 1 + 1);     /* just under the body's bottom */
    *outy = y;
    if (WAP_OnPlatform(w, spr, x, y, outy))
        return 1;
    for (i = 0; i < 2; i++) {
        t = tile_at(w, px[i], py);
        if (t->flags & 2) {
            WAP_TileRect(w, px[i], py, &t->solid, &r);
            if (IN_RECT(r, px[i], py))
                goto found;
        }
        if (t->flags & 4) {
            WAP_TileRect(w, px[i], py, &t->ladder, &r);
            if (IN_RECT(r, px[i], py) &&
                !(tile_at(w, px[i], (int16_t)(py - w->tile_height))->flags & 4))
                goto found;
        }
    }
    return 0;
found:
    *outy = (int16_t)(r.top - (spr->height >> 1) - 1);
    return 1;
}

/* 1:9D7E
 * The current room's map entry at tile (tx, ty), clamped into the map. */
uint16_t WAP_GetTile(WAP *w, int16_t tx, int16_t ty)
{
    if (tx < 0)
        tx = 0;
    if (ty < 0)
        ty = 0;
    if (!(w->map_cols > (uint16_t)tx))
        tx = (int16_t)(w->map_cols - 1);
    if (!(w->map_rows > (uint16_t)ty))
        ty = (int16_t)(w->map_rows - 1);
    return w->rooms[(int)w->room - 1].tile_map[(uint16_t)(w->map_cols * (uint16_t)ty + tx)];
}

/* 1:9DEA
 * Changes the current room's map entry at tile (tx, ty) and adds a pattern that draws it (over the
 * linked room's tile, 1:9EDE, when the room has one). Returns 0 when the pattern list is full. */
BOOL WAP_SetTile(WAP *w, int16_t tx, int16_t ty, uint16_t value)
{
    uint16_t idx;
    int r;
    int16_t image;
    WAPPAT *pat;

    if (tx < 0)
        tx = 0;
    if (ty < 0)
        ty = 0;
    if (!(w->map_cols > (uint16_t)tx))
        tx = (int16_t)(w->map_cols - 1);
    if (!(w->map_rows > (uint16_t)ty))
        ty = (int16_t)(w->map_rows - 1);
    idx = (uint16_t)(w->map_cols * (uint16_t)ty + tx);
    r = (int)w->room - 1;
    if (w->rooms[r].under_room != 0)
        WAP_DrawUnderTile(w, tx, ty);
    image = w->rooms[r].tile_image;
    w->rooms[r].tile_map[idx] = value;
    pat = WAP_AddPat(w, (int16_t)((w->tile_width >> 1) + w->tile_width * (uint16_t)tx - 1),
                     (int16_t)((w->tile_height >> 1) + w->tile_height * (uint16_t)ty - 1), image,
                     (int16_t)value);
    if (pat == NULL)
        return 0;
    pat->draw_flags |= 1;
    return 1;
}

/* 1:9EDE
 * Adds a pattern for tile (tx, ty) of the current room's linked room (f0c), the layer under it.
 * Returns 0 when there is none or the pattern list is full. */
BOOL WAP_DrawUnderTile(WAP *w, int16_t tx, int16_t ty)
{
    uint16_t idx, link;
    WAPROOM *room;
    WAPPAT *pat;

    if (tx < 0)
        tx = 0;
    if (ty < 0)
        ty = 0;
    if (!(w->map_cols > (uint16_t)tx))
        tx = (int16_t)(w->map_cols - 1);
    if (!(w->map_rows > (uint16_t)ty))
        ty = (int16_t)(w->map_rows - 1);
    idx = (uint16_t)(w->map_cols * (uint16_t)ty + tx);
    link = w->rooms[(int)w->room - 1].under_room;
    if (link == 0)
        return 0;
    room = &w->rooms[link - 1];
    pat = WAP_AddPat(w, (int16_t)((w->tile_width >> 1) + w->tile_width * (uint16_t)tx - 1),
                     (int16_t)((w->tile_height >> 1) + w->tile_height * (uint16_t)ty - 1), room->tile_image,
                     (int16_t)room->tile_map[idx]);
    if (pat == NULL)
        return 0;
    pat->flags |= 1;
    pat->draw_flags |= 1;
    return 1;
}

/* 1:9FC6
 * A tile's rectangle in view pixels: tilerect (relative to the tile, left -1: the whole tile) moved
 * to the tile that holds (x, y). */
void WAP_TileRect(WAP *w, int16_t x, int16_t y, const RECT *tilerect, RECT *out)
{
    int16_t cx = (int16_t)((uint16_t)x / w->tile_width * w->tile_width);
    int16_t cy = (int16_t)((uint16_t)y / w->tile_height * w->tile_height);

    if (tilerect->left == -1) {
        out->left = cx;
        out->right = (int16_t)(w->tile_width + cx - 1);
        out->top = cy;
        out->bottom = (int16_t)(cy + w->tile_height - 1);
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
BOOL WAP_HitWallRight(WAP *w, WAPSPRITE *spr, int16_t x, int16_t y, int16_t *outx)
{
    int16_t top = (int16_t)(y - (spr->height >> 1) + spr->body_top + 1);
    int16_t bottom = (int16_t)(top - spr->body_top + spr->body_bottom);
    int16_t px = (int16_t)((spr->width >> 1) - spr->width + spr->body_right + x);
    int16_t row = bottom;
    int last = 0;
    WAPTILE *t;
    RECT r;

    if (bottom >= top) {
        do {
            t = tile_at(w, px, row);
            if ((t->flags & 2) && !(t->flags & 0x40)) {
                WAP_TileRect(w, px, row, &t->solid, &r);
                if (bottom >= r.top && top <= r.bottom && r.left <= px && r.right >= px) {
                    *outx = (int16_t)(r.left - (spr->width >> 1) - 1);
                    return 0;
                }
            }
            row = (int16_t)(row - w->tile_height);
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
BOOL WAP_HitWallLeft(WAP *w, WAPSPRITE *spr, int16_t x, int16_t y, int16_t *outx)
{
    int16_t top = (int16_t)(y - (spr->height >> 1) + spr->body_top + 1);
    int16_t bottom = (int16_t)(top - spr->body_top + spr->body_bottom);
    int16_t px = (int16_t)(spr->body_left - (spr->width >> 1) + x);
    int16_t row = bottom;
    int last = 0;
    WAPTILE *t;
    RECT r;

    if (bottom >= top) {
        do {
            t = tile_at(w, px, row);
            if ((t->flags & 2) && !(t->flags & 0x40)) {
                WAP_TileRect(w, px, row, &t->solid, &r);
                if (bottom >= r.top && top <= r.bottom && r.left <= px && r.right >= px) {
                    *outx = (int16_t)((spr->width >> 1) + r.right + 1);
                    return 0;
                }
            }
            row = (int16_t)(row - w->tile_height);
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
BOOL WAP_HitCeiling(WAP *w, WAPSPRITE *spr, int16_t x, int16_t y, int16_t *outy)
{
    int16_t px[2];
    int16_t py;
    WAPTILE *t;
    RECT r;
    int i;

    px[0] = (int16_t)(x - (spr->width >> 2));
    px[1] = (int16_t)((spr->width >> 2) + x);
    py = (int16_t)(y - (spr->height >> 1) + spr->body_top + 1 - 1);
    *outy = y;
    for (i = 0; i < 2; i++) {
        t = tile_at(w, px[i], py);
        if ((t->flags & 2) && !(t->flags & 0x40)) {
            WAP_TileRect(w, px[i], py, &t->solid, &r);
            if (IN_RECT(r, px[i], py)) {
                *outy = (int16_t)((spr->height >> 1) + r.bottom);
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
BOOL WAP_ClimbUp(WAP *w, WAPSPRITE *spr, int16_t x, int16_t y, int16_t *outy)
{
    int16_t py, feet;
    int found = 0;
    WAPTILE *t;
    RECT r, r2;

    *outy = y;
    py = (int16_t)(y - (spr->height >> 1) + spr->body_top + 1);        /* the body's top */
    t = tile_at(w, x, py);
    if (t->flags & 4) {
        WAP_TileRect(w, x, py, &t->ladder, &r);
        if (r.bottom >= py && r.top <= py && r.left <= x && r.right >= x)
            found = 1;
    }
    if (t->flags & 2) {               /* under a solid part: the top is pushed below it */
        WAP_TileRect(w, x, py, &t->solid, &r);
        if (r.bottom >= py && r.top <= py && r.left <= x && r.right >= x)
            py = (int16_t)(r.bottom + 1);
    }
    py = (int16_t)(py + spr->height - 1);                           /* down to the feet */
    t = tile_at(w, x, py);
    if (t->flags & 4) {
        WAP_TileRect(w, x, py, &t->ladder, &r);
        feet = py;
        if (r.bottom >= py && r.top <= py && r.left <= x && r.right >= x) {
            found = 1;
        } else if (r.top > py && r.left <= x && r.right >= x) {
            feet = (int16_t)(r.top - 1);
            spr->state = 2;
            found = 1;
        }
    } else {
        feet = py;
        /* the tile under the feet; the rectangle is placed with feet, not feet + tile height */
        t = tile_at(w, x, (int16_t)(w->tile_height + feet));
        if (t->flags & 4) {
            WAP_TileRect(w, x, feet, &t->ladder, &r2);
            if (r2.left <= x && r2.right >= x) {
                feet = (int16_t)(w->tile_height + r2.top - 1);
                spr->state = 2;
                found = 1;
            }
        }
    }
    if (!found)
        spr->state = 5;
    else
        *outy = (int16_t)(feet - (spr->height >> 1));
    return 1;
}

/* 1:A8B0
 * Climbing down a ladder to (x, y): on the ladder while a ladder rectangle is at the body's top or
 * feet; feet reaching a solid top stand on it (f70 = 2); otherwise it falls (f70 = 5, *outy = y).
 * Returns 1. */
BOOL WAP_ClimbDown(WAP *w, WAPSPRITE *spr, int16_t x, int16_t y, int16_t *outy)
{
    int16_t py;
    int found = 0, on;
    WAPTILE *t;
    RECT r;

    *outy = y;
    py = (int16_t)(y - (spr->height >> 1) + spr->body_top + 1);        /* the body's top */
    t = tile_at(w, x, py);
    if (t->flags & 4) {
        WAP_TileRect(w, x, py, &t->ladder, &r);
        if (py <= r.bottom && py >= r.top && r.left <= x && r.right >= x)
            found = 1;
    }
    py = (int16_t)(py + spr->height - 1);                           /* the feet */
    t = tile_at(w, x, py);
    on = 0;
    if (t->flags & 4) {
        WAP_TileRect(w, x, py, &t->ladder, &r);
        on = py <= r.bottom && py >= r.top && r.left <= x && r.right >= x;
    }
    if (on) {
        found = 1;
    } else if (t->flags & 2) {
        WAP_TileRect(w, x, py, &t->solid, &r);
        if (py >= r.top && r.left <= x && r.right >= x) {
            py = (int16_t)(r.top - 1);
            spr->state = 2;
            found = 1;
        }
    }
    if (!found)
        spr->state = 5;
    else
        *outy = (int16_t)(py - (spr->height >> 1));
    return 1;
}

/* 1:AB3E
 * Does the sprite, at (x, y), stand on a platform: a live sprite of class 0 or 2 with f1c bit 6
 * whose box (fc2..fc8) holds x and overlaps the body, with its top not above the sprite's y? Then
 * the two are linked (spr->f96 the platform, platform->f92 the rider, spr->f74 bit 6), *outy is the
 * y on top of it and 1 is returned. Every other platform tested loses its rider (f92 = NULL). */
BOOL WAP_OnPlatform(WAP *w, WAPSPRITE *spr, int16_t x, int16_t y, int16_t *outy)
{
    int16_t top, bottom, pl, pt, v;
    WAPSPRITE *p = NULL;
    uint16_t i, count;
    int cls;

    *outy = y;
    top = (int16_t)(y - (spr->height >> 1) + spr->body_top + 1);
    bottom = (int16_t)(top - spr->body_top + spr->body_bottom + 1);
    for (cls = 0; cls < 2; cls++) {
        if (cls == 0) {
            p = w->class2_sprites;
            count = w->class2_size;
        } else {
            p = w->class3_sprites;
            count = w->class3_size;
        }
        for (i = 0; i < count; i++, p++) {
            if (p->id == -1 || !(p->flags & 0x40))
                continue;
            pl = (int16_t)(p->x - (p->width >> 1) + 1);
            pt = (int16_t)(p->y - (p->height >> 1) + 1);
            if ((int16_t)(pl + p->box_left) <= x && (int16_t)(p->box_right + pl) >= x &&
                (int16_t)(p->box_top + pt) <= bottom && (int16_t)(p->box_bottom + pt) >= top) {
                v = (int16_t)(pt + p->box_top - (spr->height >> 1) - 1);
                if (v >= spr->y) {
                    spr->platform = p;
                    p->f92 = spr;
                    spr->move_flags |= 0x40;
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
        w->pal_device = 1;
    else
        w->pal_device = 0;
    ReleaseDC(NULL, dc);
    w->palette = NULL;
    w->old_palette = NULL;
    w->orig_palette = NULL;
    w->f861a = arg;
    w->logpal.palNumEntries = 0x100;
    w->logpal.palVersion = 0x300;
    for (i = 0; i < 0x100; i++)
        w->remap[i] = (uint8_t)i;
    return 1;
}

/* 1:ADBC
 * Loads the palette: the first 0x400 bytes of the file (256 PALETTEENTRYs, MICRO1.IMG) into the
 * LOGPALETTE; on a palette device it becomes the current palette, selected and realized. The
 * previous palette is kept in f8616, not deleted. */
BOOL WAP_LoadPal(WAP *w, LPCSTR path)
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
    n = _lread(f, w->logpal.palPalEntry, 0x400);
    _lclose(f);
    f = HFILE_ERROR;
    if (n != 0x400)
        goto fail;
    if (w->pal_device) {
        w->old_palette = w->palette;
        w->palette = CreatePalette(&w->logpal);
        if (w->palette == NULL)
            goto fail;
        old = SelectPalette(w->hdc, w->palette, FALSE);
        if (old == NULL)
            goto fail;
        if (w->orig_palette == NULL)
            w->orig_palette = old;
        if ((int16_t)RealizePalette(w->hdc) > 0)
            SendMessage(HWND_BROADCAST, WM_PALETTECHANGED, (WPARAM)(uintptr_t)w->hwnd, 0);
    }
    return 1;
fail:
    if (f != HFILE_ERROR)
        _lclose(f);
    return 0;
}

/* 1:AEB0
 * Selects and realizes the current palette again (on activation, after a dialog). */
BOOL WAP_RealizePal(WAP *w)
{
    HPALETTE old;

    if (w == NULL || !w->pal_device)
        return 0;
    old = SelectPalette(w->hdc, w->palette, FALSE);
    if (old == NULL)
        return 0;
    if (w->orig_palette == NULL)
        w->orig_palette = old;
    if ((int16_t)RealizePalette(w->hdc) > 0)
        SendMessage(HWND_BROADCAST, WM_PALETTECHANGED, (WPARAM)(uintptr_t)w->hwnd, 0);
    return 1;
}

/* 1:AF24
 * Puts the original palette back and deletes the game's. */
BOOL WAP_RestorePal(WAP *w)
{
    if (w == NULL || !w->pal_device)
        return 0;
    SelectPalette(w->hdc, w->orig_palette, FALSE);
    if ((int16_t)RealizePalette(w->hdc) > 0)
        SendMessage(HWND_BROADCAST, WM_PALETTECHANGED, (WPARAM)(uintptr_t)w->hwnd, 0);
    DeleteObject(w->palette);
    return 1;
}

/* 1:AF8E
 * The remap table for a 16-colour display: each palette entry rounded to the nearest of the 16
 * standard VGA colours (greys near C0C0C0 to it), remap[i] its palette index. */
BOOL WAP_Remap16(WAP *w)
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
        c[0] = w->logpal.palPalEntry[i].peRed;
        c[1] = w->logpal.palPalEntry[i].peGreen;
        c[2] = w->logpal.palPalEntry[i].peBlue;
        if (abs(c[0] - 0xc0) < 0x10 && abs(c[1] - 0xc0) < 0x10 && abs(c[2] - 0xc0) < 0x10) {
            c[0] = c[1] = c[2] = 0xc0;
        } else {
            for (k = 0; k < 3; k++)
                c[k] = c[k] > 0xc0 ? 0xff : c[k] > 0x60 ? 0x80 : 0;
        }
        for (j = 0; j < 16; j++)
            if (c[0] == vga[j][0] && c[1] == vga[j][1] && c[2] == vga[j][2])
                idx = vga[j][3];
        w->remap[i] = idx;
    }
    return 1;
}

/* 1:B1D4
 * The identity palette (256-colour displays): the system palette with the static colours kept and
 * the rest PC_NOCOLLAPSE; remap[i] the index nearest the game's colour i, f1d12 the new palette's
 * entries. It replaces the current palette. */
BOOL WAP_IdentityPal(WAP *w)
{
    LOGPALETTE lp;
    PALETTEENTRY pe;
    HDC dc;
    HPALETTE pal, old, sel;
    int16_t nstatic, half;
    int i;

    if (w == NULL || !w->pal_device)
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
        w->remap[i] = (uint8_t)GetNearestPaletteIndex(pal,
            (DWORD)w->logpal.palPalEntry[i].peRed | (DWORD)w->logpal.palPalEntry[i].peGreen << 8 |
            (DWORD)w->logpal.palPalEntry[i].peBlue << 16);
    for (i = 0; i < 0x100; i++) {
        GetPaletteEntries(pal, i, 1, &pe);
        w->identity_pal[i] = pe;
    }
    old = w->palette;
    w->palette = pal;
    if (w->pal_device) {
        sel = SelectPalette(w->hdc, w->palette, FALSE);
        if (sel != NULL) {
            if (w->orig_palette == NULL)
                w->orig_palette = sel;
            if ((int16_t)RealizePalette(w->hdc) > 0)
                SendMessage(HWND_BROADCAST, WM_PALETTECHANGED, (WPARAM)(uintptr_t)w->hwnd, 0);
        }
    }
    DeleteObject(old);
    return 1;
}

/* 1:B3CC
 * Every frame of every image goes through the remap table (the frames are RLE8). */
BOOL WAP_RemapImages(WAP *w)
{
    WAPIMAGE *img;
    uint32_t n;
    int k;

    if (w == NULL)
        return 0;
    img = w->images;
    for (k = 0x100; k != 0; k--, img++) {
        if (img->slot == -1 || img->frame_count == 0)
            continue;
        for (n = 0; n < img->frame_count; n++)
            remap_rle8(w->remap, img->data + img->frame_offset[n]);
    }
    return 1;
}

/* 1:B52E
 * Page 1 or 2 goes through the remap table: RLE8 when its BITMAPINFO says so, otherwise its
 * width * height bytes. */
BOOL WAP_RemapPage(WAP *w, int16_t page)
{
    uint8_t *buf;
    BITMAPINFO_PAL *bmi;
    uint32_t n;

    if (w == NULL)
        return 0;
    if (page == 2) {
        buf = w->page2;
        bmi = &w->page2_info;
    } else if (page == 1) {
        buf = w->page1;
        bmi = &w->page1_info;
    } else
        return 0;
    if (bmi->bmiHeader.biCompression == BI_RLE8)
        remap_rle8(w->remap, buf);
    else
        for (n = 0; n < w->page_size; n++)
            buf[n] = w->remap[buf[n]];
    return 1;
}

/* 1:B6A4
 * Both pages through the remap table (1:B52E for page 1, then page 2). */
BOOL WAP_RemapPages(WAP *w)
{
    uint32_t n;

    if (w == NULL)
        return 0;
    if (w->page1_info.bmiHeader.biCompression == BI_RLE8)
        remap_rle8(w->remap, w->page1);
    else
        for (n = 0; n < w->page_size; n++)
            w->page1[n] = w->remap[w->page1[n]];
    if (w->page2_info.bmiHeader.biCompression == BI_RLE8)
        remap_rle8(w->remap, w->page2);
    else
        for (n = 0; n < w->page_size; n++)
            w->page2[n] = w->remap[w->page2[n]];
    return 1;
}

/* --- the saved games file ------------------------------------------------------------------------ */

/* 1:B91E
 * Empties the 10 slots ("(empty)") and writes the saved games file. */
BOOL Save_CreateFile(const char *name)
{
    uint8_t *slot;
    HFILE f;

    for (slot = GSF_SLOT(0); slot < g_gsfImage + GSF_SIZE; slot += 0x182)
        memcpy(slot, "(empty)", 8);
    if (name == NULL)
        return 0;
    f = _lcreat(name, 0);
    if (f == HFILE_ERROR)
        return 0;
    _llseek(f, 0L, SEEK_SET_W16);
    _lwrite(f, g_gsfImage, GSF_SIZE);
    _lclose(f);
    return 1;
}

/* 1:B980
 * Reads the saved games file; 0 if it is missing or short. */
BOOL Save_ReadFile(const char *name)
{
    HFILE f = HFILE_ERROR;
    UINT n;

    if (name != NULL) {
        f = _lopen(name, OF_READ);
        if (f != HFILE_ERROR) {
            n = _lread(f, g_gsfImage, GSF_SIZE);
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
BOOL Save_WriteFile(const char *name)
{
    HFILE f;

    if (name == NULL)
        return 0;
    f = _lcreat(name, 0);
    if (f == HFILE_ERROR)
        return 0;
    _llseek(f, 0L, SEEK_SET_W16);
    _lwrite(f, g_gsfImage, GSF_SIZE);
    _lclose(f);
    return 1;
}

/* 1:BA16
 * The "Save game" dialog: returns the slot picked (1 to 10), 0 for none. */
int16_t Save_AskSaveSlot(HWND hwnd, HINSTANCE inst)
{
    FARPROC proc = MakeProcInstance((FARPROC)DlgSaveGame, inst);

    if (proc == NULL)
        return 0;
    DialogBox(inst, "SAVEGAME", hwnd, (DLGPROC)proc);
    FreeProcInstance(proc);
    return g_saveSlot;
}

/* 1:BA58
 * The "Restore game" dialog: returns the slot picked (1 to 10), 0 for none or an empty slot. */
int16_t Save_AskRestoreSlot(HWND hwnd, HINSTANCE inst)
{
    FARPROC proc = MakeProcInstance((FARPROC)DlgRestoreGame, inst);

    if (proc == NULL)
        return 0;
    DialogBox(inst, "RESTOREGAME", hwnd, (DLGPROC)proc);
    FreeProcInstance(proc);
    /* g_saveSlot 0: the original compares the 8 bytes at DS:1810 (before the slots); 0 either way */
    if (g_saveSlot == 0 || memcmp(GSF_SLOT(g_saveSlot - 1), "(empty)", 8) == 0)
        return 0;
    return g_saveSlot;
}

/* 1:BAC0
 * The "Save game" dialog procedure: edits 0x44C to 0x455 hold the slot names, buttons 0x4B0 to
 * 0x4B9 save to a slot; OK saves to the slot whose edit has the focus. The name typed is kept. */
BOOL DlgSaveGame(HWND dlg, UINT msg, WPARAM wParam, LPARAM lParam)
{
    HWND focus;
    int16_t i;

    (void)lParam;
    switch (msg) {
    case WM_INITDIALOG:
        g_saveSlot = 0;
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
                    g_saveSlot = (int16_t)(i + 1);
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
            g_saveSlot = (int16_t)(wParam - 0x4b0 + 1);
            EndDialog(dlg, 0);
            return 1;
        }
        return 0;
    }
    return 0;
}

/* 1:BBA0
 * The "Restore game" dialog procedure: as 1:BAC0, but nothing is read back from the edits. */
BOOL DlgRestoreGame(HWND dlg, UINT msg, WPARAM wParam, LPARAM lParam)
{
    HWND focus;
    int16_t i;

    (void)lParam;
    switch (msg) {
    case WM_INITDIALOG:
        g_saveSlot = 0;
        for (i = 0; i < 10; i++)
            SetDlgItemText(dlg, 0x44c + i, (LPCSTR)GSF_SLOT(i));
        return 1;
    case WM_COMMAND:
        if (wParam == IDOK) {
            focus = GetFocus();
            for (i = 0; i < 10; i++) {
                if (GetDlgItem(dlg, 0x44c + i) == focus) {
                    g_saveSlot = (int16_t)(i + 1);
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
            g_saveSlot = (int16_t)(wParam - 0x4af);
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
BOOL Save_StoreSlot(int16_t slot)
{
    uint8_t *p;

    slot--;
    if (slot < 0 || slot >= 10)
        return 0;
    p = GSF_SLOT(slot);
    put16(p + 0x80, g_wap->room);
    put16(p + 0x84, (uint16_t)g_jumpLength);
    put16(p + 0x86, (uint16_t)g_powerUp);
    put16(p + 0x88, (uint16_t)g_powerUpFrames);
    put16(p + 0x8a, (uint16_t)g_invulnFrames);
    wap_sprite_pack(p + 0x8c, g_player);      /* the original copies the 0xF6 bytes as they are */
    return 1;
}

/* 1:BC9E
 * Restores the game from slot 1 to 10: the player's sprite (its procedures and tables set up again
 * by 2:6AB8), the globals, then the room is entered afresh. 0 for an empty slot. */
BOOL Save_LoadSlot(int16_t slot)
{
    uint8_t *p;

    slot--;
    if (slot < 0 || slot >= 10)
        return 0;
    p = GSF_SLOT(slot);
    if (memcmp(p, "(empty)", 8) == 0)
        return 0;
    wap_sprite_unpack(g_player, p + 0x8c);    /* the original copies the 0xF6 bytes as they are */
    PlayerInit(g_player);
    g_jumpLength = (int16_t)get16(p + 0x84);
    g_powerUp = (int16_t)get16(p + 0x86);
    g_powerUpFrames = (int16_t)get16(p + 0x88);
    g_invulnFrames = (int16_t)get16(p + 0x8a);
    if (g_fancyWipes)
        WAP_SetWipe(g_wap, 0x63);
    WAP_SetRoom(g_wap, get16(p + 0x80));
    WAP_DelSprites(g_wap, 0x62);
    WAP_SpawnRoomObjects(g_wap);
    return 1;
}

/* --- the music (MCI sequencer, alias CurMusic) --------------------------------------------------- */

/* 1:BD72
 * Music set-up: no music without a MIDI device. */
void Music_Init(HINSTANCE inst, HWND hwnd)
{
    g_musicInst = inst;
    g_musicWnd = hwnd;
    g_musicFile[0] = 0;
    if (midiOutGetNumDevs() == 0) {
        g_midiDevice = 0;
        g_musicOn = 0;
    } else
        g_midiDevice = 1;
}

/* 1:BDA0
 * Closes the music. */
void Music_Done(void)
{
    if (g_midiDevice) {
        mciSendString("close all", NULL, 0, NULL);
        g_musicPauseCount = 0;
    }
}

/* 1:BDBE
 * Plays a MIDI file from the start (MM_MCINOTIFY to g_musicWnd when it ends). */
void Music_Play(const char *file)
{
    char buf[256];

    if (*file == 0 || !g_musicOn || !g_midiDevice)
        return;
    strcpy(g_musicFile, file);
    sprintf(buf, "open %s type sequencer alias CurMusic", file);
    mciSendString("close all", NULL, 0, NULL);
    mciSendString(buf, NULL, 0, NULL);
    mciSendString("play CurMusic from 0 notify", NULL, 0, g_musicWnd);
    g_musicPauseCount = 0;
}

/* 1:BE46
 * Closes the music (as 1:BDA0). */
void Music_Stop(void)
{
    if (g_midiDevice) {
        mciSendString("close all", NULL, 0, NULL);
        g_musicPauseCount = 0;
    }
}

/* 1:BE64
 * Plays the current music again from the start, opening it again if that fails. */
void Music_Replay(void)
{
    char buf[256];

    if (!g_midiDevice || !g_musicOn || g_musicFile[0] == 0)
        return;
    if (LOWORD(mciSendString("play CurMusic from 0 notify", NULL, 0, g_musicWnd)) != 0) {
        snprintf(buf, sizeof buf, "open %s type sequencer alias CurMusic", g_musicFile);
        mciSendString("close all", NULL, 0, NULL);
        mciSendString(buf, NULL, 0, NULL);
        mciSendString("play CurMusic from 0 notify", NULL, 0, g_musicWnd);
    }
    g_musicPauseCount = 0;
}

/* 1:BEE0
 * Pauses the music (nested: g_musicPauseCount counts the pauses). */
void Music_Pause(void)
{
    if (!g_musicOn)
        return;
    if (g_musicPauseCount == 0 && g_musicOn)
        mciSendString("stop CurMusic", NULL, 0, NULL);
    g_musicPauseCount++;
}

/* 1:BF0A
 * Ends a pause; the last one plays the music on. */
void Music_Resume(void)
{
    if (g_musicOn && g_musicPauseCount > 0 && --g_musicPauseCount == 0 && g_musicOn)
        mciSendString("play CurMusic notify", NULL, 0, g_musicWnd);
}
