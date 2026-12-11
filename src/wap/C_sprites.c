/* C_sprites.c: WAP engine: images (MICRO1.IMG) and sprites.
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
        img->slot = -1;
        img->frame_offset_mem = 0;
        img->frame_size_mem = 0;
        img->data_mem = 0;
        img->frame_offset = NULL;
        img->frame_size = NULL;
        img->data = NULL;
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

    w->image_count++;
    img = &w->images[slot];
    img->slot = slot;
    img->frame_count = e.frames;
    img->width = e.width;
    img->height = e.height;
    img->f08 = e.f1a;

    _llseek(f, e.table, 0);
    bytes = (uint16_t)(e.frames << 2);
    _lread(f, offs, bytes);
    _lread(f, sizes, bytes);

    /* free what the slot held. Original bug: the handle is cleared only when GlobalFree fails
     * (it returns 0 on success); it is overwritten just below anyway */
    if (img->frame_offset_mem) {
        GlobalUnlock(img->frame_offset_mem);
        if (GlobalFree(img->frame_offset_mem))
            img->frame_offset_mem = 0;
    }
    if (img->frame_size_mem) {
        GlobalUnlock(img->frame_size_mem);
        if (GlobalFree(img->frame_size_mem))
            img->frame_size_mem = 0;
    }
    if (img->data_mem) {
        GlobalUnlock(img->data_mem);
        if (GlobalFree(img->data_mem))
            img->data_mem = 0;
    }

    /* on a failure from here on, what was allocated is not freed (as the original) */
    h = GlobalAlloc(GMEM_FIXED, bytes);
    if (!h)
        goto fail;
    img->frame_offset_mem = h;
    img->frame_offset = GlobalLock(h);
    if (img->frame_offset == NULL)
        goto fail;

    h = GlobalAlloc(GMEM_FIXED, bytes);
    if (!h)
        goto fail;
    img->frame_size_mem = h;
    img->frame_size = GlobalLock(h);
    if (img->frame_size == NULL)
        goto fail;

    h = GlobalAlloc(GMEM_FIXED, e.size);
    if (!h)
        goto fail;
    img->data_mem = h;
    img->data = GlobalLock(h);
    if (img->data == NULL)
        goto fail;

    /* the frames, one after another; read in pieces of at most 32 KB */
    at = 0;
    for (i = 0; i < e.frames; i++) {
        len = sizes[i];
        _llseek(f, offs[i], 0);
        left = len;
        p = img->data + at;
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
        img->frame_offset[i] = at;
        img->frame_size[i] = len;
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
    w->sprites_live = 0;
    w->class2_size = n2;
    w->class1_size = n1;
    w->class3_size = n3;
    w->class4_size = n4;
    w->class5_size = n5;
    w->class6_size = n6;
    w->class7_size = n7;
    w->sprite_count = total;

    h = GlobalAlloc(GMEM_FIXED, (DWORD)total * sizeof(WAPSPRITE));
    if (!h)
        return 0;
    w->sprite_block = GlobalLock(h);
    if (w->sprite_block == NULL)
        return 0;
    w->sprites_mem = h;
    for (i = 0; i < (uint16_t)w->sprite_count; i++)
        w->sprite_block[i].id = -1;

    block = w->sprite_block;
    w->sprites = block;
    w->class2_sprites = block;                                       /* class 2 */
    w->class1_sprites = block + n2;                                  /* class 1 */
    w->class3_sprites = block + (uint16_t)(n1 + n2);                 /* class 3 */
    w->class4_sprites = block + (uint16_t)(n3 + n1 + n2);            /* class 4 */
    w->class5_sprites = block + (uint16_t)(n4 + n3 + n1 + n2);       /* class 5 */
    w->class6_sprites = block + (uint16_t)(n5 + n4 + n3 + n1 + n2);  /* class 6 */
    w->class7_sprites = block + (uint16_t)(n6 + n5 + n4 + n3 + n1 + n2); /* class 7 */
    return 1;
}

