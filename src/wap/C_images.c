/* WAP engine: images (MICRO1.IMG) and sprites.
 * MICRO1.EXE 1:3D26-1:4CD8 and 1:70C8-1:75AE.
 */
#include "wap.h"

#include <string.h>

/* One entry of the image directory in an IMG file (0x2E bytes, 256 of them at 0x400). */
#pragma pack(push, 1)
typedef struct {
    int16_t index;              /* 00 its own number, 0-based; -1: no image here */
    uint16_t frames;            /* 02 */
    char name[22];              /* 04 for the editor; bytes after the NUL are garbage */
    uint16_t f1a;               /* 1A always 0 in MICRO1.IMG; kept in WAPIMAGE.f08 */
    uint16_t width;             /* 1C */
    uint16_t height;            /* 1E */
    uint8_t unused[6];          /* 20 */
    uint32_t table;             /* 26 file offset of frames x uint32 offsets, then frames x uint32 sizes */
    uint32_t size;              /* 2A all the frames' bytes together */
} IMGENTRY;
#pragma pack(pop)

/* 1:3D26 */
int WAP_InitImages(WAP *w, int16_t limit)
{
    int i;

    if (w == NULL)
        return 0;
    w->f0002 = limit;
    for (i = 0; i < 256; i++) {
        WAPIMAGE *img = &w->images[i];
        img->f00 = -1;
        img->f0a = 0;
        img->f0c = 0;
        img->f0e = 0;
        img->f10 = NULL;
        img->f14 = NULL;
        img->f18 = NULL;
    }
    return 1;
}

/* 1:3D7C: loads image number `index` (1-based) of the file into image slot `slot` (1-based) */
int WAP_ReadImage(WAP *w, LPCSTR file, uint16_t index, uint16_t slot)
{
    IMGENTRY e;
    uint32_t offs[256], sizes[256];
    HFILE f = HFILE_ERROR;
    WAPIMAGE *img;
    HGLOBAL h;
    UINT bytes;
    uint32_t at, len, left;
    uint8_t *p;
    uint16_t i;
    int ok;

    if (index == 0)
        goto fail;
    index--;
    if (slot == 0)
        goto fail;
    slot--;
    if (index > 0x100)          /* original bug: allows 0x100, one past the 256 records */
        goto fail;
    if (slot > 0x100)
        goto fail;

    f = _lopen(file, OF_READ);
    if (f == HFILE_ERROR)
        goto fail;
    _llseek(f, 0x400, 0);                       /* past the palette */
    _llseek(f, (uint16_t)(index * 0x2e), 1);
    if (_lread(f, &e, 0x2e) != 0x2e)
        goto fail;
    if (e.index == -1)
        goto fail;

    w->f0000++;
    img = &w->images[slot];
    img->f00 = slot;
    img->f02 = e.frames;
    img->f04 = e.width;
    img->f06 = e.height;
    img->f08 = e.f1a;

    _llseek(f, e.table, 0);
    bytes = (uint16_t)(e.frames << 2);
    _lread(f, offs, bytes);
    _lread(f, sizes, bytes);

    /* free what the slot held. Original bug: the handle is cleared only when GlobalFree fails
     * (it returns 0 on success); it is overwritten just below anyway */
    if (img->f0a) {
        GlobalUnlock(img->f0a);
        if (GlobalFree(img->f0a))
            img->f0a = 0;
    }
    if (img->f0c) {
        GlobalUnlock(img->f0c);
        if (GlobalFree(img->f0c))
            img->f0c = 0;
    }
    if (img->f0e) {
        GlobalUnlock(img->f0e);
        if (GlobalFree(img->f0e))
            img->f0e = 0;
    }

    /* on a failure from here on, what was allocated is not freed (as the original) */
    h = GlobalAlloc(GMEM_FIXED, bytes);
    if (!h)
        goto fail;
    img->f0a = h;
    img->f10 = GlobalLock(h);
    if (img->f10 == NULL)
        goto fail;

    h = GlobalAlloc(GMEM_FIXED, bytes);
    if (!h)
        goto fail;
    img->f0c = h;
    img->f14 = GlobalLock(h);
    if (img->f14 == NULL)
        goto fail;

    h = GlobalAlloc(GMEM_FIXED, e.size);
    if (!h)
        goto fail;
    img->f0e = h;
    img->f18 = GlobalLock(h);
    if (img->f18 == NULL)
        goto fail;

    /* the frames, one after another; read in pieces of at most 32 KB */
    at = 0;
    for (i = 0; i < e.frames; i++) {
        len = sizes[i];
        _llseek(f, offs[i], 0);
        left = len;
        p = img->f18 + at;
        ok = 1;
        while (left > 0x8000) {
            if (_lread(f, p, 0x8000) != 0x8000) {
                ok = 0;
                break;
            }
            p += 0x8000;
            left -= 0x8000;
        }
        if (ok)
            ok = _lread(f, p, (uint16_t)left) == (uint16_t)left;
        if (!ok)
            goto fail;
        img->f10[i] = at;
        img->f14[i] = len;
        at += len;
    }
    _lclose(f);
    return 1;

fail:
    if (f != HFILE_ERROR)
        _lclose(f);
    return 0;
}

