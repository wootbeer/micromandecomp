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
#define SPR_LEFT0(s) ((int16_t)((s)->f04 - ((uint16_t)(s)->f10 >> 1) + 1))
#define SPR_TOP0(s) ((int16_t)((s)->f06 - ((uint16_t)(s)->f12 >> 1) + 1))

/* the box's width, height and centre (16-bit arithmetic, signed halving as `/ 2`) */
#define SPR_BOX(s, w, h, cx, cy)                                         \
    do {                                                                 \
        int16_t l_ = (int16_t)(SPR_LEFT0(s) + (s)->fc2);                 \
        int16_t r_ = (int16_t)(SPR_LEFT0(s) + (s)->fc6);                 \
        int16_t t_ = (int16_t)(SPR_TOP0(s) + (s)->fc4);                  \
        int16_t b_ = (int16_t)(SPR_TOP0(s) + (s)->fc8);                  \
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
    ((int16_t)(SPR_LEFT0(s) + (s)->fc2) <= (x) && (int16_t)(SPR_LEFT0(s) + (s)->fc6) >= (x) && \
     (int16_t)(SPR_TOP0(s) + (s)->fc4) <= (y) && (int16_t)(SPR_TOP0(s) + (s)->fc8) >= (y))

/* A sprite hurt by `damage`: its health (f50) goes down, f52/f54 is where it was hit, and its
 * behaviour (fa2) becomes its "hit" (faa) or "killed" (fb2) handler, or its default (fa6) if that is
 * none. f16 (the frame timer) restarts when a handler was set. */
#define SPR_HURT(s, damage, hx, hy)                          \
    do {                                                     \
        (s)->f50 -= (damage);                                \
        (s)->f52 = (hx);                                     \
        (s)->f54 = (hy);                                     \
        (s)->fa2 = (s)->f50 > 0 ? (s)->faa : (s)->fb2;       \
        if ((s)->fa2 == 0)                                   \
            (s)->fa2 = (s)->fa6;                             \
        else                                                 \
            (s)->f16 = 0;                                    \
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
    a = w->f85f4;
    for (i = 0; i < w->f85ce; i++, a++) {
        if (a->f00 == -1)
            continue;
        SPR_BOX(a, aw, ah, acx, acy);

        b = w->f85f0;
        for (j = 0; j < w->f85cc; j++, b++) {
            if (b->f00 == -1)
                continue;
            SPR_BOX(b, bw, bh, bcx, bcy);
            if (!BOXES_TOUCH(aw, ah, acx, acy, bw, bh, bcx, bcy))
                continue;
            if (b->f1c & 0x0c) {
                if (b->faa == 0)
                    continue;
                b->fa2 = b->faa;
                b->f52 = (int16_t)((int16_t)(bcx + acx) / 2);
                b->f54 = (int16_t)((int16_t)(bcy + acy) / 2);
                b->f8e = a;
                b->f16 = 0;
            } else {
                if (a->f1c & 0x10)
                    continue;
                if (b->f64 == 0)
                    continue;
                SPR_HURT(a, b->f64, (int16_t)((int16_t)(bcx + acx) / 2),
                         (int16_t)((int16_t)(bcy + acy) / 2));
            }
        }

        b = w->f85f8;
        for (j = 0; j < w->f85d0; j++, b++) {
            if (b->f00 == -1)
                continue;
            SPR_BOX(b, bw, bh, bcx, bcy);
            if (!BOXES_TOUCH(aw, ah, acx, acy, bw, bh, bcx, bcy))
                continue;
            if (b->f1c & 0x0c) {
                if (b->faa == 0)
                    continue;
                /* unlike class 0, f8e is not set here */
                b->fa2 = b->faa;
                b->f52 = (int16_t)((int16_t)(bcx + acx) / 2);
                b->f54 = (int16_t)((int16_t)(bcy + acy) / 2);
                b->f16 = 0;
            } else {
                if (a->f1c & 0x10)
                    continue;
                if (b->f64 == 0)
                    continue;
                SPR_HURT(a, b->f64, (int16_t)((int16_t)(bcx + acx) / 2),
                         (int16_t)((int16_t)(bcy + acy) / 2));
            }
        }
    }

    /* 2. class 4 (its centre point) against class 1 */
    a = w->f8600;
    for (i = 0; i < w->f85d4; i++, a++) {
        if (a->f00 == -1 || a->f64 == 0)
            continue;
        b = w->f85f4;
        for (j = 0; j < w->f85ce; j++, b++) {
            if (b->f00 == -1 || (b->f1c & 0x10))
                continue;
            if (!POINT_IN_SPR(b, a->f04, a->f06))
                continue;
            SPR_HURT(b, a->f64, a->f04, a->f06);
            a->f1c |= 1;
            break;
        }
    }

    /* 3. class 3 (its centre point) against classes 0 and 2 */
    a = w->f85fc;
    for (i = 0; i < w->f85d2; i++, a++) {
        if (a->f00 == -1 || a->f64 == 0)
            continue;

        b = w->f85f0;
        for (j = 0; j < w->f85cc; j++, b++) {
            if (b->f00 == -1 || (b->f1c & 0x10))
                continue;
            if (!POINT_IN_SPR(b, a->f04, a->f06))
                continue;
            b->f52 = a->f04;
            b->f54 = a->f06;
            if (b->f1c & 0x80) {
                j = w->f85cc;           /* last pass */
                if (a->fb2 != 0)
                    a->fa2 = a->fb2;
                else
                    a->f1c |= 1;
                continue;
            }
            b->f50 -= a->f64;
            if (b->f50 > 0) {
                b->fa2 = b->faa;
            } else {
                b->fa2 = b->fb2;
                if (a->f92 != 0)        /* the shot's owner scores b's points */
                    a->f92->f4a += (uint32_t)(uint16_t)b->f4e;
            }
            if (b->fa2 == 0)
                b->fa2 = b->fa6;
            b->f16 = 0;
            a->f1c |= 1;
            j = w->f85cc;
        }

        b = w->f85f8;
        for (j = 0; j < w->f85d0; j++, b++) {
            if (b->f00 == -1 || (b->f1c & 0x10))
                continue;
            if (!POINT_IN_SPR(b, a->f04, a->f06))
                continue;
            if (b->f1c & 0x80) {
                /* bug kept: the count of class 0, not class 2, ends the loop, so with more class-2
                 * than class-0 sprites the bounced shot goes on to the next class-2 sprites */
                j = w->f85cc;
                if (a->fb2 != 0)
                    a->fa2 = a->fb2;
                else
                    a->f1c |= 1;
                continue;
            }
            b->f52 = a->f04;
            b->f54 = a->f06;
            b->f50 -= a->f64;
            if (b->f50 > 0) {
                b->fa2 = b->faa;
            } else {
                b->fa2 = b->fb2;
                if (a->f92 != 0)
                    a->f92->f4a += (uint32_t)(uint16_t)b->f4e;
            }
            if (b->fa2 == 0)
                b->fa2 = b->fa6;
            b->f16 = 0;
            a->f1c |= 1;
            j = w->f85d0;
        }
    }

    /* 4. class 5 against classes 0, 2 and 1 */
    a = w->f8604;
    for (i = 0; i < w->f85d6; i++, a++) {
        if (a->f00 == -1 || a->f64 == 0)
            continue;
        SPR_BOX(a, aw, ah, acx, acy);

        b = w->f85f0;
        for (j = 0; j < w->f85cc; j++, b++) {
            if (b->f00 == -1 || (b->f1c & 0x10))
                continue;
            SPR_BOX(b, bw, bh, bcx, bcy);
            if (!BOXES_TOUCH(aw, ah, acx, acy, bw, bh, bcx, bcy))
                continue;
            SPR_HURT(b, a->f64, (int16_t)((int16_t)(bcx + acx) / 2),
                     (int16_t)((int16_t)(acy + bcy) / 2));
        }

        b = w->f85f8;
        for (j = 0; j < w->f85d0; j++, b++) {
            if (b->f00 == -1 || (b->f1c & 0x10))
                continue;
            SPR_BOX(b, bw, bh, bcx, bcy);
            if (!BOXES_TOUCH(aw, ah, acx, acy, bw, bh, bcx, bcy))
                continue;
            SPR_HURT(b, a->f64, (int16_t)((int16_t)(bcx + acx) / 2),
                     (int16_t)((int16_t)(acy + bcy) / 2));
        }

        b = w->f85f4;
        for (j = 0; j < w->f85ce; j++, b++) {
            if (b->f00 == -1 || (b->f1c & 0x10))
                continue;
            SPR_BOX(b, bw, bh, bcx, bcy);
            if (!BOXES_TOUCH(aw, ah, acx, acy, bw, bh, bcx, bcy))
                continue;
            b->f50 -= a->f64;
            b->f52 = (int16_t)((int16_t)(bcx + acx) / 2);
            b->f54 = (int16_t)((int16_t)(acy + bcy) / 2);
            b->fa2 = b->f50 > 0 ? b->faa : b->fb2;
            if (b->fa2 == 0)
                b->fa2 = b->fa6;
            b->f16 = 0;                 /* here even when no handler was set */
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
    w->f4bb8 = 0;               /* rooms loaded */
    w->f4bba = 0xffff;          /* current room: none */
    for (i = 0; i < 256; i++) {
        w->rooms[i].f00 = -1;
        w->rooms[i].f12 = 0;
        w->rooms[i].f18 = 0;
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
    w->f4bb8 = 0;
    w->f4bba = 0;
    w->f4bbc = RD16(buf + 0x0c);    /* tile height */
    w->f4bbe = RD16(buf + 0x0a);    /* tile width */
    w->f4bc4 = RD16(buf + 0x06);    /* map rows */
    w->f4bc6 = RD16(buf + 0x08);    /* map columns */
    w->f4bc0 = RD16(buf + 0x02);    /* map left */
    w->f4bc2 = RD16(buf + 0x04);    /* map top */
    for (i = 0; i < 256; i++)
        memcpy(&w->f4fca[i], buf + 0x18 + i * 0x18, 0x18);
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
    size = (uint16_t)(w->f4bc4 * w->f4bc6 * 2);

    for (i = 0; i < 256; i++) {
        rec = buf + i * 0x35;
        room = &w->rooms[i];
        if (RD16(rec) == -1) {
            room->f00 = -1;
            continue;
        }
        room->f00 = (int16_t)i;
        w->f4bb8++;
        room->f02 = RD16(rec + 0x19);   /* tile image */
        room->f04 = RD16(rec + 0x1b);   /* room above */
        room->f06 = RD16(rec + 0x1d);   /* room below */
        room->f08 = RD16(rec + 0x1f);   /* room to the right */
        room->f0a = RD16(rec + 0x21);   /* room to the left */
        room->f0c = RD16(rec + 0x23);   /* room drawn under this one */
        room->f0e = RD16(rec + 0x25);   /* object count */

        /* the tile map */
        _llseek(f, RD32(rec + 0x2d), 0);
        if (room->f12 != 0) {
            GlobalUnlock(room->f12);
            if (GlobalFree(room->f12) != 0)     /* sic: GlobalFree returns 0 when it worked */
                room->f12 = 0;
        }
        room->f12 = GlobalAlloc(GMEM_FIXED, size);
        if (room->f12 == 0)
            goto fail;
        room->f14 = GlobalLock(room->f12);
        if (_lread(f, room->f14, size) != size)
            goto fail;

        /* the objects */
        if (room->f0e != 0) {
            uint16_t osize;

            ofs = RD32(rec + 0x31);
            if (ofs == 0)
                goto fail;
            _llseek(f, ofs, 0);
            osize = (uint16_t)(room->f0e * 0x66);
            if (room->f18 != 0) {
                GlobalUnlock(room->f18);
                if (GlobalFree(room->f18) != 0)
                    room->f18 = 0;
            }
            room->f18 = GlobalAlloc(GMEM_FIXED, osize);
            if (room->f18 == 0)
                goto fail;
            room->f1a = GlobalLock(room->f18);
            if (_lread(f, room->f1a, osize) != osize)
                goto fail;
        }
    }
    GlobalUnlock(hbuf);
    GlobalFree(hbuf);
    _lclose(f);
    return w->f4bb8;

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
    w->f4bca[type - 1] = proc;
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
    if (w->f4bba == 0 || w->f4bba > 0x100)
        return NULL;
    room = &w->rooms[w->f4bba - 1];
    if ((uint16_t)room->f0e <= n)
        return NULL;
    if (room->f1a == NULL)
        return NULL;
    obj = &room->f1a[n];

    /* flags: 0x0001 with 0x1000, or 0x0002 with 0x4000: not (again) */
    if ((obj->f52 & 0x0001) && (obj->f52 & 0x1000))
        return NULL;
    if ((obj->f52 & 0x0002) && (obj->f52 & 0x4000))
        return NULL;

    if ((uint16_t)(obj->f50 - 1) < 0xff)
        proc = w->f4bca[obj->f50 - 1];
    else
        proc = 0;
    if (proc == 0)
        return NULL;

    spr = WAP_AddSprite(w, proc, obj->f00, obj->f54);
    if (spr == NULL)
        return NULL;

    obj->f52 |= 0x3000;
    spr->f04 = obj->f02;
    spr->f06 = obj->f04;
    spr->f0c = obj->f06;
    spr->f0e = obj->f08;
    spr->f10 = obj->f0a;
    spr->f12 = obj->f0c;
    spr->f14 = obj->f0e;
    spr->f16 = obj->f10;
    spr->f1a = obj->f12;
    spr->f1c = obj->f14;
    spr->f1e = obj->f16;
    spr->f22 = obj->f18;
    spr->f24 = obj->f1a;
    spr->f26 = obj->f1c;
    spr->f28 = obj->f1e;
    spr->f2a = obj->f20;
    spr->f2c = obj->f22;
    spr->f2e = obj->f24;
    spr->f30 = obj->f26;
    spr->f4a = (uint32_t)(uint16_t)obj->f28;
    spr->f4e = obj->f2a;
    spr->f50 = obj->f2c;
    spr->f56 = obj->f2e;
    spr->f58 = obj->f30;
    spr->f5a = obj->f32;
    spr->f5c = obj->f34;
    spr->f5e = obj->f36;
    spr->f60 = obj->f38;
    spr->f62 = obj->f3a;
    spr->f64 = obj->f3c;
    spr->fc2 = obj->f3e;        /* the hit box, four words */
    spr->fc4 = obj->f40;
    spr->fc6 = obj->f42;
    spr->fc8 = obj->f44;
    spr->f20 = obj->f52;
    spr->f9e = obj;
    return spr;
}

/* 1:89E2
 * Makes the sprites for every object of the current room. Returns how many were made. */
int16_t WAP_SpawnRoomObjects(WAP *w)
{
    int16_t count = 0;
    uint16_t n;
    uint16_t r;

    if (w->f4bba == 0 || w->f4bba > 0x100)
        return 0;
    r = w->f4bba - 1;
    for (n = 1; (uint16_t)w->rooms[r].f0e >= n; n++)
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
    if (spr == NULL || spr->f00 == -1 || !(spr->f20 & 0x2000))
        return FALSE;
    if (spr->f20 & 0x0002) {
        obj = spr->f9e;
        obj->f02 = spr->f04;
        obj->f04 = spr->f06;
        obj->f06 = spr->f0c;
        obj->f08 = spr->f0e;
        obj->f0a = spr->f10;
        obj->f0c = spr->f12;
        obj->f0e = spr->f14;
        obj->f10 = spr->f16;
        obj->f12 = spr->f1a;
        obj->f14 = spr->f1c;
        obj->f16 = spr->f1e;
        obj->f18 = spr->f22;
        obj->f1a = spr->f24;
        obj->f1c = spr->f26;
        obj->f1e = spr->f28;
        obj->f20 = spr->f2a;
        obj->f22 = spr->f2c;
        obj->f24 = spr->f2e;
        obj->f26 = spr->f30;
        obj->f28 = (int16_t)spr->f4a;   /* the low word */
        obj->f2a = spr->f4e;
        obj->f2c = spr->f50;
        obj->f2e = spr->f56;
        obj->f30 = spr->f58;
        obj->f32 = spr->f5a;
        obj->f34 = spr->f5c;
        obj->f36 = spr->f5e;
        obj->f38 = spr->f60;
        obj->f3a = spr->f62;
        obj->f3c = spr->f64;
        obj->f3e = spr->fc2;
        obj->f40 = spr->fc4;
        obj->f42 = spr->fc6;
        obj->f44 = spr->fc8;
        obj->f52 = spr->f20;
        obj->f46 = spr->f6a;
        obj->f48 = spr->f70;
        obj->f4a = (uint32_t)(uintptr_t)spr->fa2;           /* the sprite's current behaviour */
    }
    return TRUE;
}

/* 1:8BAC
 * WAP_StoreObject for every sprite. Returns how many were room objects. */
int16_t WAP_StoreAllObjects(WAP *w)
{
    WAPSPRITE *spr = w->f85ec;
    int16_t count = 0;
    uint16_t i;

    for (i = 0; i < w->f85da; i++, spr++)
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
    if (room->f00 == -1)
        return FALSE;
    if (room->f0c != 0)
        WAP_DrawRoomLayer(w, room->f0c);
    img = room->f02;
    if (img == 0)
        return FALSE;
    img--;
    if (w->images[img].f00 == -1)
        return FALSE;
    if (w->images[img].f04 != w->f4bbe || w->images[img].f06 != w->f4bbc)
        return FALSE;
    img++;

    /* the tiles' centres */
    y = (int16_t)((w->f4bbc >> 1) + w->f4bc2 - 1);
    k = 0;
    for (row = 0; row < w->f4bc4; row++) {
        x = (int16_t)((w->f4bbe >> 1) + w->f4bc0 - 1);
        for (col = 0; col < w->f4bc6; col++) {
            pat = sub_1_1226(w, x, y, img, room->f14[k++]);
            if (pat == NULL)
                return FALSE;
            pat->f0c |= 1;
            pat->f0a |= 1;
            x += w->f4bbe;
        }
        y += w->f4bbc;
    }
    w->f4bba = r + 1;
    w->f2624 = 1;

    drawn = 0;     /* counted but not used */
    for (i = 0; i < w->f4bae; i++) {
        pat = &w->f4bb2[i];
        if (pat->f00 == -1)
            continue;
        if (pat->f0c & 1)
            drawn += sub_1_1336(w, pat);
        else
            drawn += sub_1_179a(w, pat);
    }
    (void)drawn;
    sub_1_03f0(w, 1, 2);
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
    if (room->f00 == -1)
        return FALSE;
    if (room->f0c != 0)
        WAP_DrawRoomLayer(w, room->f0c);
    img = room->f02;
    if (img == 0)
        return FALSE;
    img--;
    if (w->images[img].f00 == -1)
        return FALSE;
    if (w->images[img].f04 != w->f4bbe || w->images[img].f06 != w->f4bbc)
        return FALSE;
    img++;

    y = (int16_t)((w->f4bbc >> 1) + w->f4bc2 - 1);
    k = 0;
    rr = 0;
    cc = 0;
    for (row = 0; row < w->f4bc4; row++) {
        x = (int16_t)((w->f4bbe >> 1) + w->f4bc0 - 1);
        for (col = 0; col < w->f4bc6; col++) {
            /* the same place in the current room's map, kept inside it */
            ocol = cc < 0 ? 0 : cc;
            orow = rr < 0 ? 0 : rr;
            if (w->f4bc6 <= (uint16_t)ocol)
                ocol = (int16_t)(w->f4bc6 - 1);
            if (w->f4bc4 <= (uint16_t)orow)
                orow = (int16_t)(w->f4bc4 - 1);
            tile = room->f14[k++];
            /* the current room is assumed set (w->f4bba 1 to 256) */
            if (w->rooms[w->f4bba - 1].f14[(uint16_t)(w->f4bc6 * (uint16_t)orow) + (uint16_t)ocol] != tile) {
                pat = sub_1_1226(w, x, y, img, tile);
                if (pat == NULL)
                    return FALSE;
                pat->f0c |= 1;
                pat->f0a |= 1;
            }
            x += w->f4bbe;
            cc++;
        }
        y += w->f4bbc;
        cc = 0;
        rr++;
    }
    w->f4bba = r + 1;
    w->f2624 = 1;

    drawn = 0;     /* counted but not used */
    for (i = 0; i < w->f4bae; i++) {
        pat = &w->f4bb2[i];
        if (pat->f00 == -1)
            continue;
        if (pat->f0c & 1)
            drawn += sub_1_1336(w, pat);
        else
            drawn += sub_1_179a(w, pat);
    }
    (void)drawn;
    sub_1_03f0(w, 1, 2);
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
    if (room->f00 == -1)
        return FALSE;
    img = room->f02;
    if (img == 0)
        return FALSE;
    img--;
    if (w->images[img].f00 == -1)
        return FALSE;
    if (w->images[img].f04 != w->f4bbe || w->images[img].f06 != w->f4bbc)
        return FALSE;
    img++;

    y = (int16_t)((w->f4bbc >> 1) + w->f4bc2 - 1);
    k = 0;
    for (row = 0; row < w->f4bc4; row++) {
        x = (int16_t)((w->f4bbe >> 1) + w->f4bc0 - 1);
        for (col = 0; col < w->f4bc6; col++) {
            pat = sub_1_1226(w, x, y, img, room->f14[k++]);
            if (pat == NULL)
                return FALSE;
            pat->f0c |= 1;
            pat->f0a |= 1;
            x += w->f4bbe;
        }
        y += w->f4bbc;
    }

    drawn = 0;     /* counted but not used */
    for (i = 0; i < w->f4bae; i++) {
        pat = &w->f4bb2[i];
        if (pat->f00 == -1)
            continue;
        if (pat->f0c & 1)
            drawn += sub_1_1336(w, pat);
        else
            drawn += sub_1_179a(w, pat);
    }
    (void)drawn;
    return TRUE;
}

/* The current room's neighbours (1-based room numbers, 0 for none). Only "no room" (0) is checked:
 * with the 0xFFFF that WAP_InitRooms leaves, the original read outside the room table. */

/* 1:9222 */
int16_t WAP_GetRoomUp(WAP *w)
{
    uint16_t r = w->f4bba;

    if (r == 0)
        return 0;
    r--;
    if (w->rooms[r].f00 == -1)
        return 0;
    return w->rooms[r].f04;
}

/* 1:9256 */
int16_t WAP_GetRoomDown(WAP *w)
{
    uint16_t r = w->f4bba;

    if (r == 0)
        return 0;
    r--;
    if (w->rooms[r].f00 == -1)
        return 0;
    return w->rooms[r].f06;
}

/* 1:928A */
int16_t WAP_GetRoomRight(WAP *w)
{
    uint16_t r = w->f4bba;

    if (r == 0)
        return 0;
    r--;
    if (w->rooms[r].f00 == -1)
        return 0;
    return w->rooms[r].f08;
}

/* 1:92BE */
int16_t WAP_GetRoomLeft(WAP *w)
{
    uint16_t r = w->f4bba;

    if (r == 0)
        return 0;
    r--;
    if (w->rooms[r].f00 == -1)
        return 0;
    return w->rooms[r].f0a;
}