/* the first sprite, the size and the count field of a class (1 to 7); NULL for another */
static WAPSPRITE *sprite_class(WAP *w, int16_t cls, uint16_t *size, int16_t **used)
{
    switch (cls) {
    case 1: *size = w->class1_size; *used = &w->class1_used; return w->class1_sprites;
    case 2: *size = w->class2_size; *used = &w->class2_used; return w->class2_sprites;
    case 3: *size = w->class3_size; *used = &w->class3_used; return w->class3_sprites;
    case 4: *size = w->class4_size; *used = &w->class4_used; return w->class4_sprites;
    case 5: *size = w->class5_size; *used = &w->class5_used; return w->class5_sprites;
    case 6: *size = w->class6_size; *used = &w->class6_used; return w->class6_sprites;
    case 7: *size = w->class7_size; *used = &w->class7_used; return w->class7_sprites;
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
        if (spr->id == -1)
            break;
    if (i == size)
        return NULL;

    w->sprites_live++;
    spr->id = i;
    spr->tag = f02;
    spr->proc_default = proc;
    spr->proc = proc;
    spr->proc_hit = 0;
    spr->proc_killed = 0;
    spr->image = 0;
    spr->frame = 0;
    spr->wait = 0;
    spr->damage = 0;
    spr->cls = cls;
    spr->state = 1;
    spr->hit_state = 1;
    spr->jump_step = 0;
    spr->fall_step = 0;
    spr->old_drawn.left = -1;
    spr->drawn.left = -1;
    spr->clip_left = -1;
    spr->flags = 0;
    spr->draw_flags = 0;
    spr->f92 = 0;
    spr->touched_by = 0;
    spr->platform = 0;
    spr->jump_table = 0;
    spr->fall_table = 0;
    spr->obj_flags = 0;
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
        if (spr->id != -1) {
            spr->id = -1;
            n++;
        }
    }
    *used = 0;
    w->sprites_live -= n;
    return n;
}

/* what 1:475E, 1:70C8 and 1:748A do to a sprite that goes */
static void sprite_free(WAP *w, WAPSPRITE *spr)
{
    uint16_t size;
    int16_t *used;

    if (sprite_class(w, spr->cls, &size, &used))
        (*used)--;
    if ((spr->obj_flags & 0x2000) && (spr->obj_flags & 2))
        spr->obj->flags |= 0x4000;
    spr->id = -1;
    spr->proc = NULL;
    w->sprites_live--;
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
    r = (int16_t)(ms_rand() % (int16_t)w->class3_size);
    dir = ms_rand() % 101 > 50 ? 1 : -1;
    tries = 0;
    first = w->class1_size + w->class2_size;
    if ((int16_t)w->class3_size <= 0)
        return NULL;
    do {
        spr = w->sprite_block + (uint16_t)(first + r);
        if (spr->id != -1 && !(spr->flags & 4) && spr->energy > 0)
            return spr;
        if (dir == 1) {
            r++;
            if (!((int16_t)w->class3_size > r))
                r = 0;
        } else {
            r--;
            if (r < 0)
                r = (int16_t)w->class3_size - 1;
        }
        tries++;
    } while ((int16_t)w->class3_size > tries);
    return NULL;
}

/* 1:48FE: runs every sprite's behaviour, or counts down its wait; returns how many ran */
int WAP_MoveSprites(WAP *w)
{
    WAPSPRITE *spr = w->sprites;
    int16_t n = 0, i;

    for (i = 0; i < w->sprite_count; i++, spr++) {
        if (spr->id == -1 || spr->proc == NULL)
            continue;
        if (spr->wait == 0) {
            spr->proc(spr);
            n++;
        } else {
            spr->wait--;
        }
    }
    return n;
}

