/* A_pages.c: the WAP engine's pages (the two 8-bit DIB buffers and showing them), the wipes, the
 * "pats" (draw requests), the RLE8 drawing, WAP_Init and WAP_Done.
 *
 * 1:0000-1:179A and 2:A220-2:A970 of MICRO1.EXE.
 *
 * Page 1 is the work page the frame is drawn on, page 2 the background it is restored from; both are
 * bottom-up 8-bit DIBs of view width x (view height + 1) bytes, row y (from the top) at rowofs[y].
 */
#include "wap.h"

BOOL WAP_ShowPage(WAP *w, uint16_t page);
BOOL WAP_WipePage(WAP *w, int16_t page, int16_t effect);
BOOL WAP_DrawPatNoClip(WAP *w, WAPPAT *pat);
BOOL WAP_LoadPageRLE(WAP *w, HFILE f, const BITMAPINFOHEADER *bih, int16_t page);

/* 1:0000 */
/* Sets up the view rectangle (on hdc), the two page buffers with their BITMAPINFOs and the row
 * offsets. The width must be a multiple of 4, both sides at most 0x500. */
BOOL WAP_InitPages(WAP *w, RECT rc, HDC hdc, int16_t arg)
{
    uint16_t width, height;
    uint32_t i, ofs, size;
    uint32_t *row;
    HGLOBAL mem;

    if (w == NULL || hdc == NULL)
        return FALSE;

    w->view = rc;
    w->width = rc.right - rc.left + 1;
    w->height = rc.bottom - rc.top + 1;
    width = w->width;
    height = w->height;
    if (width & 3)
        return FALSE;
    if ((uint16_t)w->width > 0x500 || (uint16_t)w->height > 0x500)
        return FALSE;

    w->hdc = hdc;
    SetMapMode(hdc, MM_TEXT);
    w->f262a = NULL;
    w->f262c = 0;
    w->f2632.palNumEntries = 0x100;
    w->f2632.palVersion = 0x300;
    w->stride = w->width;
    w->page_size = (uint32_t)(uint16_t)w->width * (uint16_t)w->height;
    w->f2622 = arg;
    w->full_redraw = 0;
    w->wipe = 0;

    /* bottom-up: the last row is first in the buffer */
    if (height != 0) {
        ofs = 0;
        row = &w->row_offset[height - 1];
        for (i = height; i != 0; i--) {
            *row-- = ofs;
            ofs += width;
        }
    }

    w->page1_info.bmiHeader.biSize = 0x28;
    w->page1_info.bmiHeader.biWidth = width;
    w->page1_info.bmiHeader.biHeight = height;
    w->page1_info.bmiHeader.biPlanes = 1;
    w->page1_info.bmiHeader.biBitCount = 8;
    w->page1_info.bmiHeader.biCompression = BI_RGB;
    w->page1_info.bmiHeader.biSizeImage = (uint32_t)width * height;
    w->page1_info.bmiHeader.biXPelsPerMeter = 100;
    w->page1_info.bmiHeader.biYPelsPerMeter = 100;
    w->page1_info.bmiHeader.biClrUsed = 0x100;
    w->page1_info.bmiHeader.biClrImportant = 0;

    w->page2_info.bmiHeader.biSize = 0x28;
    w->page2_info.bmiHeader.biWidth = width;
    w->page2_info.bmiHeader.biHeight = height;
    w->page2_info.bmiHeader.biPlanes = 1;
    w->page2_info.bmiHeader.biBitCount = 8;
    w->page2_info.bmiHeader.biCompression = BI_RGB;
    w->page2_info.bmiHeader.biSizeImage = (uint32_t)width * height;
    w->page2_info.bmiHeader.biXPelsPerMeter = 100;
    w->page2_info.bmiHeader.biYPelsPerMeter = 100;
    w->page2_info.bmiHeader.biClrUsed = 0x100;
    w->page2_info.bmiHeader.biClrImportant = 0;

    /* one spare row: the RLE copy in 1:1336 writes up to 4 bytes past a row */
    size = (uint32_t)width * ((uint32_t)height + 1);
    mem = GlobalAlloc(GMEM_MOVEABLE, size);
    if (mem == NULL)
        return FALSE;
    w->page1 = GlobalLock(mem);
    if (w->page1 == NULL)
        return FALSE;
    w->page1_mem = mem;
    mem = GlobalAlloc(GMEM_MOVEABLE, size);
    if (mem == NULL)
        return FALSE;
    w->page2 = GlobalLock(mem);
    if (w->page2 == NULL)
        return FALSE;
    w->page2_mem = mem;

    /* DIB_PAL_COLORS: colour i is palette entry i */
    for (i = 0; i < 0x100; i++)
        w->page1_info.bmiColors[i] = (uint16_t)i;
    for (i = 0; i < 0x100; i++)
        w->page2_info.bmiColors[i] = (uint16_t)i;
    return TRUE;
}

