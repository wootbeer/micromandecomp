/* E_rooms.c: the rooms (matching build). See src/wap/E_rooms.c for what each function does. */
#include "mm16.h"

/* The hit box of a sprite, as the original's (inlined) macro computed it: the box f_c2..f_c8 is
 * relative to the top left of the sprite's image, which is centred on (f04, f06). */
#define SPR_LEFT0(s) ((int)((s)->x - ((unsigned)(s)->width >> 1) + 1))
#define SPR_TOP0(s) ((int)((s)->y - ((unsigned)(s)->height >> 1) + 1))

/* the box's width, height and centre (16-bit arithmetic, signed halving as `/ 2`) */
#define SPR_BOX(s, w, h, cx, cy) \
    do { \
        int x0_, y0_, l_, r_, t_, b_; \
        x0_ = SPR_LEFT0(s); \
        l_ = x0_ + (s)->box_left; \
        r_ = x0_ + (s)->box_right; \
        (w) = r_ - l_ + 1; \
        y0_ = SPR_TOP0(s); \
        t_ = y0_ + (s)->box_top; \
        b_ = y0_ + (s)->box_bottom; \
        (h) = b_ - t_ + 1; \
        (cx) = (l_ + r_) / 2; \
        (cy) = (t_ + b_) / 2; \
    } while (0)

/* two boxes overlap when their centres are closer than half their sizes, on both axes */
#define BOXES_TOUCH(w1, h1, cx1, cy1, w2, h2, cx2, cy2)                                    \
    ((int)((w1) / 2 + (w2) / 2) > (int)((cx2) > (cx1) ? (cx2) - (cx1) : (cx1) - (cx2)) && \
     (int)((h1) / 2 + (h2) / 2) > (int)((cy2) > (cy1) ? (cy2) - (cy1) : (cy1) - (cy2)))

/* the point (x, y) inside the box of s */
#define POINT_IN_SPR(s, x, y)                                                    \
    ((int)(SPR_LEFT0(s) + (s)->box_left) <= (x) && (int)(SPR_LEFT0(s) + (s)->box_right) >= (x) && \
     (int)(SPR_TOP0(s) + (s)->box_top) <= (y) && (int)(SPR_TOP0(s) + (s)->box_bottom) >= (y))

/* A sprite hurt by `damage`: its health (f50) goes down, f52/f54 is where it was hit, and its
 * behaviour (fa2) becomes its "hit" (faa) or "killed" (fb2) handler, or its default (fa6) if that is
 * none. f16 (the frame timer) restarts when a handler was set. */
#define SPR_HURT(s, damage, hx, hy)                          \
    do {                                                     \
        (s)->energy -= (damage);                                \
        (s)->hit_x = (hx);                                     \
        (s)->hit_y = (hy);                                     \
        (s)->proc = (s)->energy > 0 ? (s)->proc_hit : (s)->proc_killed;       \
        if ((s)->proc == 0)                                   \
            (s)->proc = (s)->proc_default;                             \
        else                                                 \
            (s)->wait = 0;                                    \
    } while (0)

/* the RMP file's records (packed: not word aligned) */
typedef struct {
    int f00;
    int map_left;
    int map_top;
    int map_rows;
    int map_cols;
    int tile_width;
    int tile_height;
    BYTE f0e[0x0a];
    WAPTILE tiles[256];
} RMPHEAD;

typedef struct {
    int index;
    BYTE f02[0x17];
    int tile_image;
    int room_up;
    int room_down;
    int room_right;
    int room_left;
    int under_room;
    int object_count;
    BYTE f27[6];
    long map_ofs;
    long obj_ofs;
} RMPROOM;

/* differs: the frame (0x2c) now agrees: the original computes both distances (dx, dy) into
 * locals before comparing them with the half sizes. Still different: w is loaded with lds cx and
 * copied to si later (the original: lds si at once), and the original also keeps b as a dword at
 * [bp-4], so several stack slots are shifted. */