/* 1:4968: draws every visible sprite onto page 1; returns how many were drawn */
int WAP_DrawSprites(WAP *w)
{
    WAPSPRITE *spr = w->sprites;
    int16_t n = 0, i;

    for (i = 0; i < w->sprite_count; i++, spr++) {
        if (spr->id == -1 || (spr->flags & 1) || (spr->draw_flags & 0x20))
            continue;
        if (spr->draw_flags & 1)
            n += WAP_DrawSpriteNoClip(w, spr);
        else
            n += WAP_DrawSprite(w, spr);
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

    if (spr->id == -1 || spr->image == 0 || spr->frame == 0)
        return 0;
    image = spr->image - 1;
    frame = spr->frame - 1;
    wd = w->images[image].width;
    ht = w->images[image].height;
    left = spr->x - (wd >> 1) + 1;
    top = spr->y - (ht >> 1) + 1;
    if (left < 0 || (int16_t)top < 0)
        return 0;
    if (w->width < (uint16_t)(wd + left))
        return 0;
    bottom = ht + top;
    if (w->height < bottom)
        return 0;

    spr->drawn_row = w->height - ht - top;     /* the first scan line, counted from the bottom */
    spr->drawn.left = left;
    spr->drawn.top = top;
    spr->drawn.right = left + wd - 1;
    spr->drawn.bottom = top + ht - 1;
    spr->drawn_width = wd;
    spr->drawn_height = ht;
    spr->drawn_ofs = (int32_t)left + w->row_offset[top];

    /* the frame is a BMP-style RLE8 picture, bottom row first */
    dst = w->page1 + w->row_offset[bottom - 1] + (int32_t)left;
    img = &w->images[image];
    if (img->slot == -1)
        return 0;
    if (img->frame_count <= frame)
        return 0;
    src = img->data + img->frame_offset[frame];
    row = bottom - 1;
    rowp = &w->row_offset[row];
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
            dst = w->page1 + *rowp + (int32_t)left;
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
    int16_t vx = w->view.left, vy = w->view.top;
    WAPSPRITE *spr;
    int16_t i, y, k;
    int16_t u[7];               /* left, top, right, bottom, width, height, first scan line */
    uint32_t ofs;
    uint8_t *dst, *src;

    spr = w->sprites;
    for (i = 0; i < w->sprite_count; i++, spr++) {
        if (spr->id == -1)
            continue;
        if (spr->flags & 1)
            spr->drawn.left = -1;
        if (WAP_MergeRects((const int16_t *)&spr->drawn, spr->drawn_row, (const int16_t *)&spr->old_drawn, spr->old_row, 10, 10, u)) {
            SetDIBitsToDevice(w->hdc, u[0] + vx, u[1] + vy, u[4], u[5], u[0], u[6], 0, w->height,
                              w->page1, &w->page1_info, DIB_PAL_COLORS);
        } else {
            if (spr->old_drawn.left != -1)
                SetDIBitsToDevice(w->hdc, spr->old_drawn.left + vx, spr->old_drawn.top + vy, spr->old_width, spr->old_height,
                                  spr->old_drawn.left, spr->old_row, 0, w->height, w->page1, &w->page1_info,
                                  DIB_PAL_COLORS);
            if (spr->drawn.left != -1)
                SetDIBitsToDevice(w->hdc, spr->drawn.left + vx, spr->drawn.top + vy, spr->drawn_width, spr->drawn_height,
                                  spr->drawn.left, spr->drawn_row, 0, w->height, w->page1, &w->page1_info,
                                  DIB_PAL_COLORS);
        }
        spr->old_drawn = spr->drawn;
        spr->old_width = spr->drawn_width;
        spr->old_height = spr->drawn_height;
        spr->old_row = spr->drawn_row;
    }

    spr = w->sprites;
    for (i = 0; i < w->sprite_count; i++, spr++) {
        if (spr->id == -1)
            continue;
        if (spr->drawn.left != -1) {
            spr->drawn.left = -1;
            ofs = spr->drawn_ofs;
            dst = w->page1 + ofs;
            src = w->page2 + ofs;
            for (y = spr->drawn.top; y <= spr->drawn.bottom; y++) {
                /* (width / 4 + 1) longs: up to 4 bytes past the right edge */
                for (k = 0; (int16_t)(spr->drawn_width >> 2) >= k; k++) {
                    memcpy(dst, src, 4);
                    dst += 4;
                    src += 4;
                }
                ofs -= w->stride;        /* bottom-up: the next row down the screen */
                dst = w->page1 + ofs;
                src = w->page2 + ofs;
            }
        }
        if ((spr->flags & 1) && spr != NULL)
            sprite_free(w, spr);
    }
    return 1;
}

/* 1:748A: as WAP_ShowSprites without the drawing: the current rectangles become the last ones and
 * sprites marked to go are freed (after the whole window was redrawn) */
int WAP_ForgetSprites(WAP *w)
{
    WAPSPRITE *spr = w->sprites;
    int16_t i;

    for (i = 0; i < w->sprite_count; i++, spr++) {
        if (spr->id == -1)
            continue;
        if ((spr->flags & 1) && spr != NULL)
            sprite_free(w, spr);
        spr->old_drawn = spr->drawn;
        spr->old_width = spr->drawn_width;
        spr->old_height = spr->drawn_height;
        spr->old_row = spr->drawn_row;
        spr->drawn.left = -1;
    }
    return 1;
}
