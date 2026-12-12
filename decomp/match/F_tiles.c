/* F_tiles.c: the tiles, the palette, the saved games and the music (matching build). See
 * src/wap/F_tiles.c for what each function does. */
#include "mm16.h"
#include <string.h>
#include <stdio.h>
#include <mmsystem.h>
#include <stdlib.h>

/* The saved games file (MICRO1.GSF, g_gsfImage in mm16.h): a word, then 10 slots. */
typedef struct SAVESLOT {
    char name[0x80];
    unsigned room;
    int f82;
    int jump_length;
    int power_up;
    int power_up_frames;
    int invuln_frames;
    WAPSPRITE player;
} SAVESLOT;
typedef struct GSFIMAGE {
    int f00;
    SAVESLOT slots[10];
} GSFIMAGE;
typedef char check_GSFIMAGE[sizeof(GSFIMAGE) == 0xF16 ? 1 : -1];
extern GSFIMAGE g_gsf;              /* = g_gsfImage */
extern char g_fancyWipesB;          /* = g_fancyWipes: this module compares it as a byte */

/* The tile under the view pixel (x0, y0) of the current room (the point clamped into the view):
 * the original repeats this inline, with its own copies of the coordinates. */
#define TILE_AT(t, w, x0, y0) { \
    int ty_ = (y0), tx_ = (x0); \
    if (tx_ < 0) tx_ = 0; \
    if (ty_ < 0) ty_ = 0; \
    if (!((w)->width > tx_)) tx_ = (w)->width - 1; \
    if (!((w)->height > ty_)) ty_ = (w)->height - 1; \
    t = &(w)->tiles[(w)->rooms[(w)->room - 1].tile_map[(unsigned)ty_ / (w)->tile_height * (w)->map_cols + (unsigned)tx_ / (w)->tile_width] - 1]; \
}

/* The same with the clamped coordinates in the function's own tx, ty. */
#define TILE_AT2(t, w, x0, y0) { \
    ty = (y0); tx = (x0); \
    if (tx < 0) tx = 0; \
    if (ty < 0) ty = 0; \
    if (!((w)->width > tx)) tx = (w)->width - 1; \
    if (!((w)->height > ty)) ty = (w)->height - 1; \
    t = &(w)->tiles[(w)->rooms[(w)->room - 1].tile_map[(unsigned)ty / (w)->tile_height * (w)->map_cols + (unsigned)tx / (w)->tile_width] - 1]; \
}

/* TILE_AT2 with tx set first. */
#define TILE_AT2X(t, w, x0, y0) { \
    tx = (x0); ty = (y0); \
    if (tx < 0) tx = 0; \
    if (ty < 0) ty = 0; \
    if (!((w)->width > tx)) tx = (w)->width - 1; \
    if (!((w)->height > ty)) ty = (w)->height - 1; \
    t = &(w)->tiles[(w)->rooms[(w)->room - 1].tile_map[(unsigned)ty / (w)->tile_height * (w)->map_cols + (unsigned)tx / (w)->tile_width] - 1]; \
}

/* differs: state 5 keeps spr->height in fally first (a dead store) and multiplies with mul; from
 * there on the original keeps y in di and x in its parameter slot (this the other way round). */