/* 1:0346 */
/* Shows page 1 or 2 in the view: with the wipe set by WAP_SetWipe (once), or straight. Page 0
 * does nothing. */
BOOL WAP_ShowPage(WAP *w, uint16_t page)
{
    uint8_t *bits;
    BITMAPINFO_PAL *info;

    if (page == 0)
        return TRUE;
    if (page > 2)
        return FALSE;
    if (w->wipe != 0) {
        WAP_WipePage(w, page, w->wipe);
        w->wipe = 0;
        return TRUE;
    }
    if (page == 1) {
        bits = w->page1;
        info = &w->page1_info;
    } else if (page == 2) {
        bits = w->page2;
        info = &w->page2_info;
    } else {
        return FALSE;
    }
    SetDIBitsToDevice(w->hdc, w->view.left, w->view.top, w->width, w->height, 0, 0, 0,
                      w->height, bits, info, DIB_PAL_COLORS);
    return TRUE;
}

/* 1:03f0 */
/* Copies page `from` to page `to`, pixels and colour table; `to` 0 shows `from` instead. */
BOOL WAP_CopyPage(WAP *w, uint16_t from, uint16_t to)
{
    uint32_t *src, *dst;
    BITMAPINFO_PAL *srcinfo, *dstinfo;
    uint32_t i;

    if (from == 0 || from > 2 || to > 2)
        return FALSE;
    if (to == from)
        return TRUE;
    if (to == 0)
        return WAP_ShowPage(w, from);
    if (from == 2 && to == 1) {
        src = (uint32_t *)w->page2;
        dst = (uint32_t *)w->page1;
        srcinfo = &w->page2_info;
        dstinfo = &w->page1_info;
    } else if (from == 1 && to == 2) {
        src = (uint32_t *)w->page1;
        dst = (uint32_t *)w->page2;
        srcinfo = &w->page1_info;
        dstinfo = &w->page2_info;
    } else {
        return FALSE;
    }
    for (i = 0; i < w->page_size >> 2; i++)
        *dst++ = *src++;
    /* the whole 1024-byte colour area, as 256 dwords */
    memcpy(dstinfo->bmiColors, srcinfo->bmiColors, sizeof dstinfo->bmiColors);
    return TRUE;
}

/* 1:0602 */
/* Puts the frame on the screen. After a full redraw was asked for (f2624): forgets the pats,
 * frees the sprites marked for deletion, shows page 1 whole and restores page 1 from page 2;
 * otherwise draws only what changed (WAP_ShowPats, WAP_ShowSprites). */
BOOL WAP_ShowFrame(WAP *w)
{
    WAPSPRITE *spr;
    int16_t i;

    if (w->full_redraw != 0) {
        w->pat_count = 0;
        spr = w->sprites;
        for (i = 0; i < w->sprite_count; i++, spr++) {
            if (spr->id == -1)
                continue;
            if ((spr->flags & 1) && spr != NULL) {
                /* one fewer of its class (the class counters, in this order) */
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
                    spr->obj->flags |= 0x4000;    /* byte 53 |= 0x40 */
                spr->id = -1;
                spr->proc = 0;
                w->sprites_live--;
            }
            /* this frame's rectangle becomes the last frame's */
            spr->old_left = spr->drawn_left;
            spr->old_top = spr->drawn_top;
            spr->old_right = spr->drawn_right;
            spr->old_bottom = spr->drawn_bottom;
            spr->old_width = spr->drawn_width;
            spr->old_height = spr->drawn_height;
            spr->old_row = spr->drawn_row;
            spr->drawn_left = -1;
        }
        WAP_ShowPage(w, 1);
        WAP_CopyPage(w, 2, 1);
        w->full_redraw = 0;
    } else {
        WAP_ShowPats(w);
        WAP_ShowSprites(w);
    }
    return TRUE;
}