/* 1:75ae */
int WAP_CheckCollisions(WAP FAR *w)
{
    WAPSPRITE FAR *a, FAR *b;
    unsigned i, j;
    int aw, ah, acx, acy;   /* the box of a */
    int bw, bh, bcx, bcy;   /* the box of b */
    int dx, dy;

    /* 1. class 1 against classes 0 and 2 */
    a = w->class1_sprites;
    for (i = 0; i < w->class1_size; i++, a++) {
        if (a->id == -1)
            continue;
        SPR_BOX(a, aw, ah, acx, acy);

        b = w->class2_sprites;
        for (j = 0; j < w->class2_size; j++, b++) {
            if (b->id == -1)
                continue;
            SPR_BOX(b, bw, bh, bcx, bcy);
            dx = bcx > acx ? bcx - acx : acx - bcx;
            dy = bcy > acy ? bcy - acy : acy - bcy;
            if (!((int)(aw / 2 + bw / 2) > dx && (int)(ah / 2 + bh / 2) > dy))
                continue;
            if (b->flags & 0x0c) {
                if (b->proc_hit == 0)
                    continue;
                b->proc = b->proc_hit;
                b->hit_x = (int)((int)(bcx + acx) / 2);
                b->hit_y = (int)((int)(bcy + acy) / 2);
                b->touched_by = a;
                b->wait = 0;
            } else {
                if (a->flags & 0x10)
                    continue;
                if (b->damage == 0)
                    continue;
                SPR_HURT(a, b->damage, (int)((int)(bcx + acx) / 2),
                         (int)((int)(bcy + acy) / 2));
            }
        }

        b = w->class3_sprites;
        for (j = 0; j < w->class3_size; j++, b++) {
            if (b->id == -1)
                continue;
            SPR_BOX(b, bw, bh, bcx, bcy);
            dx = bcx > acx ? bcx - acx : acx - bcx;
            dy = bcy > acy ? bcy - acy : acy - bcy;
            if (!((int)(aw / 2 + bw / 2) > dx && (int)(ah / 2 + bh / 2) > dy))
                continue;
            if (b->flags & 0x0c) {
                if (b->proc_hit == 0)
                    continue;
                /* unlike class 0, f8e is not set here */
                b->proc = b->proc_hit;
                b->hit_x = (int)((int)(bcx + acx) / 2);
                b->hit_y = (int)((int)(bcy + acy) / 2);
                b->wait = 0;
            } else {
                if (a->flags & 0x10)
                    continue;
                if (b->damage == 0)
                    continue;
                SPR_HURT(a, b->damage, (int)((int)(bcx + acx) / 2),
                         (int)((int)(bcy + acy) / 2));
            }
        }
    }

    /* 2. class 4 (its centre point) against class 1 */
    a = w->class5_sprites;
    for (i = 0; i < w->class5_size; i++, a++) {
        if (a->id == -1 || a->damage == 0)
            continue;
        b = w->class1_sprites;
        for (j = 0; j < w->class1_size; j++, b++) {
            if (b->id == -1 || (b->flags & 0x10))
                continue;
            if (!POINT_IN_SPR(b, a->x, a->y))
                continue;
            SPR_HURT(b, a->damage, a->x, a->y);
            a->flags |= 1;
            break;
        }
    }

    /* 3. class 3 (its centre point) against classes 0 and 2 */
    a = w->class4_sprites;
    for (i = 0; i < w->class4_size; i++, a++) {
        if (a->id == -1 || a->damage == 0)
            continue;

        b = w->class2_sprites;
        for (j = 0; j < w->class2_size; j++, b++) {
            if (b->id == -1 || (b->flags & 0x10))
                continue;
            if (!POINT_IN_SPR(b, a->x, a->y))
                continue;
            b->hit_x = a->x;
            b->hit_y = a->y;
            if (b->flags & 0x80) {
                j = w->class2_size;           /* last pass */
                if (a->proc_killed != 0)
                    a->proc = a->proc_killed;
                else
                    a->flags |= 1;
                continue;
            }
            b->energy -= a->damage;
            if (b->energy > 0) {
                b->proc = b->proc_hit;
            } else {
                b->proc = b->proc_killed;
                if (a->f92 != 0)        /* the shot's owner scores b's points */
                    a->f92->score += (DWORD)(unsigned)b->points;
            }
            if (b->proc == 0)
                b->proc = b->proc_default;
            b->wait = 0;
            a->flags |= 1;
            j = w->class2_size;
        }

        b = w->class3_sprites;
        for (j = 0; j < w->class3_size; j++, b++) {
            if (b->id == -1 || (b->flags & 0x10))
                continue;
            if (!POINT_IN_SPR(b, a->x, a->y))
                continue;
            if (b->flags & 0x80) {
                /* bug kept: the count of class 0, not class 2, ends the loop, so with more class-2
                 * than class-0 sprites the bounced shot goes on to the next class-2 sprites */
                j = w->class2_size;
                if (a->proc_killed != 0)
                    a->proc = a->proc_killed;
                else
                    a->flags |= 1;
                continue;
            }
            b->hit_x = a->x;
            b->hit_y = a->y;
            b->energy -= a->damage;
            if (b->energy > 0) {
                b->proc = b->proc_hit;
            } else {
                b->proc = b->proc_killed;
                if (a->f92 != 0)
                    a->f92->score += (DWORD)(unsigned)b->points;
            }
            if (b->proc == 0)
                b->proc = b->proc_default;
            b->wait = 0;
            a->flags |= 1;
            j = w->class3_size;
        }
    }

    /* 4. class 5 against classes 0, 2 and 1 */
    a = w->class6_sprites;
    for (i = 0; i < w->class6_size; i++, a++) {
        if (a->id == -1 || a->damage == 0)
            continue;
        SPR_BOX(a, aw, ah, acx, acy);

        b = w->class2_sprites;
        for (j = 0; j < w->class2_size; j++, b++) {
            if (b->id == -1 || (b->flags & 0x10))
                continue;
            SPR_BOX(b, bw, bh, bcx, bcy);
            dx = bcx > acx ? bcx - acx : acx - bcx;
            dy = bcy > acy ? bcy - acy : acy - bcy;
            if (!((int)(aw / 2 + bw / 2) > dx && (int)(ah / 2 + bh / 2) > dy))
                continue;
            SPR_HURT(b, a->damage, (int)((int)(bcx + acx) / 2),
                     (int)((int)(acy + bcy) / 2));
        }

        b = w->class3_sprites;
        for (j = 0; j < w->class3_size; j++, b++) {
            if (b->id == -1 || (b->flags & 0x10))
                continue;
            SPR_BOX(b, bw, bh, bcx, bcy);
            dx = bcx > acx ? bcx - acx : acx - bcx;
            dy = bcy > acy ? bcy - acy : acy - bcy;
            if (!((int)(aw / 2 + bw / 2) > dx && (int)(ah / 2 + bh / 2) > dy))
                continue;
            SPR_HURT(b, a->damage, (int)((int)(bcx + acx) / 2),
                     (int)((int)(acy + bcy) / 2));
        }

        b = w->class1_sprites;
        for (j = 0; j < w->class1_size; j++, b++) {
            if (b->id == -1 || (b->flags & 0x10))
                continue;
            SPR_BOX(b, bw, bh, bcx, bcy);
            dx = bcx > acx ? bcx - acx : acx - bcx;
            dy = bcy > acy ? bcy - acy : acy - bcy;
            if (!((int)(aw / 2 + bw / 2) > dx && (int)(ah / 2 + bh / 2) > dy))
                continue;
            b->energy -= a->damage;
            b->hit_x = (int)((int)(bcx + acx) / 2);
            b->hit_y = (int)((int)(acy + bcy) / 2);
            b->proc = b->energy > 0 ? b->proc_hit : b->proc_killed;
            if (b->proc == 0)
                b->proc = b->proc_default;
            b->wait = 0;                 /* here even when no handler was set */
        }
    }
    return 1;
}