/* 1:92f2 */
int WAP_MoveInRoom(WAP FAR *w, WAPSPRITE FAR *spr, int x, int y)
{
    int ladderx, side, floory, jumpend, fally;
    BOOL r;
    unsigned fall;

    spr->move_flags &= ~0x40;
    if ((spr->move_flags & 1) && spr->state != 6) {
        int px_ = spr->x, top_ = spr->y - ((unsigned)spr->height >> 1) + spr->body_top + 1;
        if (WAP_LadderAt(w, px_, top_, &ladderx))
            goto ladder;
    }
    if ((spr->move_flags & 8) && spr->state != 6) {
        int px_ = spr->x, top_ = spr->y - ((unsigned)spr->height >> 1) + spr->body_top + 1;
        int bottom_ = top_ - spr->body_top + spr->body_bottom;
        if (WAP_LadderAt(w, px_, bottom_ + 1, &ladderx)) {
ladder:
            spr->state = 6;
            spr->x = ladderx;
            return 1;
        }
    }
    if ((spr->move_flags & 0x10) && spr->state == 2) {
        if (!WAP_HitWallRight(w, spr, x, y, &side))
            x = side;
        if (!WAP_HitWallLeft(w, spr, x, y, &side))
            x = side;
        if (WAP_OnFloor(w, spr, x, y, &floory)) {
            spr->state = 7;
            return 1;
        }
    }
    if (spr->state == 3) {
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
            y = floory;
            spr->state = 5;
            spr->fall_count = 0;
            spr->fall_step = 0;
        }
        spr->x = x;
        spr->y = y;
        return 1;
    }
    if (spr->state == 4) {
        jumpend = 0;
        spr->jump_count++;
        if (spr->jump_table != NULL) {
            y -= spr->jump_table[spr->jump_step];
            spr->jump_step++;
            if (spr->jump_table[spr->jump_step] == TBL_END)
                jumpend = 1;
        } else {
            y -= spr->jump_rise;
            if ((unsigned)spr->jump_count > (unsigned)spr->jump_len)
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
    } else if (spr->state == 5) {
        spr->fall_count++;
        if (spr->fall_table == NULL) {
            fall = spr->fall_accel * spr->fall_count;
            y += fall < (unsigned)spr->fall_max ? fall : spr->fall_max;
        } else {
            y += spr->fall_table[spr->fall_step];
            spr->fall_step++;
            if (spr->fall_table[spr->fall_step] == TBL_END)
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
    } else if (spr->state == 6) {
        if (spr->y >= y)
            WAP_ClimbUp(w, spr, x, y, &floory);
        else
            WAP_ClimbDown(w, spr, x, y, &floory);
        spr->y = floory;
        return 1;
    } else {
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

/* 1:9886 */
BOOL WAP_LadderAt(WAP FAR *w, int x, int y, int FAR *outx)
{
    unsigned cellx, celly, v;

    if (x < 0)
        x = 0;
    if (y < 0)
        y = 0;
    if (!(w->width > x))
        x = w->width - 1;
    if (!(w->height > y))
        y = w->height - 1;
    cellx = (unsigned)x / w->tile_width * w->tile_width;
    celly = (unsigned)y / w->tile_height * w->tile_height;
    v = w->rooms[w->room - 1].tile_map[(unsigned)y / w->tile_height * w->map_cols + (unsigned)x / w->tile_width] - 1;
    if (v >= 0x100)
        return 0;
    if (!(w->tiles[v].flags & 4))
        return 0;
    if (w->tiles[v].ladder.left != -1) {
        if ((int)(w->tiles[v].ladder.left + cellx) > x || (int)(w->tiles[v].ladder.right + cellx) < x ||
            (int)(w->tiles[v].ladder.top + celly) > y || (int)(w->tiles[v].ladder.bottom + celly) < y)
            return 0;
        *outx = (w->tiles[v].ladder.left + w->tiles[v].ladder.right + 2 * cellx) >> 1;
    }
    return 1;
}

/* TILE_AT with the x copy set first. */
#define TILE_AT_XY(t, w, x0, y0) { \
    int tx_ = (x0), ty_ = (y0); \
    if (tx_ < 0) tx_ = 0; \
    if (ty_ < 0) ty_ = 0; \
    if (!((w)->width > tx_)) tx_ = (w)->width - 1; \
    if (!((w)->height > ty_)) ty_ = (w)->height - 1; \
    t = &(w)->tiles[(w)->rooms[(w)->room - 1].tile_map[(unsigned)ty_ / (w)->tile_height * (w)->map_cols + (unsigned)tx_ / (w)->tile_width] - 1]; \
}

/* One foot point: the solid rectangle, or the top of a ladder (no ladder in the tile above).
 * Written twice; the hits are merged into the first copy. */
#define FLOOR_TEST(X, Y) { \
    int cx_ = (X), cy_ = (Y); \
    TILE_AT2(t, w, cx_, cy_); \
    if (t->flags & 2) { \
        WAP_TileRect(w, cx_, cy_, &t->solid, &r); \
        if (r.left <= cx_ && r.right >= cx_ && cy_ >= r.top && cy_ <= r.bottom) { \
            *outy = r.top - ((unsigned)spr->height >> 1) - 1; \
            return 1; \
        } \
    } \
    if (t->flags & 4) { \
        WAP_TileRect(w, cx_, cy_, &t->ladder, &r); \
        if (r.left <= cx_ && r.right >= cx_ && cy_ >= r.top && cy_ <= r.bottom) { \
            TILE_AT_XY(t, w, cx_, cy_ - w->tile_height); \
            if (!(t->flags & 4)) { \
                *outy = r.top - ((unsigned)spr->height >> 1) - 1; \
                return 1; \
            } \
        } \
    } \
}
/* 1:9990 */
BOOL WAP_OnFloor(WAP FAR *w, WAPSPRITE FAR *spr, int x, int y, int FAR *outy)
{
    int px0, px1, foot;
    WAPTILE FAR *t;
    RECT r;
    int tx, ty;

    px0 = x - ((unsigned)spr->width >> 2) + 1;
    px1 = ((unsigned)spr->width >> 2) + x - 1;
    foot = y - ((unsigned)spr->height >> 1) + spr->body_bottom + 1;
    *outy = y;
    if (WAP_OnPlatform(w, spr, x, y, outy))
        return 1;
    FLOOR_TEST(px0, foot + 1);
    FLOOR_TEST(px1, foot + 1);
    return 0;
}

/* 1:9d7e */
unsigned WAP_GetTile(WAP FAR *w, int tx, int ty)
{
    if (tx < 0)
        tx = 0;
    if (ty < 0)
        ty = 0;
    if (!(w->map_cols > (unsigned)tx))
        tx = w->map_cols - 1;
    if (!(w->map_rows > (unsigned)ty))
        ty = w->map_rows - 1;
    return w->rooms[w->room - 1].tile_map[w->map_cols * ty + tx];
}

/* 1:9dea */
BOOL WAP_SetTile(WAP FAR *w, int tx, int ty, unsigned value)
{
    unsigned idx;
    int r;
    int image;
    unsigned x;
    WAPPAT FAR *pat;

    if (tx < 0)
        tx = 0;
    if (ty < 0)
        ty = 0;
    if (!(w->map_cols > (unsigned)tx))
        tx = w->map_cols - 1;
    if (!(w->map_rows > (unsigned)ty))
        ty = w->map_rows - 1;
    idx = w->map_cols * ty + tx;
    r = w->room - 1;
    if (w->rooms[r].under_room != 0)
        WAP_DrawUnderTile(w, tx, ty);
    image = w->rooms[r].tile_image;
    w->rooms[r].tile_map[idx] = value;
    x = (w->tile_width >> 1) + w->tile_width * (unsigned)tx - 1;
    pat = WAP_AddPat(w, x, (w->tile_height >> 1) + w->tile_height * (unsigned)ty - 1, image, value);
    if (pat == NULL)
        return 0;
    pat->draw_flags |= 1;
    return 1;
}

/* 1:9ede */
BOOL WAP_DrawUnderTile(WAP FAR *w, int tx, int ty)
{
    unsigned idx, link;
    int image, value;
    unsigned x;
    WAPPAT FAR *pat;

    if (tx < 0)
        tx = 0;
    if (ty < 0)
        ty = 0;
    if (!(w->map_cols > (unsigned)tx))
        tx = w->map_cols - 1;
    if (!(w->map_rows > (unsigned)ty))
        ty = w->map_rows - 1;
    idx = w->map_cols * ty + tx;
    link = w->rooms[w->room - 1].under_room;
    if (link != 0) {
        link--;
        image = w->rooms[link].tile_image;
        value = w->rooms[link].tile_map[idx];
        x = (w->tile_width >> 1) + w->tile_width * (unsigned)tx - 1;
        pat = WAP_AddPat(w, x, (w->tile_height >> 1) + w->tile_height * (unsigned)ty - 1, image, value);
        if (pat != NULL) {
            pat->flags |= 1;
            pat->draw_flags |= 1;
            return 1;
        }
    }
    return 0;
}

/* 1:9fc6 */
void WAP_TileRect(WAP FAR *w, int x, int y, const RECT FAR *tilerect, RECT FAR *out)
{
    unsigned cx = (unsigned)x / w->tile_width * w->tile_width;
    unsigned cy = (unsigned)y / w->tile_height * w->tile_height;

    if (tilerect->left == -1) {
        out->left = cx;
        out->right = w->tile_width + cx - 1;
        out->top = cy;
        out->bottom = cy + w->tile_height - 1;
    } else {
        out->left = cx + tilerect->left;
        out->right = cx + tilerect->right;
        out->top = tilerect->top + cy;
        out->bottom = tilerect->bottom + cy;
    }
}

/* r declared first: in a compare of a local with r.top, the variable declared first is loaded. */
/* 1:a056 */
BOOL WAP_HitWallRight(WAP FAR *w, WAPSPRITE FAR *spr, int x, int y, int FAR *outx)
{
    RECT r;
    int top, bottom, px, row, last;
    WAPTILE FAR *t;

    top = y - ((unsigned)spr->height >> 1) + spr->body_top + 1;
    bottom = top - spr->body_top + spr->body_bottom;
    last = 0;
    row = bottom;
    px = ((unsigned)spr->width >> 1) - spr->width + spr->body_right + x;
    if (bottom >= top) {
        do {
            TILE_AT(t, w, px, row);
            if ((t->flags & 2) && !(t->flags & 0x40)) {
                WAP_TileRect(w, px, row, &t->solid, &r);
                if (r.top <= bottom && r.bottom >= top && r.left <= px && r.right >= px) {
                    *outx = r.left - ((unsigned)spr->width >> 1) - 1;
                    return 0;
                }
            }
            row -= w->tile_height;
            if (last)
                row = top - 1;
            else if (top > row) {
                row = top;
                last = 1;
            }
        } while (top <= row);
    }
    *outx = x;
    return 1;
}

/* 1:a1dc */
BOOL WAP_HitWallLeft(WAP FAR *w, WAPSPRITE FAR *spr, int x, int y, int FAR *outx)
{
    RECT r;
    int top, bottom, px, row, last;
    WAPTILE FAR *t;

    top = y - ((unsigned)spr->height >> 1) + spr->body_top + 1;
    bottom = top - spr->body_top + spr->body_bottom;
    last = 0;
    row = bottom;
    px = spr->body_left - ((unsigned)spr->width >> 1) + x;
    if (bottom >= top) {
        do {
            TILE_AT(t, w, px, row);
            if ((t->flags & 2) && !(t->flags & 0x40)) {
                WAP_TileRect(w, px, row, &t->solid, &r);
                if (r.top <= bottom && r.bottom >= top && r.left <= px && r.right >= px) {
                    *outx = ((unsigned)spr->width >> 1) + r.right + 1;
                    return 0;
                }
            }
            row -= w->tile_height;
            if (last)
                row = top - 1;
            else if (top > row) {
                row = top;
                last = 1;
            }
        } while (top <= row);
    }
    *outx = x;
    return 1;
}

/* The two points are tested one after the other: a block with its own copies of the point, and
 * the clamped tile coordinates in function-level tx, ty (TILE_AT2). */
/* 1:a35e */
BOOL WAP_HitCeiling(WAP FAR *w, WAPSPRITE FAR *spr, int x, int y, int FAR *outy)
{
    int px0, px1, top;
    WAPTILE FAR *t;
    RECT r;
    int tx, ty;

    px0 = x - ((unsigned)spr->width >> 2);
    px1 = ((unsigned)spr->width >> 2) + x;
    top = y - ((unsigned)spr->height >> 1) + spr->body_top + 1;
    *outy = y;
    {
        int cx_ = px0, cy_ = top - 1;
        TILE_AT2(t, w, cx_, cy_);
        if ((t->flags & 2) && !(t->flags & 0x40)) {
            WAP_TileRect(w, cx_, cy_, &t->solid, &r);
            if (cx_ >= r.left && cx_ <= r.right && r.top <= cy_ && r.bottom >= cy_) {
                *outy = ((unsigned)spr->height >> 1) + r.bottom;
                return 0;
            }
        }
    }
    {
        int cx_ = px1, cy_ = top - 1;
        TILE_AT2(t, w, cx_, cy_);
        if ((t->flags & 2) && !(t->flags & 0x40)) {
            WAP_TileRect(w, cx_, cy_, &t->solid, &r);
            if (r.left <= cx_ && r.right >= cx_ && r.top <= cy_ && r.bottom >= cy_) {
                *outy = ((unsigned)spr->height >> 1) + r.bottom;
                return 0;
            }
        }
    }
    return 1;
}

/* differs (6 bytes): in the else branch the original keeps ty at bp-2 and t at bp-6 (blocks 1
 * and 2 have ty at bp-6, t at bp-4); every other byte is the same. x goes through a copy px. */
/* 1:a580 */
BOOL WAP_ClimbUp(WAP FAR *w, WAPSPRITE FAR *spr, int x, int y, int FAR *outy)
{
    RECT r, r2;
    int py;
    int found;
    int tx, ty;
    int px;
    WAPTILE FAR *t;

    *outy = y;
    px = x;
    py = y - ((unsigned)spr->height >> 1) + spr->body_top + 1;
    found = 0;
    TILE_AT(t, w, px, py);
    if (t->flags & 4) {
        WAP_TileRect(w, px, py, &t->ladder, &r);
        if (r.bottom >= py && r.top <= py && r.left <= px && r.right >= px)
            found = 1;
    }
    if (t->flags & 2) {
        WAP_TileRect(w, px, py, &t->solid, &r);
        if (r.bottom >= py && r.top <= py && r.left <= px && r.right >= px)
            py = r.bottom + 1;
    }
    py += spr->height - 1;
    TILE_AT2(t, w, px, py);
    if (t->flags & 4) {
        WAP_TileRect(w, px, py, &t->ladder, &r);
        if (r.bottom >= py && r.top <= py && r.left <= px && r.right >= px)
            found = 1;
        else if (r.top > py && r.left <= px && r.right >= px) {
            py = r.top - 1;
            spr->state = 2;
            found = 1;
        }
    } else {
        TILE_AT2X(t, w, px, w->tile_height + py);
        if (t->flags & 4) {
            WAP_TileRect(w, px, py, &t->ladder, &r2);
            if (r2.left <= px && r2.right >= px) {
                py = w->tile_height + r2.top - 1;
                spr->state = 2;
                found = 1;
            }
        }
    }
    if (!found)
        spr->state = 5;
    else
        *outy = py - ((unsigned)spr->height >> 1);
    return 1;
}

/* x goes through a copy px (set after *outy), which puts y and py in cx as the original does. */
/* 1:a8b0 */
BOOL WAP_ClimbDown(WAP FAR *w, WAPSPRITE FAR *spr, int x, int y, int FAR *outy)
{
    RECT r, r2;
    int py;
    int found;
    int px;
    WAPTILE FAR *t;

    *outy = y;
    px = x;
    py = y - ((unsigned)spr->height >> 1) + spr->body_top + 1;
    found = 0;
    TILE_AT(t, w, px, py);
    if (t->flags & 4) {
        WAP_TileRect(w, px, py, &t->ladder, &r);
        if (py <= r.bottom && py >= r.top && r.left <= px && r.right >= px)
            found = 1;
    }
    py += spr->height - 1;
    TILE_AT(t, w, px, py);
    if (t->flags & 4) {
        WAP_TileRect(w, px, py, &t->ladder, &r);
        if (py <= r.bottom && py >= r.top && r.left <= px && r.right >= px)
            found = 1;
        else if (t->flags & 2) {
            WAP_TileRect(w, px, py, &t->solid, &r2);
            if (py >= r2.top && r2.left <= px && r2.right >= px) {
                py = r2.top - 1;
                spr->state = 2;
                found = 1;
            }
        }
    } else if (t->flags & 2) {
        WAP_TileRect(w, px, py, &t->solid, &r);
        if (py >= r.top && r.left <= px && r.right >= px) {
            py = r.top - 1;
            spr->state = 2;
            found = 1;
        }
    }
    if (!found)
        spr->state = 5;
    else
        *outy = py - ((unsigned)spr->height >> 1);
    return 1;
}

/* The class 2 and class 3 loops are one macro written twice, each with its own pl, pt and the
 * whole hit (the two copies of it are merged); x goes through a copy px. */
#define PLATFORM_LOOP(list, size) { \
    int pl, pt; \
    p = (list); \
    for (i = 0; i < (size); i++, p++) { \
        if (p->id != -1 && (p->flags & 0x40)) { \
            pl = p->x - ((unsigned)p->width >> 1) + 1; \
            pt = p->y - ((unsigned)p->height >> 1) + 1; \
            if (pl + p->box_left <= px && p->box_right + pl >= px && \
                p->box_top + pt <= bottom && p->box_bottom + pt >= top && \
                (int)(pt + p->box_top - ((unsigned)spr->height >> 1) - 1) >= spr->y) { \
                spr->platform = p; \
                p->f92 = spr; \
                spr->move_flags |= 0x40; \
                *outy = pt + p->box_top - ((unsigned)spr->height >> 1) - 1; \
                return 1; \
            } \
            p->f92 = NULL; \
        } \
    } \
}
/* 1:ab3e */
BOOL WAP_OnPlatform(WAP FAR *w, WAPSPRITE FAR *spr, int x, int y, int FAR *outy)
{
    int top, bottom;
    WAPSPRITE FAR *p;
    unsigned i;
    int px;

    *outy = y;
    top = y - ((unsigned)spr->height >> 1) + spr->body_top + 1;
    px = x;
    bottom = top - spr->body_top + spr->body_bottom + 1;
    PLATFORM_LOOP(w->class2_sprites, w->class2_size);
    PLATFORM_LOOP(w->class3_sprites, w->class3_size);
    return 0;
}