/* 1:0780 */
/* Loads an 8-bit BMP (uncompressed or RLE8) of exactly the view's size into page 1 or 2. */
BOOL WAP_LoadPage(WAP *w, LPCSTR name, int16_t page)
{
    char path[128];
    BITMAPFILEHEADER bfh;
    BITMAPINFOHEADER bih;
    HFILE f = HFILE_ERROR;
    uint8_t *bits;
    BITMAPINFO_PAL *info;
    uint16_t ncolors;
    UINT bytes;
    uint32_t left;
    uint8_t *p;
    BOOL ok;
    int i;

    if (w == NULL || name == NULL || page == 0 || (uint16_t)page > 2)
        goto fail;
    if (page == 1) {
        bits = w->page1;
        info = &w->page1_info;
    } else if (page == 2) {
        bits = w->page2;
        info = &w->page2_info;
    } else {
        goto fail;
    }

    lstrcpy(path, name);
    f = _lopen(path, OF_READ);
    if (f == HFILE_ERROR)
        goto fail;
    if (_lread(f, &bfh, 14) != 14)
        goto fail;
    if (_lread(f, &bih, 0x28) != 0x28)
        goto fail;

    if (bih.biClrUsed != 0) {
        ncolors = (uint16_t)bih.biClrUsed;
    } else {
        switch (bih.biBitCount) {
        case 1: ncolors = 2; break;
        case 4: ncolors = 16; break;
        case 8: ncolors = 256; break;
        default: ncolors = 0; break;
        }
    }
    bih.biClrUsed = (int16_t)ncolors;

    if ((uint32_t)(uint16_t)w->width != (uint32_t)bih.biWidth)
        goto fail;
    if ((uint32_t)(uint16_t)w->height != (uint32_t)bih.biHeight)
        goto fail;
    if (bih.biBitCount != 8)
        goto fail;
    if (bih.biCompression == 2)             /* BI_RLE4 */
        goto fail;
    if (bih.biSizeImage == 0) {
        bih.biSizeImage = (uint32_t)(((int32_t)bih.biWidth * bih.biBitCount + 31) / 32) * 4;
        bih.biSizeImage = bih.biSizeImage * (uint32_t)bih.biHeight;
    }
    if (bih.biCompression == BI_RGB && w->page_size != bih.biSizeImage)
        goto fail;

    /* the file's colours go in the colour table for now (overwritten below) */
    bytes = (UINT)(uint16_t)(ncolors << 2);
    if (_lread(f, info->bmiColors, bytes) != bytes)
        goto fail;

    if (bih.biCompression == BI_RGB) {
        left = w->page_size;
        p = bits;
        ok = TRUE;
        while (left > 0x8000) {
            if (_lread(f, p, 0x8000) != 0x8000) {
                ok = FALSE;
                goto read_done;
            }
            p += 0x8000;
            left -= 0x8000;
        }
        ok = _lread(f, p, (uint16_t)left) == (uint16_t)left;
    read_done:
        if (!ok)
            goto fail;
    } else if (bih.biCompression == BI_RLE8) {
        if (!WAP_LoadPageRLE(w, f, &bih, page))
            goto fail;
    } else {
        goto fail;
    }

    for (i = 0; i < 0x100; i++)
        info->bmiColors[i] = (uint16_t)i;
    _lclose(f);
    return TRUE;

fail:
    if (f != HFILE_ERROR)
        _lclose(f);
    return FALSE;
}