/* w stays live to the end: the original's last statement used it in a way folded away after
 * register allocation (`w ? TRUE : TRUE` does the same); with a plain `return TRUE` w gets si,
 * not di. */
/* 1:82c4 */
BOOL WAP_InitRooms(WAP FAR *w, int arg)
{
    WAPROOM FAR *room;
    int i;

    if (w == NULL)
        return FALSE;
    w->f4bc8 = arg;
    w->room_count = 0;
    w->room = 0xffff;
    room = w->rooms;
    for (i = 256; i; i--) {
        room->index = -1;
        room->tile_map_mem = 0;
        room->objects_mem = 0;
        room++;
    }
    return w ? TRUE : TRUE;
}

/* 1:8314 */
unsigned WAP_LoadRooms(WAP FAR *w, LPCSTR path)
{
    HFILE f;
    HGLOBAL hbuf;
    RMPHEAD FAR *head;
    RMPROOM FAR *rec;
    unsigned i, n, size;
    long ofs;

    f = _lopen(path, OF_READ);
    if (f == HFILE_ERROR)
        goto fail;
    n = 0x1818;
    hbuf = GlobalAlloc(GMEM_FIXED, n);
    if (hbuf == 0)
        goto fail;
    head = (RMPHEAD FAR *)GlobalLock(hbuf);
    if (head == NULL) {
        GlobalFree(hbuf);
        goto fail;
    }
    if (_lread(f, head, n) != n)
        goto fail;
    w->room_count = 0;
    w->room = 0;
    w->tile_height = head->tile_height;
    w->tile_width = head->tile_width;
    w->map_rows = head->map_rows;
    w->map_cols = head->map_cols;
    w->map_left = head->map_left;
    w->map_top = head->map_top;
    for (i = 0; i < 256; i++)
        w->tiles[i] = head->tiles[i];
    GlobalUnlock(hbuf);
    GlobalFree(hbuf);

    n = 0x3500;
    hbuf = GlobalAlloc(GMEM_FIXED, n);
    if (hbuf == 0)
        goto fail;
    rec = (RMPROOM FAR *)GlobalLock(hbuf);
    if (rec == NULL) {
        GlobalUnlock(hbuf);
        goto fail;
    }
    if (_lread(f, rec, n) != n)
        goto fail;
    size = w->map_rows * w->map_cols * 2;
    for (i = 0; i < 256; i++) {
        if (rec[i].index == -1) {
            w->rooms[i].index = -1;
            continue;
        }
        w->rooms[i].index = i;
        w->room_count++;
        w->rooms[i].tile_image = rec[i].tile_image;
        w->rooms[i].room_up = rec[i].room_up;
        w->rooms[i].room_down = rec[i].room_down;
        w->rooms[i].room_right = rec[i].room_right;
        w->rooms[i].room_left = rec[i].room_left;
        w->rooms[i].under_room = rec[i].under_room;
        w->rooms[i].object_count = rec[i].object_count;
        _llseek(f, rec[i].map_ofs, 0);
        if (w->rooms[i].tile_map_mem != 0) {
            GlobalUnlock(w->rooms[i].tile_map_mem);
            if (GlobalFree(w->rooms[i].tile_map_mem) != 0)
                w->rooms[i].tile_map_mem = 0;
        }
        w->rooms[i].tile_map_mem = GlobalAlloc(GMEM_FIXED, size);
        if (w->rooms[i].tile_map_mem == 0)
            goto fail;
        w->rooms[i].tile_map = (unsigned FAR *)GlobalLock(w->rooms[i].tile_map_mem);
        if (_lread(f, w->rooms[i].tile_map, size) != size)
            goto fail;
        if (w->rooms[i].object_count != 0) {
            ofs = rec[i].obj_ofs;
            if (ofs == 0)
                goto fail;
            _llseek(f, ofs, 0);
            n = w->rooms[i].object_count * 0x66;
            if (w->rooms[i].objects_mem != 0) {
                GlobalUnlock(w->rooms[i].objects_mem);
                if (GlobalFree(w->rooms[i].objects_mem) != 0)
                    w->rooms[i].objects_mem = 0;
            }
            w->rooms[i].objects_mem = GlobalAlloc(GMEM_FIXED, n);
            if (w->rooms[i].objects_mem == 0)
                goto fail;
            w->rooms[i].objects = (WAPOBJ FAR *)GlobalLock(w->rooms[i].objects_mem);
            if (_lread(f, w->rooms[i].objects, n) != n)
                goto fail;
        }
    }
    GlobalUnlock(hbuf);
    GlobalFree(hbuf);
    _lclose(f);
    return w->room_count;

fail:
    if (f != HFILE_ERROR)
        _lclose(f);
    return 0;
}