/* 1:ad2a */
BOOL WAP_InitPal(WAP FAR *w, int arg)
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
        w->remap[i] = (BYTE)i;
    return 1;
}

/* 1:adbc */
BOOL WAP_LoadPal(WAP FAR *w, LPCSTR path)
{
    HFILE f = HFILE_ERROR;
    UINT n;
    HPALETTE old;

    if (w == NULL || path == NULL)
        goto fail;
    f = _lopen(path, OF_READ);
    if (f == HFILE_ERROR)
        goto fail;
    _llseek(f, 0L, 0);
    n = _lread(f, (LPSTR)w->logpal.palPalEntry, 0x400);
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
        if ((int)RealizePalette(w->hdc) > 0)
            SendMessage(HWND_BROADCAST, WM_PALETTECHANGED, (WPARAM)w->hwnd, 0L);
    }
    return 1;
fail:
    if (f != HFILE_ERROR)
        _lclose(f);
    return 0;
}

/* 1:aeb0 */
BOOL WAP_RealizePal(WAP FAR *w)
{
    HPALETTE old;

    if (w == NULL || !w->pal_device)
        return 0;
    old = SelectPalette(w->hdc, w->palette, FALSE);
    if (old == NULL)
        return 0;
    if (w->orig_palette == NULL)
        w->orig_palette = old;
    if ((int)RealizePalette(w->hdc) > 0)
        SendMessage(HWND_BROADCAST, WM_PALETTECHANGED, (WPARAM)w->hwnd, 0L);
    return 1;
}