/* 1:0a48 */
/* Shows a page with a wipe: 1 rows from the middle out, 2 rows from the top and bottom in,
 * 3 columns from the sides in, 4 columns from the middle out, 5 a box growing from the middle,
 * 6 a box shrinking from the edges; 99 picks one of them at random; 0 or anything else shows the
 * page straight. Pages other than 1 and 2 do nothing. */
BOOL WAP_WipePage(WAP *w, int16_t page, int16_t effect)
{
    uint8_t *bits;
    BITMAPINFO_PAL *info;
    int16_t width, height, n, a, b, l, r, t, bm, cw, ch;

/* row y and column x of the page, at their place in the view */
#define ROW(y) SetDIBitsToDevice(w->hdc, w->view.left, w->view.top + (y), width, 1, 0, \
                                 w->height - (y) - 1, 0, w->height, bits, info, DIB_PAL_COLORS)
#define COL(x) SetDIBitsToDevice(w->hdc, w->view.left + (x), w->view.top, 1, height, (x), \
                                 w->height - height, 0, w->height, bits, info, DIB_PAL_COLORS)
/* part of a column (x, rows t..b) and of a row (y, columns l..r) */
#define VSEG(x, t, b) SetDIBitsToDevice(w->hdc, w->view.left + (x), w->view.top + (t), 1, ch, (x), \
                                        w->height - (b) - 1, 0, w->height, bits, info, DIB_PAL_COLORS)
#define HSEG(y, l) SetDIBitsToDevice(w->hdc, w->view.left + (l), w->view.top + (y), cw, 1, (l), \
                                     w->height - (y) - 1, 0, w->height, bits, info, DIB_PAL_COLORS)

    if (page != 1 && page != 2)
        return TRUE;
    if (effect == 0)
        return WAP_ShowPage(w, page);
    if (page == 2) {
        bits = w->page2;
        info = &w->page2_info;
    } else if (page == 1) {
        bits = w->page1;
        info = &w->page1_info;
    } else {
        return TRUE;
    }

    if (effect == 99)
        effect = ms_rand() % 6 + 1;

    if (effect == 1) {
        /* rows, from the middle out */
        width = w->width;
        height = w->height;
        n = (int16_t)((uint16_t)height >> 1);
        a = n - 1;              /* going up */
        b = n + 1;              /* going down */
        ROW(n);
        if (n > 0) {
            do {
                if (a >= 0)
                    ROW(a);
                if (b < height)
                    ROW(b);
                if (a > 0)
                    a--;
                if (b < height)
                    b++;
            } while (--n != 0);
        }
    } else if (effect == 2) {
        /* rows, from the top and the bottom in */
        width = w->width;
        height = w->height;
        a = 0;                  /* going down */
        b = height - 1;         /* going up */
        n = height / 2;
        if (n > 0) {
            do {
                if (a < height)
                    ROW(a);
                if (b >= 0)
                    ROW(b);
                if (a < height)
                    a++;
                if (b > 0)
                    b--;
            } while (--n != 0);
        }
    } else if (effect == 3) {
        /* columns, from the left and the right in */
        width = w->width;
        height = w->height;
        a = 0;
        b = width - 1;
        n = width / 2;
        if (n > 0) {
            do {
                if (a < width)
                    COL(a);
                if (b >= 0)
                    COL(b);
                if (a < width)
                    a++;
                if (b > 0)
                    b--;
            } while (--n != 0);
        }
    } else if (effect == 4) {
        /* columns, from the middle out */
        width = w->width;
        height = w->height;
        n = width / 2;
        a = n - 1;              /* going left */
        b = n + 1;              /* going right */
        SetDIBitsToDevice(w->hdc, w->view.left + n, w->view.top, 1, height, n, 0, 0, height, bits,
                          info, DIB_PAL_COLORS);
        if (n > 0) {
            do {
                if (a >= 0)
                    COL(a);
                if (b < width)
                    COL(b);
                if (a > 0)
                    a--;
                /* original compares a, not b: b always steps (COL(b) is guarded) */
                if (width - 1 > a)
                    b++;
            } while (--n != 0);
        }
    } else if (effect == 5) {
        /* a box growing from the middle */
        width = w->width;
        height = w->height;
        l = r = width / 2;
        t = bm = height / 2;
        n = width < height ? height : width;
        if (n >= 0) {
            n = (height < width ? width : height) + 1;
            do {
                ch = bm - t + 1;
                VSEG(l, t, bm);
                VSEG(r, t, bm);
                cw = r - l + 1;
                HSEG(t, l);
                HSEG(bm, l);
                if (l > 0)
                    l--;
                if (width - 1 > r)
                    r++;
                if (t > 0)
                    t--;
                if (height - 1 > bm)
                    bm++;
            } while (--n != 0);
        }
    } else if (effect == 6) {
        /* a box shrinking from the edges (its sides cross over and keep going: the original
         * passes the negative sizes on) */
        width = w->width;
        height = w->height;
        l = 0;
        r = width - 1;
        t = 0;
        bm = height - 1;
        n = width < height ? height : width;
        if (n >= 0) {
            n = (height < width ? width : height) + 1;
            do {
                ch = bm - t + 1;
                VSEG(l, t, bm);
                VSEG(r, t, bm);
                cw = r - l + 1;
                HSEG(t, l);
                HSEG(bm, l);
                if (r > 0)
                    r--;
                if (width - 1 > l)
                    l++;
                if (bm > 0)
                    bm--;
                if (height - 1 > t)
                    t++;
            } while (--n != 0);
        }
    } else {
        return WAP_ShowPage(w, page);
    }
    return TRUE;