/* 1:86d6 */
BOOL WAP_SetObjectProc(WAP FAR *w, SPRITEPROC proc, unsigned type)
{
    if (w == NULL || --type >= 0xff)
        return FALSE;
    w->object_proc[type] = proc;
    return TRUE;
}

/* differs: the original keeps w, obj, spr and proc in memory (reloaded with les for every field
 * copy, ds never changed) and only w->room (bx) and the room offset (si) in registers. goto fail
 * gives the dword compare of w in memory. Making n live to the end (`return n ? spr : spr;`)
 * moves n to memory and w->room to bx exactly as in the original, but then the copies use ds:bx;
 * the original's [bp-0x14] obj slot and `dec bx` before `imul si, bx, 0x1e` (no room pointer
 * folded into the offset) are not reproduced yet. */
/* 1:8716 */
WAPSPRITE FAR *WAP_SpawnObject(WAP FAR *w, unsigned n)
{
    WAPROOM FAR *room;
    WAPOBJ FAR *obj;
    SPRITEPROC proc;
    WAPSPRITE FAR *spr;

    if (w == NULL)
        goto fail;
    if (--n >= 0x2f)
        goto fail;
    if (w->room == 0 || w->room > 0x100)
        goto fail;
    room = &w->rooms[w->room - 1];
    if ((unsigned)room->object_count <= n)
        goto fail;
    if (room->objects == NULL)
        goto fail;
    obj = &room->objects[n];
    if ((obj->flags & 0x0001) && (obj->flags & 0x1000))
        goto fail;
    if ((obj->flags & 0x0002) && (obj->flags & 0x4000))
        goto fail;
    if ((unsigned)(obj->type - 1) >= 0xff)
        proc = 0;
    else
        proc = w->object_proc[obj->type - 1];
    if (proc == 0)
        goto fail;
    spr = WAP_AddSprite(w, proc, obj->f00, obj->sprite_class);
    if (spr == NULL)
        goto fail;
    obj->flags |= 0x3000;
    spr->x = obj->x;
    spr->y = obj->y;
    spr->image = obj->image;
    spr->frame = obj->frame;
    spr->width = obj->width;
    spr->height = obj->height;
    spr->f14 = obj->f0e;
    spr->wait = obj->wait;
    spr->f1a = obj->f12;
    spr->flags = obj->sprite_flags;
    spr->draw_flags = obj->draw_flags;
    spr->f22 = obj->f18;
    spr->f24 = obj->f1a;
    spr->f26 = obj->f1c;
    spr->f28 = obj->f1e;
    spr->f2a = obj->f20;
    spr->f2c = obj->f22;
    spr->step = obj->f24;
    spr->step2 = obj->f26;
    spr->score = (unsigned)obj->score;
    spr->points = obj->points;
    spr->energy = obj->energy;
    spr->dir = obj->f2e;
    spr->f58 = obj->f30;
    spr->f5a = obj->f32;
    spr->facing = obj->f34;
    spr->gun_x = obj->f36;
    spr->gun_y = obj->f38;
    spr->f62 = obj->f3a;
    spr->damage = obj->damage;
    *(RECT FAR *)&spr->box_left = *(RECT FAR *)&obj->box_left;
    spr->obj_flags = obj->flags;
    spr->obj = obj;
    return spr;
fail:
    return NULL;
}