/* 1:af24 */
BOOL WAP_RestorePal(WAP FAR *w)
{
    if (w == NULL || !w->pal_device)
        return 0;
    SelectPalette(w->hdc, w->orig_palette, FALSE);
    if ((int)RealizePalette(w->hdc) > 0)
        SendMessage(HWND_BROADCAST, WM_PALETTECHANGED, (WPARAM)w->hwnd, 0L);
    DeleteObject(w->palette);
    return 1;
}

/* 1:af8e */
BOOL WAP_Remap16(WAP FAR *w)
{
    BYTE idx, r, g, b;
    int i;

    if (w == NULL)
        return 0;
    for (i = 0; i < 0x100; i++) {
        r = w->logpal.palPalEntry[i].peRed;
        g = w->logpal.palPalEntry[i].peGreen;
        b = w->logpal.palPalEntry[i].peBlue;
        if (abs(r - 0xc0) < 0x10 && abs(g - 0xc0) < 0x10 && abs(b - 0xc0) < 0x10) {
            r = 0xc0;
            g = 0xc0;
            b = 0xc0;
        } else {
            r = r > 0xc0 ? 0xff : r > 0x60 ? 0x80 : 0;
            g = g > 0xc0 ? 0xff : g > 0x60 ? 0x80 : 0;
            b = b > 0xc0 ? 0xff : b > 0x60 ? 0x80 : 0;
        }
        if (r == 0x00 && g == 0x00 && b == 0x00)
            idx = 0x00;
        if (r == 0x00 && g == 0x00 && b == 0x80)
            idx = 0x04;
        if (r == 0x00 && g == 0x80 && b == 0x00)
            idx = 0x02;
        if (r == 0x00 && g == 0x80 && b == 0x80)
            idx = 0x06;
        if (r == 0x80 && g == 0x00 && b == 0x00)
            idx = 0x01;
        if (r == 0x80 && g == 0x00 && b == 0x80)
            idx = 0x05;
        if (r == 0x80 && g == 0x80 && b == 0x00)
            idx = 0x03;
        if (r == 0x80 && g == 0x80 && b == 0x80)
            idx = 0x0c;
        if (r == 0xc0 && g == 0xc0 && b == 0xc0)
            idx = 0x07;
        if (r == 0x00 && g == 0x00 && b == 0xff)
            idx = 0x10;
        if (r == 0x00 && g == 0xff && b == 0x00)
            idx = 0x0e;
        if (r == 0x00 && g == 0xff && b == 0xff)
            idx = 0x12;
        if (r == 0xff && g == 0x00 && b == 0x00)
            idx = 0x0d;
        if (r == 0xff && g == 0x00 && b == 0xff)
            idx = 0x11;
        if (r == 0xff && g == 0xff && b == 0x00)
            idx = 0x0f;
        if (r == 0xff && g == 0xff && b == 0xff)
            idx = 0x13;
        w->remap[i] = idx;
    }
    return 1;
}

