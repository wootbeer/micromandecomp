/* E_rooms.c: WAP engine, 1:75AE to 1:92F2 of MICRO1.EXE.
 *
 * Sprite collisions, the rooms (MICRO1.RMP), the room objects that become sprites, and drawing a
 * room's tiles into the pattern list. See docs/fields/E.md for the fields and the RMP format.
 */
#include "wap.h"

#include <string.h>

/* little-endian reads from a file image (the RMP records are not word aligned) */
#define RD16(p) ((int16_t)((uint16_t)((const uint8_t *)(p))[0] | (uint16_t)((const uint8_t *)(p))[1] << 8))
#define RD32(p) ((int32_t)((uint32_t)(uint16_t)RD16(p) | (uint32_t)(uint16_t)RD16((const uint8_t *)(p) + 2) << 16))

/* The hit box of a sprite, as the original's (inlined) macro computed it: the box f_c2..f_c8 is
 * relative to the top left of the sprite's image, which is centred on (f04, f06). */
#define SPR_LEFT0(s) ((int16_t)((s)->x - ((uint16_t)(s)->width >> 1) + 1))
#define SPR_TOP0(s) ((int16_t)((s)->y - ((uint16_t)(s)->height >> 1) + 1))

/* the box's width, height and centre (16-bit arithmetic, signed halving as `/ 2`) */
#define SPR_BOX(s, w, h, cx, cy)                                         \
    do {                                                                 \
        int16_t l_ = (int16_t)(SPR_LEFT0(s) + (s)->box_left);                 \
        int16_t r_ = (int16_t)(SPR_LEFT0(s) + (s)->box_right);                 \
        int16_t t_ = (int16_t)(SPR_TOP0(s) + (s)->box_top);                  \
        int16_t b_ = (int16_t)(SPR_TOP0(s) + (s)->box_bottom);                  \
        (w) = (int16_t)(r_ - l_ + 1);                                    \
        (h) = (int16_t)(b_ - t_ + 1);                                    \
        (cx) = (int16_t)((int16_t)(l_ + r_) / 2);                        \
        (cy) = (int16_t)((int16_t)(t_ + b_) / 2);                        \
    } while (0)

/* two boxes overlap when their centres are closer than half their sizes, on both axes */
#define BOXES_TOUCH(w1, h1, cx1, cy1, w2, h2, cx2, cy2)                                    \
    ((int16_t)((w1) / 2 + (w2) / 2) > (int16_t)((cx2) > (cx1) ? (cx2) - (cx1) : (cx1) - (cx2)) && \
     (int16_t)((h1) / 2 + (h2) / 2) > (int16_t)((cy2) > (cy1) ? (cy2) - (cy1) : (cy1) - (cy2)))

/* the point (x, y) inside the box of s */
#define POINT_IN_SPR(s, x, y)                                                    \
    ((int16_t)(SPR_LEFT0(s) + (s)->box_left) <= (x) && (int16_t)(SPR_LEFT0(s) + (s)->box_right) >= (x) && \
     (int16_t)(SPR_TOP0(s) + (s)->box_top) <= (y) && (int16_t)(SPR_TOP0(s) + (s)->box_bottom) >= (y))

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

/* 1:75AE
 * The collisions between the sprite classes, once a frame. Class 1 holds the player; the classes
 * (WAP_InitSprites' counts) are 0: 3, 1: 1, 2: 6, 3: 15, 4: 6, 5: 5, 6: 2 in MicroMan.
 *   1. every class-1 sprite against every class-0 and class-2 sprite (box against box)
 *   2. every class-4 sprite that does damage against the class-1 sprites (its point in their box)
 *   3. every class-3 sprite that does damage against classes 0 and 2 (its point in their box)
 *   4. every class-5 sprite that does damage against classes 0, 2 and 1 (box against box)
 * Sprite flags (f1c): 0x01 used up, 0x0C touching it calls its own "hit" handler, 0x10 can't be
 * hurt, 0x80 bounces shots back. */