/* 1:89e2 */
int WAP_SpawnRoomObjects(WAP FAR *w)
{
    int count;
    unsigned n;
    unsigned r;

    if (w->room == 0 || w->room > 0x100)
        return 0;
    r = w->room - 1;
    count = 0;
    for (n = 1; (unsigned)w->rooms[r].object_count >= n; n++)
        if (WAP_SpawnObject(w, n) != NULL)
            count++;
    return count;
}

/* 1:8a4e */
BOOL WAP_StoreObject(WAP FAR *w, WAPSPRITE FAR *spr)
{
    WAPOBJ FAR *obj;

    if (spr == NULL || spr->id == -1 || !(spr->obj_flags & 0x2000))
        return FALSE;
    if (spr->obj_flags & 0x0002) {
        obj = spr->obj;
        obj->x = spr->x;
        obj->y = spr->y;
        obj->image = spr->image;
        obj->frame = spr->frame;
        obj->width = spr->width;
        obj->height = spr->height;
        obj->f0e = spr->f14;
        obj->wait = spr->wait;
        obj->f12 = spr->f1a;
        obj->sprite_flags = spr->flags;
        obj->draw_flags = spr->draw_flags;
        obj->f18 = spr->f22;
        obj->f1a = spr->f24;
        obj->f1c = spr->f26;
        obj->f1e = spr->f28;
        obj->f20 = spr->f2a;
        obj->f22 = spr->f2c;
        obj->f24 = spr->step;
        obj->f26 = spr->step2;
        obj->score = (int)spr->score;
        obj->points = spr->points;
        obj->energy = spr->energy;
        obj->f2e = spr->dir;
        obj->f30 = spr->f58;
        obj->f32 = spr->f5a;
        obj->f34 = spr->facing;
        obj->f36 = spr->gun_x;
        obj->f38 = spr->gun_y;
        obj->f3a = spr->f62;
        obj->damage = spr->damage;
        *(RECT FAR *)&obj->box_left = *(RECT FAR *)&spr->box_left;
        obj->flags = spr->obj_flags;
        obj->f46 = spr->hit_state;
        obj->state = spr->state;
        obj->proc = (DWORD)spr->proc;
    }
    return TRUE;
}