/* differs: only the frame, enter 0x920 in the original (10 bytes more locals, below the palette
 * buffer and never used by the code); unused locals here are dropped. Tried in round 2: unused,
 * dead-stored, unreachable and block-scoped arrays, structs and ints; none takes stack space
 * without also adding code. */
/* 1:b1d4 */
BOOL WAP_IdentityPal(WAP FAR *w)
{
    struct {
        LOGPALETTE lp;
        BYTE rest[0x900];
    } buf;
    PALETTEENTRY pe;
    HDC dc;
    HPALETTE pal, old, sel;
    int nstatic;
    int i;

    if (w == NULL || !w->pal_device)
        return 0;
    dc = GetDC(NULL);
    if (dc == NULL)
        return 0;
    if (GetDeviceCaps(dc, SIZEPALETTE) != 0x100)
        return 0;
    if (GetSystemPaletteUse(dc) == SYSPAL_STATIC)
        nstatic = GetDeviceCaps(dc, NUMCOLORS);
    else
        nstatic = 2;
    buf.lp.palVersion = 0x300;
    buf.lp.palNumEntries = 0x100;
    GetSystemPaletteEntries(dc, 0, 0x100, buf.lp.palPalEntry);
    for (i = nstatic / 2; i < 0x100 - nstatic / 2; i++)
        buf.lp.palPalEntry[i].peFlags = PC_NOCOLLAPSE;
    pal = CreatePalette(&buf.lp);
    ReleaseDC(NULL, dc);
    for (i = 0; i < 0x100; i++)
        w->remap[i] = (BYTE)GetNearestPaletteIndex(pal, RGB(w->logpal.palPalEntry[i].peRed,
            w->logpal.palPalEntry[i].peGreen, w->logpal.palPalEntry[i].peBlue));
    for (i = 0; i < 0x100; i++) {
        GetPaletteEntries(pal, i, 1, &pe);
        w->identity_pal[i].peRed = pe.peRed;
        w->identity_pal[i].peGreen = pe.peGreen;
        w->identity_pal[i].peBlue = pe.peBlue;
        w->identity_pal[i].peFlags = pe.peFlags;
    }
    old = w->palette;
    w->palette = pal;
    if (w != NULL && w->pal_device) {
        sel = SelectPalette(w->hdc, w->palette, FALSE);
        if (sel != NULL) {
            if (w->orig_palette == NULL)
                w->orig_palette = sel;
            if ((int)RealizePalette(w->hdc) > 0)
                SendMessage(HWND_BROADCAST, WM_PALETTECHANGED, (WPARAM)w->hwnd, 0L);
        }
    }
    DeleteObject(old);
    return 1;
}