/* 1:4108: loads every image of an IMG file, each into the slot of its own number; returns how many */
int WAP_LoadImage(WAP *w, LPCSTR file)
{
    int16_t n = 0;
    uint16_t i;
    HFILE f;
    int ok;

    if (file[0] == 0) {
        ok = 0;
    } else {
        f = _lopen(file, OF_READ);
        if (f == HFILE_ERROR) {
            ok = 0;
        } else {
            _lclose(f);
            ok = 1;
        }
    }
    if (!ok)
        return 0;
    for (i = 1; i <= 0x100; i++)
        n += WAP_ReadImage(w, file, i, i);
    return n;
}

/* 1:416E: the sprite block, its 7 classes in memory in the order of the arguments (class 2's
 * sprites first, then class 1's, then 3 to 7); at most 64 sprites in all */
int WAP_InitSprites(WAP *w, uint16_t n2, uint16_t n1, uint16_t n3, uint16_t n4, uint16_t n5,
                    uint16_t n6, uint16_t n7, int16_t f85ca)
{
    uint16_t total, i;
    HGLOBAL h;
    WAPSPRITE *block;

    if (w == NULL)
        return 0;
    total = n2 + n1 + n3 + n4 + n5 + n6 + n7;
    if (total > 64)
        return 0;
    w->f85ca = f85ca;
    w->f85ea = 0;
    w->f85cc = n2;
    w->f85ce = n1;
    w->f85d0 = n3;
    w->f85d2 = n4;
    w->f85d4 = n5;
    w->f85d6 = n6;
    w->f85d8 = n7;
    w->f85da = total;

    h = GlobalAlloc(GMEM_FIXED, (DWORD)total * sizeof(WAPSPRITE));
    if (!h)
        return 0;
    w->f860c = GlobalLock(h);
    if (w->f860c == NULL)
        return 0;
    w->f8610 = h;
    for (i = 0; i < (uint16_t)w->f85da; i++)
        w->f860c[i].f00 = -1;

    block = w->f860c;
    w->f85ec = block;
    w->f85f0 = block;                                       /* class 2 */
    w->f85f4 = block + n2;                                  /* class 1 */
    w->f85f8 = block + (uint16_t)(n1 + n2);                 /* class 3 */
    w->f85fc = block + (uint16_t)(n3 + n1 + n2);            /* class 4 */
    w->f8600 = block + (uint16_t)(n4 + n3 + n1 + n2);       /* class 5 */
    w->f8604 = block + (uint16_t)(n5 + n4 + n3 + n1 + n2);  /* class 6 */
    w->f8608 = block + (uint16_t)(n6 + n5 + n4 + n3 + n1 + n2); /* class 7 */
    return 1;
}

/* the first sprite, the size and the count field of a class (1 to 7); NULL for another */
static WAPSPRITE *sprite_class(WAP *w, int16_t cls, uint16_t *size, int16_t **used)
{
    switch (cls) {
    case 1: *size = w->f85ce; *used = &w->f85de; return w->f85f4;
    case 2: *size = w->f85cc; *used = &w->f85dc; return w->f85f0;
    case 3: *size = w->f85d0; *used = &w->f85e0; return w->f85f8;
    case 4: *size = w->f85d2; *used = &w->f85e2; return w->f85fc;
    case 5: *size = w->f85d4; *used = &w->f85e4; return w->f8600;
    case 6: *size = w->f85d6; *used = &w->f85e6; return w->f8604;
    case 7: *size = w->f85d8; *used = &w->f85e8; return w->f8608;
    }
    return NULL;
}