int16_t WAP_CheckCollisions(WAP *w)
{
    WAPSPRITE *a, *b;
    uint16_t i, j;
    int16_t aw, ah, acx, acy;   /* the box of a */
    int16_t bw, bh, bcx, bcy;   /* the box of b */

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
            if (!BOXES_TOUCH(aw, ah, acx, acy, bw, bh, bcx, bcy))
                continue;
            if (b->flags & 0x0c) {
                if (b->proc_hit == 0)
                    continue;
                b->proc = b->proc_hit;
                b->hit_x = (int16_t)((int16_t)(bcx + acx) / 2);
                b->hit_y = (int16_t)((int16_t)(bcy + acy) / 2);
                b->touched_by = a;
                b->wait = 0;
            } else {
                if (a->flags & 0x10)
                    continue;
                if (b->damage == 0)
                    continue;
                SPR_HURT(a, b->damage, (int16_t)((int16_t)(bcx + acx) / 2),
                         (int16_t)((int16_t)(bcy + acy) / 2));
            }
        }

        b = w->class3_sprites;
        for (j = 0; j < w->class3_size; j++, b++) {
            if (b->id == -1)
                continue;
            SPR_BOX(b, bw, bh, bcx, bcy);
            if (!BOXES_TOUCH(aw, ah, acx, acy, bw, bh, bcx, bcy))
                continue;
            if (b->flags & 0x0c) {
                if (b->proc_hit == 0)
                    continue;
                /* unlike class 0, f8e is not set here */
                b->proc = b->proc_hit;
                b->hit_x = (int16_t)((int16_t)(bcx + acx) / 2);
                b->hit_y = (int16_t)((int16_t)(bcy + acy) / 2);
                b->wait = 0;
            } else {
                if (a->flags & 0x10)
                    continue;
                if (b->damage == 0)
                    continue;
                SPR_HURT(a, b->damage, (int16_t)((int16_t)(bcx + acx) / 2),
                         (int16_t)((int16_t)(bcy + acy) / 2));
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
                    a->f92->score += (uint32_t)(uint16_t)b->points;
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
                    a->f92->score += (uint32_t)(uint16_t)b->points;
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
            if (!BOXES_TOUCH(aw, ah, acx, acy, bw, bh, bcx, bcy))
                continue;
            SPR_HURT(b, a->damage, (int16_t)((int16_t)(bcx + acx) / 2),
                     (int16_t)((int16_t)(acy + bcy) / 2));
        }

        b = w->class3_sprites;
        for (j = 0; j < w->class3_size; j++, b++) {
            if (b->id == -1 || (b->flags & 0x10))
                continue;
            SPR_BOX(b, bw, bh, bcx, bcy);
            if (!BOXES_TOUCH(aw, ah, acx, acy, bw, bh, bcx, bcy))
                continue;
            SPR_HURT(b, a->damage, (int16_t)((int16_t)(bcx + acx) / 2),
                     (int16_t)((int16_t)(acy + bcy) / 2));
        }

        b = w->class1_sprites;
        for (j = 0; j < w->class1_size; j++, b++) {
            if (b->id == -1 || (b->flags & 0x10))
                continue;
            SPR_BOX(b, bw, bh, bcx, bcy);
            if (!BOXES_TOUCH(aw, ah, acx, acy, bw, bh, bcx, bcy))
                continue;
            b->energy -= a->damage;
            b->hit_x = (int16_t)((int16_t)(bcx + acx) / 2);
            b->hit_y = (int16_t)((int16_t)(acy + bcy) / 2);
            b->proc = b->energy > 0 ? b->proc_hit : b->proc_killed;
            if (b->proc == 0)
                b->proc = b->proc_default;
            b->wait = 0;                 /* here even when no handler was set */
        }
    }
    return 1;
}