/* differs: the first slot test is cmp ax,0xffff in the original, inc ax here (2 bytes); the rest
 * is the same. The index loop compiles to the pointer and down counter of the original. Tried in
 * round 2: 0xffff, (unsigned)/(WORD)/long casts, ~0, a local copy, operand order: all inc ax;
 * (BYTE)-1 gives cmp ax,0xff and (unsigned)slot >= 0xffff gives cmp ax,0xffff but jae. */
/* 1:b3cc */
BOOL WAP_RemapImages(WAP FAR *w)
{
    int i;

    if (w == NULL)
        return 0;
    for (i = 0; i < 0x100; i++) {
        if (w->images[i].slot == -1)
            continue;
        if (w != NULL && w->images[i].slot != -1) {
            BYTE _huge *p;
            BYTE count, v;
            long n;

            for (n = 0; n < w->images[i].frame_count; n++) {
                p = (BYTE _huge *)w->images[i].data + w->images[i].frame_offset[n];
                for (;;) {
                    count = *p++;
                    v = *p;
                    if (count == 0) {
                        p++;
                        switch (v) {
                        case 0:
                            break;
                        case 1:
                            goto next;
                        case 2:
                            p += 2;
                            break;
                        default:
                            count = v;
                            for (v = 0; v < count; v++) {
                                *p = w->remap[*p];
                                p++;
                            }
                            if (count & 1)
                                p++;
                            break;
                        }
                    } else {
                        *p = w->remap[v];
                        p++;
                    }
                }
next:
                ;
            }
        }
    }
    return 1;
}