/* 1:8bac */
int WAP_StoreAllObjects(WAP FAR *w)
{
    WAPSPRITE FAR *spr = w->sprites;
    int count = 0;
    unsigned i;

    for (i = 0; i < (unsigned)w->sprite_count; i++, spr++)
        count += WAP_StoreObject(w, spr);
    return count;
}

/* goto fail (one `xor ax,ax` at the end, no push ss / pop ds), the tile read into a local and k
 * incremented before the call, `i = 0, drawn = 0` (same type: one 32-bit store), and drawn kept
 * live past the loop by a use the compiler folds away later; that last one decides which of
 * pat's stack slots drawn and i get. */
/* 1:8bfc */
BOOL WAP_SetRoom(WAP FAR *w, unsigned r)
{
    int drawn;
    int i;
    unsigned img, row, k, col, tile;
    int x, y;
    WAPPAT FAR *pat;

    if (r == 0 || r > 0x100)
        goto fail;
    r--;
    if (w->rooms[r].index == -1)
        goto fail;
    if (w->rooms[r].under_room != 0)
        WAP_DrawRoomLayer(w, w->rooms[r].under_room);
    img = w->rooms[r].tile_image;
    if (img == 0)
        goto fail;
    img--;
    if (w->images[img].slot == -1)
        goto fail;
    if (w->images[img].width != w->tile_width || w->images[img].height != w->tile_height)
        goto fail;
    img++;
    y = (w->tile_height >> 1) + w->map_top - 1;
    k = 0;
    for (row = 0; row < w->map_rows; row++) {
        x = (w->tile_width >> 1) + w->map_left - 1;
        for (col = 0; col < w->map_cols; col++) {
            tile = w->rooms[r].tile_map[k];
            k++;
            pat = WAP_AddPat(w, x, y, img, tile);
            if (pat == NULL)
                goto fail;
            pat->draw_flags |= 1;
            pat->flags |= 1;
            x += w->tile_width;
        }
        y += w->tile_height;
    }
    w->room = r + 1;
    w->full_redraw = 1;
    for (i = 0, drawn = 0; i < w->pat_count; i++) {
        if (w->pats[i].index == -1)
            continue;
        if (w->pats[i].draw_flags & 1)
            drawn += WAP_DrawPatNoClip(w, &w->pats[i]);
        else
            drawn += WAP_DrawPat(w, &w->pats[i]);
    }
    WAP_CopyPage(w, 1, 2);
    return drawn >= 0 ? TRUE : TRUE;
fail:
    return FALSE;
}

/* differs: only the clamp of (cc, rr) at the top of the inner loop: the original loads rr, then
 * cc, clamps both and then stores ocol (and compares `cmp map_cols, cx; ja`); every order of the two
 * ternaries tried loads and clamps one after the other. k is int here (unsigned puts its zero
 * store after rr's and cc's). Otherwise as WAP_SetRoom. */