#undef ROW
#undef COL
#undef VSEG
#undef HSEG
}

/* 1:11a6 */
/* Sets the wipe the next WAP_ShowPage shows its page with. */
BOOL WAP_SetWipe(WAP *w, int16_t effect)
{
    if (w == NULL)
        return FALSE;
    w->wipe = effect;
    return TRUE;
}

/* 1:11c8 */
/* Allocates the pat list: 0x400 pats of 0x28 bytes. */
BOOL WAP_InitPats(WAP *w, uint16_t arg)
{
    HGLOBAL mem;

    if (w == NULL)
        return FALSE;
    w->f4bb0 = arg;
    mem = GlobalAlloc(GMEM_FIXED, 0x400 * sizeof(WAPPAT))         /* 0xA000 */;
    if (mem == NULL)
        return FALSE;
    w->pats = GlobalLock(mem);
    if (w->pats == NULL)
        return FALSE;
    w->pats_mem = mem;
    return TRUE;
}

/* 1:1226 */
/* Adds a pat (image frame drawn at x, y) to this frame's list; NULL when the list is full. */
WAPPAT *WAP_AddPat(WAP *w, int16_t x, int16_t y, int16_t image, int16_t frame)
{
    uint16_t n;
    WAPPAT *pat;

    if (w->pat_count >= 0x400)
        return NULL;
    n = w->pat_count++;
    pat = &w->pats[n];
    pat->index = n;
    pat->x = x;
    pat->y = y;
    pat->image = image;
    pat->frame = frame;
    pat->flags = 0;
    pat->draw_flags = 0;
    pat->drawn_left = -1;
    pat->clip_left = -1;
    return pat;
}

/* 1:12b4 */
/* Draws every pat on page 1: RLE images (flag 1) with WAP_DrawPatNoClip, the others with WAP_DrawPat.
 * Returns how many were drawn. */
uint16_t WAP_DrawPats(WAP *w)
{
    uint16_t drawn = 0;
    uint16_t i = 0;
    WAPPAT *pat;

    if (w->pat_count != 0) {
        do {
            pat = &w->pats[i];
            if (pat->index != -1) {
                if (pat->draw_flags & 1)
                    drawn += WAP_DrawPatNoClip(w, pat);
                else
                    drawn += WAP_DrawPat(w, pat);
            }
            i++;
        } while (w->pat_count > i);
    }
    return drawn;
}

/* 1:1336 */
/* Draws a pat whose image frame is RLE8, centred on (x, y), on page 1, and (unless its flag f0a 1
 * says not to) copies the rectangle to page 2 as well. Not clipped: a pat partly outside the view
 * is not drawn. Records the rectangle drawn in f18 to f26. */