/* 1:b52e */
BOOL WAP_RemapPage(WAP FAR *w, int page)
{
    BYTE _huge *buf;
    BITMAPINFOHEADER FAR *bmi;
    BYTE _huge *p;
    BYTE count, v;
    long n;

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
    if (bmi->biCompression == BI_RLE8) {
        p = buf;
        for (;;) {
            count = *p++;
            v = *p;
            if (count == 0) {
                p++;
                switch (v) {
                case 0:
                    break;
                case 1:
                    goto done;
                case 2:
                    p += 2;
                    break;
                default:
                    count = v;
                    for (v = 0; v < count; v++) {
                        *p = w->remap[*p];
                        p++;
                    }
                    if (count & 1)
                        p++;
                    break;
                }
            } else {
                *p = w->remap[v];
                p++;
            }
        }
    } else
        for (n = 0; n < (long)w->page_size; n++) {
            *buf = w->remap[*buf];
            buf++;
        }
done:
    return 1;
}

/* Page 1, then page 2: the body of 1:b52e twice, each in a block with its own locals (a macro
 * in the original?). */
/* 1:b6a4 */
BOOL WAP_RemapPages(WAP FAR *w)
{

    if (w == NULL)
        return 0;
    if (w != NULL) {
        BYTE _huge *buf;
        BYTE _huge *p;
        BYTE count, v;
        long n;

        buf = w->page1;
        if (w->page1_info.biCompression == BI_RLE8) {
            p = buf;
            for (;;) {
                count = *p++;
                v = *p;
                if (count == 0) {
                    p++;
                    switch (v) {
                    case 0:
                        break;
                    case 1:
                        goto page2;
                    case 2:
                        p += 2;
                        break;
                    default:
                        count = v;
                        for (v = 0; v < count; v++) {
                            *p = w->remap[*p];
                            p++;
                        }
                        if (count & 1)
                            p++;
                        break;
                    }
                } else {
                    *p = w->remap[v];
                    p++;
                }
            }
        } else
            for (n = 0; n < (long)w->page_size; n++) {
                *buf = w->remap[*buf];
                buf++;
            }
    }
page2:
    if (w != NULL) {
        BYTE _huge *buf;
        BYTE _huge *p;
        BYTE count, v;
        long n;

        buf = w->page2;
        if (w->page2_info.biCompression == BI_RLE8) {
            p = buf;
            for (;;) {
                count = *p++;
                v = *p;
                if (count == 0) {
                    p++;
                    switch (v) {
                    case 0:
                        break;
                    case 1:
                        goto done;
                    case 2:
                        p += 2;
                        break;
                    default:
                        count = v;
                        for (v = 0; v < count; v++) {
                            *p = w->remap[*p];
                            p++;
                        }
                        if (count & 1)
                            p++;
                        break;
                    }
                } else {
                    *p = w->remap[v];
                    p++;
                }
            }
        } else
            for (n = 0; n < (long)w->page_size; n++) {
                *buf = w->remap[*buf];
                buf++;
            }
    }
done:
    return 1;
}

/* 1:b91e */
BOOL Save_CreateFile(const char *name)
{
    SAVESLOT *slot;
    HFILE f;
    BOOL ok;

    for (slot = g_gsf.slots; slot < &g_gsf.slots[10]; slot++)
        memcpy(slot->name, "(empty)", 8);
    if (name != NULL && (f = _lcreat(name, 0)) != HFILE_ERROR) {
        _llseek(f, 0L, 0);
        _lwrite(f, (LPCSTR)&g_gsf, sizeof g_gsf);
        _lclose(f);
        ok = 1;
    } else
        ok = 0;
    return ok;
}

/* 1:b980 */
BOOL Save_ReadFile(const char *name)
{
    HFILE f = HFILE_ERROR;
    UINT n;

    if (name != NULL) {
        f = _lopen(name, OF_READ);
        if (f != HFILE_ERROR) {
            n = _lread(f, (LPSTR)&g_gsf, sizeof g_gsf);
            _lclose(f);
            if (n >= sizeof g_gsf)
                return 1;
        }
    }
    if (f != HFILE_ERROR)
        _lclose(f);
    return 0;
}

/* 1:b9d2 */
BOOL Save_WriteFile(const char *name)
{
    HFILE f;

    if (name != NULL) {
        f = _lcreat(name, 0);
        if (f != HFILE_ERROR) {
            _llseek(f, 0L, 0);
            _lwrite(f, (LPCSTR)&g_gsf, sizeof g_gsf);
            _lclose(f);
            return 1;
        }
    }
    return 0;
}

/* 1:ba16 */
int Save_AskSaveSlot(HWND hwnd, HINSTANCE inst)
{
    FARPROC proc = MakeProcInstance((FARPROC)DlgSaveGame, inst);

    if (proc == NULL)
        return 0;
    DialogBox(inst, "SAVEGAME", hwnd, (DLGPROC)proc);
    FreeProcInstance(proc);
    return g_saveSlot;
}

/* strcmp, not memcmp: the inline strcmp with a constant string is the plain repe cmpsb. */
/* 1:ba58 */
int Save_AskRestoreSlot(HWND hwnd, HINSTANCE inst)
{
    FARPROC proc = MakeProcInstance((FARPROC)DlgRestoreGame, inst);

    if (proc == NULL)
        return 0;
    DialogBox(inst, "RESTOREGAME", hwnd, (DLGPROC)proc);
    FreeProcInstance(proc);
    if (!strcmp(g_gsf.slots[g_saveSlot - 1].name, "(empty)"))
        return 0;
    return g_saveSlot;
}