/* 1:82C4 */
BOOL WAP_InitRooms(WAP *w, int16_t arg)
{
    int i;

    if (w == NULL)
        return FALSE;
    w->f4bc8 = arg;
    w->room_count = 0;               /* rooms loaded */
    w->room = 0xffff;          /* current room: none */
    for (i = 0; i < 256; i++) {
        w->rooms[i].index = -1;
        w->rooms[i].tile_map_mem = 0;
        w->rooms[i].objects_mem = 0;
    }
    return TRUE;
}

/* 1:8314
 * Reads MICRO1.RMP: the map geometry, 256 tile records, 256 room records, then each room's tile map
 * and objects. Returns the number of rooms, or 0 if anything fails (whatever was allocated stays). */
uint16_t WAP_LoadRooms(WAP *w, LPCSTR path)
{
    HFILE f;
    HGLOBAL hbuf;
    uint8_t *buf;
    uint8_t *rec;
    WAPROOM *room;
    uint16_t i, size;
    int32_t ofs;

    f = _lopen(path, OF_READ);
    if (f == HFILE_ERROR)
        goto fail;

    /* the header and the tile records */
    hbuf = GlobalAlloc(GMEM_FIXED, 0x1818);
    if (hbuf == 0)
        goto fail;
    buf = GlobalLock(hbuf);
    if (buf == NULL) {
        GlobalFree(hbuf);
        goto fail;
    }
    if (_lread(f, buf, 0x1818) != 0x1818)
        goto fail;
    w->room_count = 0;
    w->room = 0;
    w->tile_height = RD16(buf + 0x0c);    /* tile height */
    w->tile_width = RD16(buf + 0x0a);    /* tile width */
    w->map_rows = RD16(buf + 0x06);    /* map rows */
    w->map_cols = RD16(buf + 0x08);    /* map columns */
    w->map_left = RD16(buf + 0x02);    /* map left */
    w->map_top = RD16(buf + 0x04);    /* map top */
    for (i = 0; i < 256; i++)
        memcpy(&w->tiles[i], buf + 0x18 + i * 0x18, 0x18);
    GlobalUnlock(hbuf);
    GlobalFree(hbuf);

    /* the room records */
    hbuf = GlobalAlloc(GMEM_FIXED, 0x3500);
    if (hbuf == 0)
        goto fail;
    buf = GlobalLock(hbuf);
    if (buf == NULL) {
        GlobalUnlock(hbuf);         /* sic: GlobalFree was meant */
        goto fail;
    }
    if (_lread(f, buf, 0x3500) != 0x3500)
        goto fail;
    size = (uint16_t)(w->map_rows * w->map_cols * 2);

    for (i = 0; i < 256; i++) {
        rec = buf + i * 0x35;
        room = &w->rooms[i];
        if (RD16(rec) == -1) {
            room->index = -1;
            continue;
        }
        room->index = (int16_t)i;
        w->room_count++;
        room->tile_image = RD16(rec + 0x19);   /* tile image */
        room->room_up = RD16(rec + 0x1b);   /* room above */
        room->room_down = RD16(rec + 0x1d);   /* room below */
        room->room_right = RD16(rec + 0x1f);   /* room to the right */
        room->room_left = RD16(rec + 0x21);   /* room to the left */
        room->under_room = RD16(rec + 0x23);   /* room drawn under this one */
        room->object_count = RD16(rec + 0x25);   /* object count */

        /* the tile map */
        _llseek(f, RD32(rec + 0x2d), 0);
        if (room->tile_map_mem != 0) {
            GlobalUnlock(room->tile_map_mem);
            if (GlobalFree(room->tile_map_mem) != 0)     /* sic: GlobalFree returns 0 when it worked */
                room->tile_map_mem = 0;
        }
        room->tile_map_mem = GlobalAlloc(GMEM_FIXED, size);
        if (room->tile_map_mem == 0)
            goto fail;
        room->tile_map = GlobalLock(room->tile_map_mem);
        if (_lread(f, room->tile_map, size) != size)
            goto fail;

        /* the objects */
        if (room->object_count != 0) {
            uint16_t osize;

            ofs = RD32(rec + 0x31);
            if (ofs == 0)
                goto fail;
            _llseek(f, ofs, 0);
            osize = (uint16_t)(room->object_count * 0x66);
            if (room->objects_mem != 0) {
                GlobalUnlock(room->objects_mem);
                if (GlobalFree(room->objects_mem) != 0)
                    room->objects_mem = 0;
            }
            room->objects_mem = GlobalAlloc(GMEM_FIXED, osize);
            if (room->objects_mem == 0)
                goto fail;
            room->objects = GlobalLock(room->objects_mem);
            if (_lread(f, room->objects, osize) != osize)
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

/* 1:86D6
 * Sets the procedure that makes a sprite for room objects of a type (1 to 255). */
BOOL WAP_SetObjectProc(WAP *w, SPRITEPROC proc, uint16_t type)
{
    if (w == NULL || (uint16_t)(type - 1) >= 0xff)
        return FALSE;
    w->object_proc[type - 1] = proc;
    return TRUE;
}

/* 1:8716
 * Makes a sprite for object n (1-based) of the current room, with its type's procedure, and copies
 * the object's state into it. Returns the sprite, or NULL. */
WAPSPRITE *WAP_SpawnObject(WAP *w, uint16_t n)
{
    WAPROOM *room;
    WAPOBJ *obj;
    SPRITEPROC proc;
    WAPSPRITE *spr;

    if (w == NULL)
        return NULL;
    n--;
    if (n >= 0x2f)
        return NULL;
    if (w->room == 0 || w->room > 0x100)
        return NULL;
    room = &w->rooms[w->room - 1];
    if ((uint16_t)room->object_count <= n)
        return NULL;
    if (room->objects == NULL)
        return NULL;
    obj = &room->objects[n];

    /* flags: 0x0001 with 0x1000, or 0x0002 with 0x4000: not (again) */
    if ((obj->flags & 0x0001) && (obj->flags & 0x1000))
        return NULL;
    if ((obj->flags & 0x0002) && (obj->flags & 0x4000))
        return NULL;

    if ((uint16_t)(obj->type - 1) < 0xff)
        proc = w->object_proc[obj->type - 1];
    else
        proc = 0;
    if (proc == 0)
        return NULL;

    spr = WAP_AddSprite(w, proc, obj->f00, obj->sprite_class);
    if (spr == NULL)
        return NULL;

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
    spr->score = (uint32_t)(uint16_t)obj->score;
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
    spr->box_left = obj->box_left;        /* the hit box, four words */
    spr->box_top = obj->box_top;
    spr->box_right = obj->box_right;
    spr->box_bottom = obj->box_bottom;
    spr->obj_flags = obj->flags;
    spr->obj = obj;
    return spr;
}

/* 1:89E2
 * Makes the sprites for every object of the current room. Returns how many were made. */
int16_t WAP_SpawnRoomObjects(WAP *w)
{
    int16_t count = 0;
    uint16_t n;
    uint16_t r;

    if (w->room == 0 || w->room > 0x100)
        return 0;
    r = w->room - 1;
    for (n = 1; (uint16_t)w->rooms[r].object_count >= n; n++)
        if (WAP_SpawnObject(w, n) != NULL)
            count++;
    return count;
}

/* 1:8A4E
 * Copies a room object's sprite back into its object record, so the room remembers it. Only sprites
 * made from objects (f20 & 0x2000) count; only those flagged 0x0002 are written back. */
BOOL WAP_StoreObject(WAP *w, WAPSPRITE *spr)
{
    WAPOBJ *obj;

    (void)w;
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
        obj->score = (int16_t)spr->score;   /* the low word */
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
        obj->box_left = spr->box_left;
        obj->box_top = spr->box_top;
        obj->box_right = spr->box_right;
        obj->box_bottom = spr->box_bottom;
        obj->flags = spr->obj_flags;
        obj->f46 = spr->hit_state;
        obj->state = spr->state;
        obj->proc = (uint32_t)(uintptr_t)spr->proc;           /* the sprite's current behaviour */
    }
    return TRUE;
}

/* 1:8BAC
 * WAP_StoreObject for every sprite. Returns how many were room objects. */
int16_t WAP_StoreAllObjects(WAP *w)
{
    WAPSPRITE *spr = w->sprites;
    int16_t count = 0;
    uint16_t i;

    for (i = 0; i < w->sprite_count; i++, spr++)
        count += WAP_StoreObject(w, spr);
    return count;
}

/* 1:8BFC
 * Makes room `r` (1-based) the current room: its under-room first, then a pattern for every tile
 * of its map, all patterns drawn, and the page shown. */
BOOL WAP_SetRoom(WAP *w, uint16_t r)
{
    WAPROOM *room;
    WAPPAT *pat;
    uint16_t img, row, col, k;
    int16_t x, y;
    uint16_t i;
    int16_t drawn;

    if (r == 0 || r > 0x100)
        return FALSE;
    r--;
    room = &w->rooms[r];
    if (room->index == -1)
        return FALSE;
    if (room->under_room != 0)
        WAP_DrawRoomLayer(w, room->under_room);
    img = room->tile_image;
    if (img == 0)
        return FALSE;
    img--;
    if (w->images[img].slot == -1)
        return FALSE;
    if (w->images[img].width != w->tile_width || w->images[img].height != w->tile_height)
        return FALSE;
    img++;

    /* the tiles' centres */
    y = (int16_t)((w->tile_height >> 1) + w->map_top - 1);
    k = 0;
    for (row = 0; row < w->map_rows; row++) {
        x = (int16_t)((w->tile_width >> 1) + w->map_left - 1);
        for (col = 0; col < w->map_cols; col++) {
            pat = WAP_AddPat(w, x, y, img, room->tile_map[k++]);
            if (pat == NULL)
                return FALSE;
            pat->draw_flags |= 1;
            pat->flags |= 1;
            x += w->tile_width;
        }
        y += w->tile_height;
    }
    w->room = r + 1;
    w->full_redraw = 1;

    drawn = 0;     /* counted but not used */
    for (i = 0; i < w->pat_count; i++) {
        pat = &w->pats[i];
        if (pat->index == -1)
            continue;
        if (pat->draw_flags & 1)
            drawn += WAP_DrawPatNoClip(w, pat);
        else
            drawn += WAP_DrawPat(w, pat);
    }
    (void)drawn;
    WAP_CopyPage(w, 1, 2);
    return TRUE;
}

/* 1:8E04
 * Changes to room `r` (1-based) from the current room: like WAP_SetRoom, but only the tiles that
 * differ from the current room's get a pattern. The game calls it on leaving by an edge. */
BOOL WAP_ChangeRoom(WAP *w, uint16_t r)
{
    WAPROOM *room;
    WAPPAT *pat;
    uint16_t img, row, col, k, tile;
    int16_t x, y, rr, cc, orow, ocol;
    uint16_t i;
    int16_t drawn;

    if (r == 0 || r > 0x100)
        return FALSE;
    r--;
    room = &w->rooms[r];
    if (room->index == -1)
        return FALSE;
    if (room->under_room != 0)
        WAP_DrawRoomLayer(w, room->under_room);
    img = room->tile_image;
    if (img == 0)
        return FALSE;
    img--;
    if (w->images[img].slot == -1)
        return FALSE;
    if (w->images[img].width != w->tile_width || w->images[img].height != w->tile_height)
        return FALSE;
    img++;

    y = (int16_t)((w->tile_height >> 1) + w->map_top - 1);
    k = 0;
    rr = 0;
    cc = 0;
    for (row = 0; row < w->map_rows; row++) {
        x = (int16_t)((w->tile_width >> 1) + w->map_left - 1);
        for (col = 0; col < w->map_cols; col++) {
            /* the same place in the current room's map, kept inside it */
            ocol = cc < 0 ? 0 : cc;
            orow = rr < 0 ? 0 : rr;
            if (w->map_cols <= (uint16_t)ocol)
                ocol = (int16_t)(w->map_cols - 1);
            if (w->map_rows <= (uint16_t)orow)
                orow = (int16_t)(w->map_rows - 1);
            tile = room->tile_map[k++];
            /* the current room is assumed set (w->f4bba 1 to 256) */
            if (w->rooms[w->room - 1].tile_map[(uint16_t)(w->map_cols * (uint16_t)orow) + (uint16_t)ocol] != tile) {
                pat = WAP_AddPat(w, x, y, img, tile);
                if (pat == NULL)
                    return FALSE;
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

    drawn = 0;     /* counted but not used */
    for (i = 0; i < w->pat_count; i++) {
        pat = &w->pats[i];
        if (pat->index == -1)
            continue;
        if (pat->draw_flags & 1)
            drawn += WAP_DrawPatNoClip(w, pat);
        else
            drawn += WAP_DrawPat(w, pat);
    }
    (void)drawn;
    WAP_CopyPage(w, 1, 2);
    return TRUE;
}

/* 1:9084
 * Draws room `r` (1-based) as a layer under the room being set: a pattern for every tile of its
 * map, then all patterns drawn. The current room does not change and the page is not shown. */
BOOL WAP_DrawRoomLayer(WAP *w, uint16_t r)
{
    WAPROOM *room;
    WAPPAT *pat;
    uint16_t img, row, col, k;
    int16_t x, y;
    uint16_t i;
    int16_t drawn;

    if (r == 0 || r > 0x100)
        return FALSE;
    r--;
    room = &w->rooms[r];
    if (room->index == -1)
        return FALSE;
    img = room->tile_image;
    if (img == 0)
        return FALSE;
    img--;
    if (w->images[img].slot == -1)
        return FALSE;
    if (w->images[img].width != w->tile_width || w->images[img].height != w->tile_height)
        return FALSE;
    img++;

    y = (int16_t)((w->tile_height >> 1) + w->map_top - 1);
    k = 0;
    for (row = 0; row < w->map_rows; row++) {
        x = (int16_t)((w->tile_width >> 1) + w->map_left - 1);
        for (col = 0; col < w->map_cols; col++) {
            pat = WAP_AddPat(w, x, y, img, room->tile_map[k++]);
            if (pat == NULL)
                return FALSE;
            pat->draw_flags |= 1;
            pat->flags |= 1;
            x += w->tile_width;
        }
        y += w->tile_height;
    }

    drawn = 0;     /* counted but not used */
    for (i = 0; i < w->pat_count; i++) {
        pat = &w->pats[i];
        if (pat->index == -1)
            continue;
        if (pat->draw_flags & 1)
            drawn += WAP_DrawPatNoClip(w, pat);
        else
            drawn += WAP_DrawPat(w, pat);
    }
    (void)drawn;
    return TRUE;
}

/* The current room's neighbours (1-based room numbers, 0 for none). Only "no room" (0) is checked:
 * with the 0xFFFF that WAP_InitRooms leaves, the original read outside the room table. */

/* 1:9222 */
int16_t WAP_GetRoomUp(WAP *w)
{
    uint16_t r = w->room;

    if (r == 0)
        return 0;
    r--;
    if (w->rooms[r].index == -1)
        return 0;
    return w->rooms[r].room_up;
}

/* 1:9256 */
int16_t WAP_GetRoomDown(WAP *w)
{
    uint16_t r = w->room;

    if (r == 0)
        return 0;
    r--;
    if (w->rooms[r].index == -1)
        return 0;
    return w->rooms[r].room_down;
}

/* 1:928A */
int16_t WAP_GetRoomRight(WAP *w)
{
    uint16_t r = w->room;

    if (r == 0)
        return 0;
    r--;
    if (w->rooms[r].index == -1)
        return 0;
    return w->rooms[r].room_right;
}

/* 1:92BE */
int16_t WAP_GetRoomLeft(WAP *w)
{
    uint16_t r = w->room;

    if (r == 0)
        return 0;
    r--;
    if (w->rooms[r].index == -1)
        return 0;
    return w->rooms[r].room_left;
}
