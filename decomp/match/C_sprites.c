/* C_sprites.c: images and sprites (matching build). See src/wap/C_sprites.c for what each
 * function does. */
#include "mm16.h"
#include <stdlib.h>

#define RANDOM(lo, hi) (rand() % ((hi) - (lo) + 1) + (lo))

/* one entry of the image directory in an IMG file (0x2E bytes) */
typedef struct {
    int index;
    unsigned frames;
    char name[22];
    unsigned f1a;
    unsigned width;
    unsigned height;
    BYTE unused[6];
    DWORD table;
    DWORD size;
} IMGENTRY;

/* differs: si/di only (the original keeps w in di). An index loop (w->images[i]) puts w in di but
 * loses the shared eax zero and the bare dec cx loop; a down-counting index loop gets both but
 * counts bx down from the end; the pointer loop here is the original's shape */
/* 1:3d26 */
int WAP_InitImages(WAP FAR *w, int limit)
{
    int i;
    WAPIMAGE FAR *img;

    if (w == NULL)
        return 0;
    w->f0002 = limit;
    img = w->images;
    for (i = 256; i; i--, img++) {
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

/* differs: close. slot is decremented in memory and copied to s (di), and the image is reached as
 * w->images[s], as in the original. Still different: the original keeps ok in si and the two
 * table pointers of the loop (&offs[i], &sizes[i]) on the stack, where this build puts &offs[i] in
 * si and ok in dx; it also stores s to the stack before the loop and caches e.frames for the two
 * _lread sizes; so the frame differs (0x850, not 0x84c) */
/* 1:3d7c */
int WAP_ReadImage(WAP FAR *w, LPCSTR file, unsigned index, unsigned slot)
{
    IMGENTRY e;
    DWORD offs[256], sizes[256];
    HFILE f = HFILE_ERROR;
    HGLOBAL h;
    UINT bytes;
    DWORD at, len, left;
    BYTE _huge *p;
    unsigned i, s;
    int ok;

    if (index == 0)
        goto fail;
    index--;
    if (slot == 0)
        goto fail;
    slot--;
    if (index > 0x100)
        goto fail;
    if (slot > 0x100)
        goto fail;
    s = slot;

    f = _lopen(file, OF_READ);
    if (f == HFILE_ERROR)
        goto fail;
    _llseek(f, 0x400, 0);
    _llseek(f, (unsigned)(index * 0x2e), 1);
    if (_lread(f, &e, 0x2e) != 0x2e)
        goto fail;
    if (e.index == -1)
        goto fail;

    w->image_count++;
    w->images[slot].slot = slot;
    w->images[slot].frame_count = e.frames;
    w->images[slot].width = e.width;
    w->images[slot].height = e.height;
    w->images[slot].f08 = e.f1a;

    _llseek(f, e.table, 0);
    _lread(f, offs, e.frames << 2);
    _lread(f, sizes, bytes = e.frames << 2);

    if (w->images[s].frame_offset_mem) {
        GlobalUnlock(w->images[s].frame_offset_mem);
        if (GlobalFree(w->images[s].frame_offset_mem))
            w->images[s].frame_offset_mem = 0;
    }
    if (w->images[s].frame_size_mem) {
        GlobalUnlock(w->images[s].frame_size_mem);
        if (GlobalFree(w->images[s].frame_size_mem))
            w->images[s].frame_size_mem = 0;
    }
    if (w->images[s].data_mem) {
        GlobalUnlock(w->images[s].data_mem);
        if (GlobalFree(w->images[s].data_mem))
            w->images[s].data_mem = 0;
    }

    h = GlobalAlloc(GMEM_FIXED, bytes);
    if (!h)
        goto fail;
    w->images[s].frame_offset_mem = h;
    w->images[s].frame_offset = (DWORD FAR *)GlobalLock(h);
    if (w->images[s].frame_offset == NULL)
        goto fail;

    h = GlobalAlloc(GMEM_FIXED, bytes);
    if (!h)
        goto fail;
    w->images[s].frame_size_mem = h;
    w->images[s].frame_size = (DWORD FAR *)GlobalLock(h);
    if (w->images[s].frame_size == NULL)
        goto fail;

    h = GlobalAlloc(GMEM_FIXED, e.size);
    if (!h)
        goto fail;
    w->images[s].data_mem = h;
    w->images[s].data = (BYTE _huge *)GlobalLock(h);
    if (w->images[s].data == NULL)
        goto fail;

    at = 0;
    for (i = 0; i < e.frames; i++) {
        len = sizes[i];
        _llseek(f, offs[i], 0);
        left = len;
        p = w->images[s].data + at;
        while (left > 0x8000) {
            if (_lread(f, p, 0x8000) != 0x8000)
                goto bad;
            p += 0x8000;
            left -= 0x8000;
        }
        if (_lread(f, p, (unsigned)left) != (unsigned)left) {
    bad:
            ok = 0;
        } else
            ok = 1;
        if (!ok)
            goto fail;
        w->images[s].frame_offset[i] = at;
        w->images[s].frame_size[i] = len;
        at += len;
    }
    _lclose(f);
    return 1;

fail:
    if (f != HFILE_ERROR)
        _lclose(f);
    return 0;
}

/* the inner test is "!= HFILE_ERROR" with the error last: that puts the _lopen branch after the
 * "if (!ok)" test */
/* 1:4108 */
int WAP_LoadImage(WAP FAR *w, LPCSTR file)
{
    int n = 0;
    int i;
    HFILE f;
    int ok;

    if (file[0] == 0) {
        ok = 0;
    } else {
        if ((f = _lopen(file, OF_READ)) != HFILE_ERROR) {
            _lclose(f);
            ok = 1;
        } else {
            ok = 0;
        }
    }
    if (!ok)
        return 0;
    for (i = 1; i <= 0x100; i++)
        n += WAP_ReadImage(w, file, i, i);
    return n;
}

/* differs: the original keeps h on the stack (frame 0xc) and n2 in si at the start (si is reused
 * in the loop); this keeps h in si. Tried: declaration order, register, h's type, block-local h,
 * "if ((h = ...) == 0)", pointer loop, #pragma optimize: nothing moves h out of si */
/* 1:416e */
int WAP_InitSprites(WAP FAR *w, unsigned n2, unsigned n1, unsigned n3, unsigned n4, unsigned n5,
                    unsigned n6, unsigned n7, int f85ca)
{
    unsigned total, i;
    HGLOBAL h;

    if (w == NULL)
        goto fail;
    total = n2 + n1 + n3 + n4 + n5 + n6 + n7;
    if (total > 64)
        goto fail;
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
        goto fail;
    w->sprite_block = (WAPSPRITE FAR *)GlobalLock(h);
    if (w->sprite_block == NULL)
        goto fail;
    w->sprites_mem = h;
    for (i = 0; i < (unsigned)w->sprite_count; i++)
        w->sprite_block[i].id = -1;
    w->sprites = w->sprite_block;
    w->class2_sprites = w->sprite_block;
    w->class1_sprites = w->sprite_block + n2;
    w->class3_sprites = w->sprite_block + (n1 + n2);
    w->class4_sprites = w->sprite_block + (n3 + n1 + n2);
    w->class5_sprites = w->sprite_block + (n4 + n3 + n1 + n2);
    w->class6_sprites = w->sprite_block + (n5 + n4 + n3 + n1 + n2);
    w->class7_sprites = w->sprite_block + (n6 + n5 + n4 + n3 + n1 + n2);
    return 1;
fail:
    return 0;
}

/* 1:432e */
WAPSPRITE FAR *WAP_AddSprite(WAP FAR *w, SPRITEPROC proc, int f02, int cls)
{
    WAPSPRITE FAR *spr;
    unsigned size, i;
    int FAR *used;

    if (w == NULL)
        goto fail;
    switch (cls) {
    case 1: spr = w->class1_sprites; used = &w->class1_used; size = w->class1_size; break;
    case 2: spr = w->class2_sprites; used = &w->class2_used; size = w->class2_size; break;
    case 3: spr = w->class3_sprites; used = &w->class3_used; size = w->class3_size; break;
    case 4: spr = w->class4_sprites; used = &w->class4_used; size = w->class4_size; break;
    case 5: spr = w->class5_sprites; used = &w->class5_used; size = w->class5_size; break;
    case 6: spr = w->class6_sprites; used = &w->class6_used; size = w->class6_size; break;
    case 7: spr = w->class7_sprites; used = &w->class7_used; size = w->class7_size; break;
    default: goto fail;
    }
    if (*used < 0)
        *used = 0;
    /* original: the class count is never increased here, so this never stops anything */
    if ((unsigned)*used >= size)
        goto fail;
    for (i = 0; i < size; i++, spr++) {
        if (spr->id == -1) {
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
            spr->old_left = -1;
            spr->drawn_left = -1;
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
    }
fail:
    return NULL;
}

/* 1:4522 */
int WAP_DelSprites(WAP FAR *w, unsigned cls)
{
    WAPSPRITE FAR *spr;
    unsigned size;
    int FAR *used;
    int n;
    unsigned i;

    if (w == NULL)
        goto fail;
    n = 0;
    switch (cls) {
    case 1: spr = w->class1_sprites; used = &w->class1_used; size = w->class1_size; goto clear;
    case 2: spr = w->class2_sprites; used = &w->class2_used; size = w->class2_size; goto clear;
    case 3: spr = w->class3_sprites; used = &w->class3_used; size = w->class3_size; goto clear;
    case 4: spr = w->class4_sprites; used = &w->class4_used; size = w->class4_size; goto clear;
    case 5: spr = w->class5_sprites; used = &w->class5_used; size = w->class5_size; goto clear;
    case 6: spr = w->class6_sprites; used = &w->class6_used; size = w->class6_size; goto clear;
    case 7: spr = w->class7_sprites; used = &w->class7_used; size = w->class7_size;
    clear:
        for (i = 0; i < size; i++, spr++) {
            if (spr->id != -1) {
                spr->id = -1;
                n++;
            }
        }
        *used = 0;
        w->sprites_live -= n;
        break;
    case 98:                    /* classes 2 to 6 */
        n += WAP_DelSprites(w, 2);
        n += WAP_DelSprites(w, 3);
        n += WAP_DelSprites(w, 4);
        n += WAP_DelSprites(w, 5);
        n += WAP_DelSprites(w, 6);
        break;
    case 99:                    /* all */
        n += WAP_DelSprites(w, 1);
        n += WAP_DelSprites(w, 2);
        n += WAP_DelSprites(w, 3);
        n += WAP_DelSprites(w, 4);
        n += WAP_DelSprites(w, 5);
        n += WAP_DelSprites(w, 6);
        n += WAP_DelSprites(w, 7);
        break;
    default:
        goto fail;
    }
    return n;
fail:
    return 0;
}

/* 1:475e */
int WAP_DelSprite(WAP FAR *w, WAPSPRITE FAR *spr)
{
    if (spr == NULL)
        return 0;
    switch (spr->cls) {
    case 1: w->class1_used--; break;
    case 2: w->class2_used--; break;
    case 3: w->class3_used--; break;
    case 4: w->class4_used--; break;
    case 5: w->class5_used--; break;
    case 6: w->class6_used--; break;
    case 7: w->class7_used--; break;
    }
    if ((spr->obj_flags & 0x2000) && (spr->obj_flags & 2))
        spr->obj->flags |= 0x4000;
    spr->id = -1;
    spr->proc = NULL;
    w->sprites_live--;
    return 1;
}

/* differs: the original computes *size - 1 into si before rand() and divides by si + 1 (lea), so
 * hi is a variable (RANDOM(0, *size - 1) folds the -1 + 1); with max it lands in memory and size
 * in si, the reverse of the original. "r = *size - 1; r = RANDOM(0, r);" gets si right but keeps r
 * in si for the whole function. The loop (no spr local) has the original's shape */
/* 1:4816 */
WAPSPRITE FAR *WAP_RandomSprite(WAP FAR *w, int key)
{
    int r, dir, tries, first;
    int FAR *size;

    if (key != 666)
        return NULL;
    size = (int FAR *)&w->class3_size;
    r = RANDOM(0, *size - 1);
    dir = RANDOM(0, 100) > 50 ? 1 : -1;
    tries = 0;
    first = w->class1_size + w->class2_size;
    while (*size > tries) {
        if (w->sprite_block[first + r].id != -1 && !(w->sprite_block[first + r].flags & 4) && w->sprite_block[first + r].energy > 0)
            return &w->sprite_block[first + r];
        if (dir == 1) {
            r++;
            if (r >= *size)
                r = 0;
        } else {
            r--;
            if (r < 0)
                r = *size - 1;
        }
        tries++;
    }
    return NULL;
}

/* 1:48fe */
int WAP_MoveSprites(WAP FAR *w)
{
    WAPSPRITE FAR *spr = w->sprites;
    int n = 0, i;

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

/* 1:4968 */
int WAP_DrawSprites(WAP FAR *w)
{
    WAPSPRITE FAR *spr = w->sprites;
    int n = 0, i;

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

/* differs: the loop now has the original's shape (count == 0 first, up-counting int loops, the
 * merged "src++" tail, page1 + *rowp before + left). Still different: the original reloads wd and
 * left for "wd + left" and computes "ht + top" / "height - ht - top" in source order where this
 * build starts from the register it has; the first dst is reassociated (row_offset + left first);
 * the original keeps w + image * 0x1c in a temporary and a copy of top for the loop test; so the
 * frame (0x24) is laid out differently */
/* 1:49e4 */
int WAP_DrawSpriteNoClip(WAP FAR *w, WAPSPRITE FAR *spr)
{
    unsigned image, frame, row, bottom;
    int wd, ht;
    int left, top, n;
    DWORD FAR *rowp;
    BYTE _huge *src;
    BYTE _huge *dst;
    BYTE count, code;

    if (spr->id == -1 || spr->image == 0 || spr->frame == 0)
        goto fail;
    image = spr->image - 1;
    frame = spr->frame - 1;
    wd = w->images[image].width;
    ht = w->images[image].height;
    left = spr->x - ((unsigned)wd >> 1) + 1;
    top = spr->y - ((unsigned)ht >> 1) + 1;
    if (left < 0 || top < 0)
        goto fail;
    if ((unsigned)w->width < (unsigned)(wd + left))
        goto fail;
    bottom = ht + top;
    if ((unsigned)w->height < bottom)
        goto fail;

    spr->drawn_row = w->height - ht - top;
    spr->drawn_left = left;
    spr->drawn_top = top;
    spr->drawn_right = left + wd - 1;
    spr->drawn_bottom = top + ht - 1;
    spr->drawn_width = wd;
    spr->drawn_height = ht;
    spr->drawn_ofs = (long)left + w->row_offset[top];

    dst = w->page1 + w->row_offset[bottom - 1] + left;
    if (w->images[image].slot == -1)
        goto fail;
    if (w->images[image].frame_count <= frame)
        goto fail;
    src = w->images[image].data + w->images[image].frame_offset[frame];
    row = bottom - 1;
    rowp = &w->row_offset[row];
    while (row >= (unsigned)top) {
        count = *src++;
        code = *src++;
        if (count == 0) {
            if (code == 2) {
                dst += *src++;
                src++;
            } else if (code == 0) {
                row--;
                rowp--;
                dst = (BYTE _huge *)(w->page1 + *rowp) + left;
            } else if (code == 1) {
                break;
            } else {
                for (n = 0; n < code; n++)
                    *dst++ = *src++;
                if (code & 1)
                    src++;
            }
        } else {
            for (n = 0; n < count; n++)
                *dst++ = code;
        }
    }
    return 1;
fail:
    return 0;
}

/* ofs - stride goes through a second variable (o2), which the original keeps in its own 4 bytes */
/* 1:70c8 */
int WAP_ShowSprites(WAP FAR *w)
{
    int vx = w->view.left, vy = w->view.top;
    WAPSPRITE FAR *spr;
    int i, y, k;
    int u[7];
    DWORD ofs, o2;
    DWORD _huge *dst;
    DWORD _huge *src;

    spr = w->sprites;
    for (i = 0; i < w->sprite_count; i++, spr++) {
        if (spr->id == -1)
            continue;
        if (spr->flags & 1)
            spr->drawn_left = -1;
        if (WAP_MergeRects(&spr->drawn_left, spr->drawn_row, &spr->old_left, spr->old_row, 10, 10, u)) {
            SetDIBitsToDevice(w->hdc, u[0] + vx, u[1] + vy, u[4], u[5], u[0], u[6], 0, w->height,
                              w->page1, (BITMAPINFO FAR *)&w->page1_info, DIB_PAL_COLORS);
        } else {
            if (spr->old_left != -1)
                SetDIBitsToDevice(w->hdc, spr->old_left + vx, spr->old_top + vy, spr->old_width, spr->old_height,
                                  spr->old_left, spr->old_row, 0, w->height, w->page1, (BITMAPINFO FAR *)&w->page1_info,
                                  DIB_PAL_COLORS);
            if (spr->drawn_left != -1)
                SetDIBitsToDevice(w->hdc, spr->drawn_left + vx, spr->drawn_top + vy, spr->drawn_width, spr->drawn_height,
                                  spr->drawn_left, spr->drawn_row, 0, w->height, w->page1, (BITMAPINFO FAR *)&w->page1_info,
                                  DIB_PAL_COLORS);
        }
        *(RECT FAR *)&spr->old_left = *(RECT FAR *)&spr->drawn_left;
        spr->old_width = spr->drawn_width;
        spr->old_height = spr->drawn_height;
        spr->old_row = spr->drawn_row;
    }

    spr = w->sprites;
    for (i = 0; i < w->sprite_count; i++, spr++) {
        if (spr->id == -1)
            continue;
        if (spr->drawn_left != -1) {
            spr->drawn_left = -1;
            ofs = spr->drawn_ofs;
            dst = (DWORD _huge *)(w->page1 + ofs);
            src = (DWORD _huge *)(w->page2 + ofs);
            for (y = spr->drawn_top; y <= spr->drawn_bottom; y++) {
                for (k = 0; (int)((unsigned)spr->drawn_width >> 2) >= k; k++)
                    *dst++ = *src++;
                o2 = ofs - w->stride;
                ofs = o2;
                dst = (DWORD _huge *)(w->page1 + o2);
                src = (DWORD _huge *)(w->page2 + o2);
            }
        }
        if ((spr->flags & 1) && spr != NULL) {
            switch (spr->cls) {
            case 1: w->class1_used--; break;
            case 2: w->class2_used--; break;
            case 3: w->class3_used--; break;
            case 4: w->class4_used--; break;
            case 5: w->class5_used--; break;
            case 6: w->class6_used--; break;
            case 7: w->class7_used--; break;
            }
            if ((spr->obj_flags & 0x2000) && (spr->obj_flags & 2))
                spr->obj->flags |= 0x4000;
            spr->id = -1;
            spr->proc = NULL;
            w->sprites_live--;
        }
    }
    return 1;
}

/* 1:748a */
int WAP_ForgetSprites(WAP FAR *w)
{
    WAPSPRITE FAR *spr = w->sprites;
    int i;

    for (i = 0; i < w->sprite_count; i++, spr++) {
        if (spr->id == -1)
            continue;
        if ((spr->flags & 1) && spr != NULL) {
            switch (spr->cls) {
            case 1: w->class1_used--; break;
            case 2: w->class2_used--; break;
            case 3: w->class3_used--; break;
            case 4: w->class4_used--; break;
            case 5: w->class5_used--; break;
            case 6: w->class6_used--; break;
            case 7: w->class7_used--; break;
            }
            if ((spr->obj_flags & 0x2000) && (spr->obj_flags & 2))
                spr->obj->flags |= 0x4000;
            spr->id = -1;
            spr->proc = NULL;
            w->sprites_live--;
        }
        *(RECT FAR *)&spr->old_left = *(RECT FAR *)&spr->drawn_left;
        spr->old_width = spr->drawn_width;
        spr->old_height = spr->drawn_height;
        spr->old_row = spr->drawn_row;
        spr->drawn_left = -1;
    }
    return 1;
}