BOOL WAP_DrawPatNoClip(WAP *w, WAPPAT *pat)
{
    int16_t imgi, fr, iw, ih, x0, y0, y, ytop;
    WAPIMAGE *img;
    uint8_t *src, *dst, c1, c2;
    uint32_t *rowp;
    uint32_t ofs;
    int32_t ry;
    uint32_t k;
    uint16_t n;

    if (pat->index == -1 || pat->image == 0 || pat->frame == 0)
        return FALSE;
    imgi = pat->image - 1;
    fr = pat->frame - 1;
    img = &w->images[imgi];
    iw = img->width;
    ih = img->height;
    x0 = pat->x - (int16_t)((uint16_t)iw >> 1) + 1;
    y0 = pat->y - (int16_t)((uint16_t)ih >> 1) + 1;
    if (x0 < 0 || y0 < 0)
        return FALSE;
    if ((uint16_t)w->width < (uint16_t)(iw + x0))
        return FALSE;
    if ((uint16_t)w->height < (uint16_t)(ih + y0))
        return FALSE;

    src = img->data + img->frame_offset[fr];
    y = ih + y0 - 1;            /* RLE8 starts at the bottom row */
    ytop = y0;
    pat->drawn_left = x0;
    pat->drawn_top = y0;
    pat->drawn_right = x0 + iw - 1;
    pat->drawn_bottom = y;
    pat->drawn_width = pat->drawn_right - pat->drawn_left + 1;
    pat->drawn_height = pat->drawn_bottom - pat->drawn_top + 1;
    pat->drawn_offset = (int32_t)(w->row_offset[y0] + (int32_t)pat->drawn_left);
    pat->dib_y = w->height - pat->drawn_height - y0;
    dst = w->page1 + w->row_offset[y] + (int32_t)x0;

    if (y >= y0) {
        rowp = &w->row_offset[y];
        do {
            c1 = *src++;
            c2 = *src++;
            if (c1 != 0) {
                /* a run of c1 bytes c2 */
                for (n = c1; n != 0; n--)
                    *dst++ = c2;
            } else if (c2 == 2) {
                /* delta: only the x step is used, the y byte is skipped */
                dst += *src++;
                src++;
            } else if (c2 == 0) {
                /* end of line: up one row (at the end rowp may step before rowofs[0]; it is not
                 * used then) */
                y--;
                rowp--;
                dst = w->page1 + *rowp + (int32_t)x0;
            } else if (c2 == 1) {
                break;              /* end of bitmap */
            } else {
                /* c2 literal bytes, padded to a word */
                for (n = c2; n != 0; n--)
                    *dst++ = *src++;
                if (c2 & 1)
                    src++;
            }
        } while (y >= ytop);
    }

    if (pat->flags & 1)
        return TRUE;

    /* copy the rectangle to page 2, a row at a time from the top, in whole dwords (one more than
     * the width needs) */
    ofs = (uint32_t)pat->drawn_offset;
    ry = pat->drawn_top;
    if ((uint32_t)ry > (uint32_t)(int32_t)pat->drawn_bottom)
        return TRUE;
    do {
        uint8_t *s = w->page1 + ofs;
        uint8_t *d = w->page2 + ofs;
        k = 0;
        do {
            memcpy(d, s, 4);
            s += 4;
            d += 4;
            k++;
        } while ((uint32_t)((uint16_t)pat->drawn_width >> 2) >= k);
        ofs -= (uint16_t)w->stride;
        ry++;
    } while ((uint32_t)(int32_t)pat->drawn_bottom >= (uint32_t)ry);
    return TRUE;
}

/* 2:a220 */
/* Two rectangles (left, top, right, bottom) close enough: each left and right edge within dx of
 * the other's, each top and bottom within dy. If so, out gets the rectangle around both, its
 * width and height, and the smaller of ka and kb; returns TRUE. A rectangle with left -1 is none. */