/* 1:bac0 */
BOOL FAR PASCAL DlgSaveGame(HWND dlg, UINT msg, WPARAM wParam, LPARAM lParam)
{
    HWND focus;
    int i;

    switch (msg) {
    case WM_INITDIALOG:
        g_saveSlot = 0;
        for (i = 0; i < 10; i++)
            SetDlgItemText(dlg, 0x44c + i, g_gsf.slots[i].name);
        SetFocus(dlg);
        return 1;
    case WM_COMMAND:
        if (wParam == IDOK) {
            focus = GetFocus();
            for (i = 0; i < 10; i++) {
                if (GetDlgItem(dlg, 0x44c + i) == focus) {
                    GetDlgItemText(dlg, 0x44c + i, g_gsf.slots[i].name, 0x7f);
                    g_saveSlot = i + 1;
                    EndDialog(dlg, 0);
                    return 1;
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
            i = wParam - 0x4b0;
            GetDlgItemText(dlg, i + 0x44c, g_gsf.slots[i].name, 0x7f);
            g_saveSlot = i + 1;
            EndDialog(dlg, 0);
            return 1;
        }
        return 0;
    }
    return 0;
}

/* 1:bba0 */
BOOL FAR PASCAL DlgRestoreGame(HWND dlg, UINT msg, WPARAM wParam, LPARAM lParam)
{
    HWND focus;
    int i;

    switch (msg) {
    case WM_INITDIALOG:
        g_saveSlot = 0;
        for (i = 0; i < 10; i++)
            SetDlgItemText(dlg, 0x44c + i, g_gsf.slots[i].name);
        return 1;
    case WM_COMMAND:
        if (wParam == IDOK) {
            focus = GetFocus();
            for (i = 0; i < 10; i++) {
                if (GetDlgItem(dlg, 0x44c + i) == focus) {
                    g_saveSlot = i + 1;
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
            g_saveSlot = wParam - 0x4af;
            EndDialog(dlg, 0);
            return 1;
        }
        return 0;
    }
    return 0;
}

/* 1:bc38 */
BOOL Save_StoreSlot(int slot)
{
    if (--slot < 0 || slot >= 10)
        return 0;
    g_gsf.slots[slot].room = g_wap->room;
    g_gsf.slots[slot].jump_length = g_jumpLength;
    g_gsf.slots[slot].power_up = g_powerUp;
    g_gsf.slots[slot].power_up_frames = g_powerUpFrames;
    g_gsf.slots[slot].invuln_frames = g_invulnFrames;
    g_gsf.slots[slot].player = *g_player;
    return 1;
}

/* 1:bc9e */
BOOL Save_LoadSlot(int slot)
{
    if (--slot < 0 || slot >= 10)
        return 0;
    if (!strcmp(g_gsf.slots[slot].name, "(empty)"))
        return 0;
    _fmemcpy(g_player, &g_gsf.slots[slot].player, sizeof(WAPSPRITE));
    PlayerInit(g_player);
    g_jumpLength = g_gsf.slots[slot].jump_length;
    g_powerUp = g_gsf.slots[slot].power_up;
    g_powerUpFrames = g_gsf.slots[slot].power_up_frames;
    g_invulnFrames = g_gsf.slots[slot].invuln_frames;
    if (g_fancyWipesB)
        WAP_SetWipe(g_wap, 0x63);
    WAP_SetRoom(g_wap, g_gsf.slots[slot].room);
    WAP_DelSprites(g_wap, 0x62);
    WAP_SpawnRoomObjects(g_wap);
    return 1;
}

/* 1:bd72 */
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

/* 1:bda0 */
void Music_Done(void)
{
    if (g_midiDevice) {
        mciSendString("close all", NULL, 0, NULL);
        g_musicPauseCount = 0;
    }
}

/* 1:bdbe */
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

/* 1:be46 */
void Music_Stop(void)
{
    if (g_midiDevice) {
        mciSendString("close all", NULL, 0, NULL);
        g_musicPauseCount = 0;
    }
}

/* 1:be64 */
void Music_Replay(void)
{
    char buf[256];

    if (!g_midiDevice || !g_musicOn || g_musicFile[0] == 0)
        return;
    if ((UINT)mciSendString("play CurMusic from 0 notify", NULL, 0, g_musicWnd) != 0) {
        sprintf(buf, "open %s type sequencer alias CurMusic", g_musicFile);
        mciSendString("close all", NULL, 0, NULL);
        mciSendString(buf, NULL, 0, NULL);
        mciSendString("play CurMusic from 0 notify", NULL, 0, g_musicWnd);
    }
    g_musicPauseCount = 0;
}

/* 1:bee0 */
void Music_Pause(void)
{
    if (!g_musicOn)
        return;
    if (g_musicPauseCount == 0 && g_musicOn)
        mciSendString("stop CurMusic", NULL, 0, NULL);
    g_musicPauseCount++;
}

/* 1:bf0a */
void Music_Resume(void)
{
    if (g_musicOn && g_musicPauseCount > 0 && --g_musicPauseCount == 0 && g_musicOn)
        mciSendString("play CurMusic notify", NULL, 0, g_musicWnd);
}