/* 1:8e04 */
BOOL WAP_ChangeRoom(WAP FAR *w, unsigned r)
{
    unsigned img, row, col, tile;
    int k, x, y, rr, cc;
    int ocol;
    int orow;
    WAPPAT FAR *pat;
    int i;
    int drawn;

    if (r == 0 || r > 0x100)
        goto fail;
    r--;
    if (w->rooms[r].index == -1)
        goto fail;
    if (w->rooms[r].under_room != 0)
        WAP_DrawRoomLayer(w, w->rooms[r].under_room);
    img = w->rooms[r].tile_image;
    if (img == 0)
        goto fail;
    img--;
    if (w->images[img].slot == -1)
        goto fail;
    if (w->images[img].width != w->tile_width || w->images[img].height != w->tile_height)
        goto fail;
    img++;
    y = (w->tile_height >> 1) + w->map_top - 1;
    k = 0;
    rr = 0;
    cc = 0;
    for (row = 0; row < w->map_rows; row++) {
        x = (w->tile_width >> 1) + w->map_left - 1;
        for (col = 0; col < w->map_cols; col++) {
            orow = rr < 0 ? 0 : rr;
            ocol = cc < 0 ? 0 : cc;
            if (w->map_cols <= (unsigned)ocol)
                ocol = w->map_cols - 1;
            if (w->map_rows <= (unsigned)orow)
                orow = w->map_rows - 1;
            tile = w->rooms[r].tile_map[k];
            k++;
            if (w->rooms[w->room - 1].tile_map[w->map_cols * orow + ocol] != tile) {
                pat = WAP_AddPat(w, x, y, img, tile);
                if (pat == NULL)
                    goto fail;
                pat->draw_flags |= 1;
                pat->flags |= 1;
            }
            x += w->tile_width;
            cc++;
        }
        y += w->tile_height;
        cc = 0;
        rr++;
    }
    w->room = r + 1;
    w->full_redraw = 1;
    for (i = 0, drawn = 0; i < w->pat_count; i++) {
        if (w->pats[i].index == -1)
            continue;
        if (w->pats[i].draw_flags & 1)
            drawn += WAP_DrawPatNoClip(w, &w->pats[i]);
        else
            drawn += WAP_DrawPat(w, &w->pats[i]);
    }
    WAP_CopyPage(w, 1, 2);
    return drawn >= 0 ? TRUE : TRUE;
fail:
    return FALSE;
}

/* as WAP_SetRoom */
/* 1:9084 */
BOOL WAP_DrawRoomLayer(WAP FAR *w, unsigned r)
{
    int drawn;
    int i;
    unsigned img, row, k, col, tile;
    int x, y;
    WAPPAT FAR *pat;

    if (r == 0 || r > 0x100)
        goto fail;
    r--;
    if (w->rooms[r].index == -1)
        goto fail;
    img = w->rooms[r].tile_image;
    if (img == 0)
        goto fail;
    img--;
    if (w->images[img].slot == -1)
        goto fail;
    if (w->images[img].width != w->tile_width || w->images[img].height != w->tile_height)
        goto fail;
    img++;
    y = (w->tile_height >> 1) + w->map_top - 1;
    k = 0;
    for (row = 0; row < w->map_rows; row++) {
        x = (w->tile_width >> 1) + w->map_left - 1;
        for (col = 0; col < w->map_cols; col++) {
            tile = w->rooms[r].tile_map[k];
            k++;
            pat = WAP_AddPat(w, x, y, img, tile);
            if (pat == NULL)
                goto fail;
            pat->draw_flags |= 1;
            pat->flags |= 1;
            x += w->tile_width;
        }
        y += w->tile_height;
    }
    i = 0;
    drawn = 0;
    for (; i < w->pat_count; i++) {
        if (w->pats[i].index == -1)
            continue;
        if (w->pats[i].draw_flags & 1)
            drawn += WAP_DrawPatNoClip(w, &w->pats[i]);
        else
            drawn += WAP_DrawPat(w, &w->pats[i]);
    }
    return drawn >= 0 ? TRUE : TRUE;
fail:
    return FALSE;
}

/* 1:9222 */
int WAP_GetRoomUp(WAP FAR *w)
{
    unsigned r = w->room;

    if (r == 0)
        return 0;
    r--;
    if (w->rooms[r].index == -1)
        return 0;
    return w->rooms[r].room_up;
}

/* 1:9256 */
int WAP_GetRoomDown(WAP FAR *w)
{
    unsigned r = w->room;

    if (r == 0)
        return 0;
    r--;
    if (w->rooms[r].index == -1)
        return 0;
    return w->rooms[r].room_down;
}

/* 1:928a */
int WAP_GetRoomRight(WAP FAR *w)
{
    unsigned r = w->room;

    if (r == 0)
        return 0;
    r--;
    if (w->rooms[r].index == -1)
        return 0;
    return w->rooms[r].room_right;
}

/* 1:92be */
int WAP_GetRoomLeft(WAP FAR *w)
{
    unsigned r = w->room;

    if (r == 0)
        return 0;
    r--;
    if (w->rooms[r].index == -1)
        return 0;
    return w->rooms[r].room_left;
}