BOOL WAP_MergeRects(const int16_t *a, uint16_t ka, const int16_t *b, uint16_t kb, int16_t dx,
                int16_t dy, int16_t *out)
{
    int16_t d;

    if (a[0] == -1 || b[0] == -1)
        return FALSE;
    d = a[0] - b[0];
    if ((d < 0 ? -d : d) > dx)
        return FALSE;
    d = a[2] - b[2];
    if ((d < 0 ? -d : d) > dx)
        return FALSE;
    d = a[1] - b[1];
    if ((d < 0 ? -d : d) > dy)
        return FALSE;
    d = a[3] - b[3];
    if ((d < 0 ? -d : d) > dy)
        return FALSE;
    out[0] = b[0] > a[0] ? a[0] : b[0];
    out[2] = b[2] < a[2] ? a[2] : b[2];
    out[1] = b[1] > a[1] ? a[1] : b[1];
    out[3] = b[3] < a[3] ? a[3] : b[3];
    out[4] = out[2] - out[0] + 1;
    out[5] = out[3] - out[1] + 1;
    out[6] = kb < ka ? kb : ka;
    return TRUE;
}

/* 2:a30c */
/* Reads the RLE8 bits of a BMP (bih->biSizeImage bytes from f) and unpacks them into page 1 or 2. */
BOOL WAP_LoadPageRLE(WAP *w, HFILE f, const BITMAPINFOHEADER *bih, int16_t page)
{
    HGLOBAL mem;
    uint8_t *buf, *src, *dst, *p, *pagebits;
    uint32_t size, left;
    uint32_t *rowp;
    int16_t y;
    uint8_t c1, c2;
    uint16_t n;
    BOOL ok;

    if (f == HFILE_ERROR || bih == NULL)
        return FALSE;
    if (page != 1 && page != 2)
        return FALSE;
    if (bih->biSizeImage == 0)
        return FALSE;
    size = bih->biSizeImage;
    mem = GlobalAlloc(GMEM_FIXED, size);
    if (mem == NULL)
        return FALSE;
    buf = GlobalLock(mem);
    if (buf == NULL) {
        GlobalFree(mem);
        return FALSE;
    }

    left = size;
    p = buf;
    ok = TRUE;
    while (left > 0x8000) {
        if (_lread(f, p, 0x8000) != 0x8000) {
            ok = FALSE;
            goto read_done;
        }
        p += 0x8000;
        left -= 0x8000;
    }
    ok = _lread(f, p, (uint16_t)left) == (uint16_t)left;
read_done:
    if (!ok) {
        GlobalUnlock(mem);
        GlobalFree(mem);
        return FALSE;
    }

    /* the first row in the file is the bottom one */
    y = w->height - 1;
    pagebits = page == 1 ? w->page1 : w->page2;
    dst = pagebits + w->row_offset[y];
    src = buf;
    if (y >= 0) {
        rowp = &w->row_offset[y];
        do {
            c1 = *src++;
            c2 = *src++;
            if (c1 != 0) {
                for (n = c1; n != 0; n--)
                    *dst++ = c2;
            } else if (c2 == 2) {
                /* delta: only the x step is used, the y byte is skipped */
                dst += *src++;
                src++;
            } else if (c2 == 0) {
                /* end of line (rowp may step before rowofs[0] at the end; not used then) */
                rowp--;
                y--;
                dst = (page == 1 ? w->page1 : w->page2) + *rowp;
            } else if (c2 == 1) {
                break;
            } else {
                for (n = c2; n != 0; n--)
                    *dst++ = *src++;
                if (c2 & 1)
                    src++;
            }
        } while (y >= 0);
    }
    GlobalUnlock(mem);
    GlobalFree(mem);
    return TRUE;
}