/* 1:432E: takes a free sprite of the class, with its behaviour `proc`; NULL if the class is full */
WAPSPRITE *WAP_AddSprite(WAP *w, SPRITEPROC proc, int16_t f02, int16_t cls)
{
    WAPSPRITE *spr;
    uint16_t size, i;
    int16_t *used;

    if (w == NULL)
        return NULL;
    spr = sprite_class(w, cls, &size, &used);
    if (spr == NULL)
        return NULL;
    if (*used < 0)
        *used = 0;
    /* original: the class count is never increased here (only decreased when a sprite goes), so
     * this test never stops anything */
    if ((uint16_t)*used >= size)
        return NULL;
    if (size == 0)
        return NULL;
    for (i = 0; i < size; i++, spr++)
        if (spr->f00 == -1)
            break;
    if (i == size)
        return NULL;

    w->f85ea++;
    spr->f00 = i;
    spr->f02 = f02;
    spr->fa6 = proc;
    spr->fa2 = proc;
    spr->faa = 0;
    spr->fb2 = 0;
    spr->f0c = 0;
    spr->f0e = 0;
    spr->f16 = 0;
    spr->f64 = 0;
    spr->f18 = cls;
    spr->f70 = 1;
    spr->f6a = 1;
    spr->f76 = 0;
    spr->f82 = 0;
    spr->rc_e6.left = -1;
    spr->rc_d4.left = -1;
    spr->fba = -1;
    spr->f1c = 0;
    spr->f1e = 0;
    spr->f92 = 0;
    spr->f8e = 0;
    spr->f96 = 0;
    spr->f78 = 0;
    spr->f84 = 0;
    spr->f20 = 0;
    return spr;
}

/* 1:4522: frees every sprite of a class; 98: classes 2 to 6, 99: all. Returns how many went */
int WAP_DelSprites(WAP *w, int16_t cls)
{
    WAPSPRITE *spr;
    uint16_t size;
    int16_t *used;
    int16_t n = 0;
    int c;

    if (w == NULL)
        return 0;
    if (cls == 99) {
        for (c = 1; c <= 7; c++)
            n += WAP_DelSprites(w, c);
        return n;
    }
    if (cls == 98) {
        for (c = 2; c <= 6; c++)
            n += WAP_DelSprites(w, c);
        return n;
    }
    spr = sprite_class(w, cls, &size, &used);
    if (spr == NULL)
        return 0;
    for (; size != 0; size--, spr++) {
        if (spr->f00 != -1) {
            spr->f00 = -1;
            n++;
        }
    }
    *used = 0;
    w->f85ea -= n;
    return n;
}

/* what 1:475E, 1:70C8 and 1:748A do to a sprite that goes */
static void sprite_free(WAP *w, WAPSPRITE *spr)
{
    uint16_t size;
    int16_t *used;

    if (sprite_class(w, spr->f18, &size, &used))
        (*used)--;
    if ((spr->f20 & 0x2000) && (spr->f20 & 2))
        spr->f9e->f52 |= 0x4000;
    spr->f00 = -1;
    spr->fa2 = NULL;
    w->f85ea--;
}

/* 1:475E */
int WAP_DelSprite(WAP *w, WAPSPRITE *spr)
{
    if (spr == NULL)
        return 0;
    sprite_free(w, spr);
    return 1;
}