/* 2:a602 */
/* Allocates and clears the WAP context. Notes whether the display has a palette. */
WAP *WAP_Init(HWND hwnd, int16_t arg)
{
    HGLOBAL mem;
    WAP *w;
    HDC dc;

    if (hwnd == NULL)
        return NULL;
    mem = GlobalAlloc(GMEM_FIXED, sizeof(WAP))    /* 0x8F2C in the original */;
    if (mem == NULL)
        return NULL;
    w = GlobalLock(mem);
    if (w == NULL) {
        GlobalFree(mem);
        return NULL;
    }
    dc = GetDC(NULL);
    if (GetDeviceCaps(dc, RASTERCAPS) & RC_PALETTE)
        w->pal_device_init = 1;
    else
        w->pal_device_init = 0;
    ReleaseDC(NULL, dc);
    w->self_mem = mem;
    w->hwnd = hwnd;
    w->f8f2a = arg;

    w->image_count = 0;
    w->f0002 = 0;
    w->f1d06 = NULL;
    w->view.left = 0;
    w->view.right = 0;
    w->view.top = 0;
    w->view.bottom = 0;
    w->width = 0;
    w->height = 0;
    w->f2622 = 0;
    w->hdc = NULL;
    w->page1 = NULL;
    w->page2 = NULL;
    w->f37a0 = 0;
    w->f37a2 = 0;
    w->f37a4 = 0;
    w->page_size = 0;
    w->stride = 0;
    w->pat_count = 0;
    w->f4bb0 = 0;
    w->room_count = 0;
    w->room = -1;
    w->tile_height = 0;
    w->tile_width = 0;
    w->map_left = 0;
    w->map_top = 0;
    w->map_rows = 0;
    w->map_cols = 0;
    w->class1_size = 0;
    w->class2_size = 0;
    w->class3_size = 0;
    w->class4_size = 0;
    w->class5_size = 0;
    w->class6_size = 0;
    w->class7_size = 0;
    w->class1_used = 0;
    w->class2_used = 0;
    w->class3_used = 0;
    w->class4_used = 0;
    w->class5_used = 0;
    w->class6_used = 0;
    w->class7_used = 0;
    w->f85ca = 0;
    return w;
}

/* 2:a77a */
/* Frees everything: the images' memory, the palettes, the pages, the rooms' memory, the sprites
 * and the context itself. */
void WAP_Done(WAP *w)
{
    int i;
    WAPIMAGE *img;
    WAPROOM *room;

    /* A handle is cleared only when GlobalFree fails (it returns NULL on success): a bug, kept. */
    if (w != NULL) {
        for (i = 0, img = w->images; i < 0x100; i++, img++) {
            if (img->frame_offset_mem != NULL) {
                GlobalUnlock(img->frame_offset_mem);
                if (GlobalFree(img->frame_offset_mem) != NULL)
                    img->frame_offset_mem = NULL;
            }
            if (img->frame_size_mem != NULL) {
                GlobalUnlock(img->frame_size_mem);
                if (GlobalFree(img->frame_size_mem) != NULL)
                    img->frame_size_mem = NULL;
            }
            if (img->data_mem != NULL) {
                GlobalUnlock(img->data_mem);
                if (GlobalFree(img->data_mem) != NULL)
                    img->data_mem = NULL;
            }
        }
        if (w->f1d06 != NULL)
            DeleteObject(w->f1d06);
    }
    if (w != NULL) {
        if (w->page1_mem != NULL) {
            GlobalUnlock(w->page1_mem);
            if (GlobalFree(w->page1_mem) != NULL)
                w->page1_mem = NULL;
        }
        if (w->page2_mem != NULL) {
            GlobalUnlock(w->page2_mem);
            if (GlobalFree(w->page2_mem) != NULL)
                w->page2_mem = NULL;
        }
        if (w->f262a != NULL)
            DeleteObject(w->f262a);
    }
    if (w != NULL) {
        for (i = 0, room = w->rooms; i < 0x100; i++, room++) {
            if (room->tile_map_mem != NULL) {
                GlobalUnlock(room->tile_map_mem);
                if (GlobalFree(room->tile_map_mem) != NULL)
                    room->tile_map_mem = NULL;
            }
            if (room->objects_mem != NULL) {
                GlobalUnlock(room->objects_mem);
                if (GlobalFree(room->objects_mem) != NULL)
                    room->objects_mem = NULL;
            }
        }
    }
    if (w != NULL) {
        if (w->sprites_mem != NULL) {
            GlobalUnlock(w->sprites_mem);
            GlobalFree(w->sprites_mem);
        }
    }
    /* the original does this even when w is NULL (and would fault) */
    GlobalUnlock(w->self_mem);
    GlobalFree(w->self_mem);
}