/* 1:4816: a live sprite of class 3, picked at random; `key` must be 666 */
WAPSPRITE *WAP_RandomSprite(WAP *w, int16_t key)
{
    int16_t r, dir, tries, first;
    WAPSPRITE *spr;

    if (key != 666)
        return NULL;
    /* original: divides by zero if class 3 has no room */
    r = (int16_t)(ms_rand() % (int16_t)w->f85d0);
    dir = ms_rand() % 101 > 50 ? 1 : -1;
    tries = 0;
    first = w->f85ce + w->f85cc;
    if ((int16_t)w->f85d0 <= 0)
        return NULL;
    do {
        spr = w->f860c + (uint16_t)(first + r);
        if (spr->f00 != -1 && !(spr->f1c & 4) && spr->f50 > 0)
            return spr;
        if (dir == 1) {
            r++;
            if (!((int16_t)w->f85d0 > r))
                r = 0;
        } else {
            r--;
            if (r < 0)
                r = (int16_t)w->f85d0 - 1;
        }
        tries++;
    } while ((int16_t)w->f85d0 > tries);
    return NULL;
}

/* 1:48FE: runs every sprite's behaviour, or counts down its wait; returns how many ran */
int WAP_MoveSprites(WAP *w)
{
    WAPSPRITE *spr = w->f85ec;
    int16_t n = 0, i;

    for (i = 0; i < w->f85da; i++, spr++) {
        if (spr->f00 == -1 || spr->fa2 == NULL)
            continue;
        if (spr->f16 == 0) {
            spr->fa2(spr);
            n++;
        } else {
            spr->f16--;
        }
    }
    return n;
}

/* 1:4968: draws every visible sprite onto page 1; returns how many were drawn */
int WAP_DrawSprites(WAP *w)
{
    WAPSPRITE *spr = w->f85ec;
    int16_t n = 0, i;

    for (i = 0; i < w->f85da; i++, spr++) {
        if (spr->f00 == -1 || (spr->f1c & 1) || (spr->f1e & 0x20))
            continue;
        if (spr->f1e & 1)
            n += WAP_DrawSpriteNoClip(w, spr);
        else
            n += sub_1_4cd8(w, spr);
    }
    return n;
}

/* 1:49E4: draws a sprite's frame (RLE8, centred on f04, f06) onto page 1, without clipping: a sprite
 * not wholly inside the view is not drawn. Records the rectangle drawn in the sprite. */
int WAP_DrawSpriteNoClip(WAP *w, WAPSPRITE *spr)
{
    WAPIMAGE *img;
    uint16_t image, frame, wd, ht, row, top, bottom;
    int16_t left;
    uint32_t *rowp;
    uint8_t *src, *dst;
    uint8_t count, code, n;

    if (spr->f00 == -1 || spr->f0c == 0 || spr->f0e == 0)
        return 0;
    image = spr->f0c - 1;
    frame = spr->f0e - 1;
    wd = w->images[image].f04;
    ht = w->images[image].f06;
    left = spr->f04 - (wd >> 1) + 1;
    top = spr->f06 - (ht >> 1) + 1;
    if (left < 0 || (int16_t)top < 0)
        return 0;
    if (w->f261e < (uint16_t)(wd + left))
        return 0;
    bottom = ht + top;
    if (w->f2620 < bottom)
        return 0;

    spr->fd2 = w->f2620 - ht - top;     /* the first scan line, counted from the bottom */
    spr->rc_d4.left = left;
    spr->rc_d4.top = top;
    spr->rc_d4.right = left + wd - 1;
    spr->rc_d4.bottom = top + ht - 1;
    spr->fdc = wd;
    spr->fde = ht;
    spr->fe0 = (int32_t)left + w->f37ae[top];

    /* the frame is a BMP-style RLE8 picture, bottom row first */
    dst = w->f2f40 + w->f37ae[bottom - 1] + (int32_t)left;
    img = &w->images[image];
    if (img->f00 == -1)
        return 0;
    if (img->f02 <= frame)
        return 0;
    src = img->f18 + img->f10[frame];
    row = bottom - 1;
    rowp = &w->f37ae[row];
    while (row >= top) {        /* unsigned, as the original: relies on the end-of-picture code */
        count = *src++;
        code = *src++;
        if (count != 0) {                       /* a run of one colour */
            for (n = count; n; n--)
                *dst++ = code;
        } else if (code == 2) {                 /* skip: transparent pixels; the dy byte is ignored */
            dst += *src++;
            src++;
        } else if (code == 0) {                 /* end of line: the row above */
            row--;
            rowp--;
            dst = w->f2f40 + *rowp + (int32_t)left;
        } else if (code == 1) {                 /* end of picture */
            break;
        } else {                                /* `code` pixels as they are, padded to a word */
            for (n = code; n; n--)
                *dst++ = *src++;
            if (code & 1)
                src++;
        }
    }
    return 1;
}

/* 1:70C8: puts the sprites on the screen. For each sprite, the rectangle it was drawn in last time
 * and the one it is in now are copied from page 1 to the window (as one if they are close), then
 * page 1 is cleaned under it from page 2 (the background). Sprites marked to go (f1c & 1) are freed. */
int WAP_ShowSprites(WAP *w)
{
    int16_t vx = w->f2616.left, vy = w->f2616.top;
    WAPSPRITE *spr;
    int16_t i, y, k;
    int16_t u[7];               /* left, top, right, bottom, width, height, first scan line */
    uint32_t ofs;
    uint8_t *dst, *src;

    spr = w->f85ec;
    for (i = 0; i < w->f85da; i++, spr++) {
        if (spr->f00 == -1)
            continue;
        if (spr->f1c & 1)
            spr->rc_d4.left = -1;
        if (sub_2_a220((const int16_t *)&spr->rc_d4, spr->fd2, (const int16_t *)&spr->rc_e6, spr->fe4, 10, 10, u)) {
            SetDIBitsToDevice(w->f2f3e, u[0] + vx, u[1] + vy, u[4], u[5], u[0], u[6], 0, w->f2620,
                              w->f2f40, &w->f2f48, DIB_PAL_COLORS);
        } else {
            if (spr->rc_e6.left != -1)
                SetDIBitsToDevice(w->f2f3e, spr->rc_e6.left + vx, spr->rc_e6.top + vy, spr->fee, spr->ff0,
                                  spr->rc_e6.left, spr->fe4, 0, w->f2620, w->f2f40, &w->f2f48,
                                  DIB_PAL_COLORS);
            if (spr->rc_d4.left != -1)
                SetDIBitsToDevice(w->f2f3e, spr->rc_d4.left + vx, spr->rc_d4.top + vy, spr->fdc, spr->fde,
                                  spr->rc_d4.left, spr->fd2, 0, w->f2620, w->f2f40, &w->f2f48,
                                  DIB_PAL_COLORS);
        }
        spr->rc_e6 = spr->rc_d4;
        spr->fee = spr->fdc;
        spr->ff0 = spr->fde;
        spr->fe4 = spr->fd2;
    }

    spr = w->f85ec;
    for (i = 0; i < w->f85da; i++, spr++) {
        if (spr->f00 == -1)
            continue;
        if (spr->rc_d4.left != -1) {
            spr->rc_d4.left = -1;
            ofs = spr->fe0;
            dst = w->f2f40 + ofs;
            src = w->f2f44 + ofs;
            for (y = spr->rc_d4.top; y <= spr->rc_d4.bottom; y++) {
                /* (width / 4 + 1) longs: up to 4 bytes past the right edge */
                for (k = 0; (int16_t)(spr->fdc >> 2) >= k; k++) {
                    memcpy(dst, src, 4);
                    dst += 4;
                    src += 4;
                }
                ofs -= w->f37ac;        /* bottom-up: the next row down the screen */
                dst = w->f2f40 + ofs;
                src = w->f2f44 + ofs;
            }
        }
        if ((spr->f1c & 1) && spr != NULL)
            sprite_free(w, spr);
    }
    return 1;
}

/* 1:748A: as WAP_ShowSprites without the drawing: the current rectangles become the last ones and
 * sprites marked to go are freed (after the whole window was redrawn) */
int WAP_ForgetSprites(WAP *w)
{
    WAPSPRITE *spr = w->f85ec;
    int16_t i;

    for (i = 0; i < w->f85da; i++, spr++) {
        if (spr->f00 == -1)
            continue;
        if ((spr->f1c & 1) && spr != NULL)
            sprite_free(w, spr);
        spr->rc_e6 = spr->rc_d4;
        spr->fee = spr->fdc;
        spr->ff0 = spr->fde;
        spr->fe4 = spr->fd2;
        spr->rc_d4.left = -1;
    }
    return 1;
}
