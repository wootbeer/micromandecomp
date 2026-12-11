/* A_pages.c: the WAP engine's pages (the two 8-bit DIB buffers and showing them), the wipes, the
 * "pats" (draw requests), the RLE8 drawing, WAP_Init and WAP_Done.
 *
 * 1:0000-1:179A and 2:A220-2:A970 of MICRO1.EXE.
 *
 * Page 1 is the work page the frame is drawn on, page 2 the background it is restored from; both are
 * bottom-up 8-bit DIBs of view width x (view height + 1) bytes, row y (from the top) at rowofs[y].
 */
#include "wap.h"

BOOL sub_1_0346(WAP *w, uint16_t page);
BOOL sub_1_0a48(WAP *w, int16_t page, int16_t effect);
BOOL sub_1_1336(WAP *w, WAPPAT *pat);
BOOL sub_2_a30c(WAP *w, HFILE f, const BITMAPINFOHEADER *bih, int16_t page);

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

    w->f2616 = rc;
    w->f261e = rc.right - rc.left + 1;
    w->f2620 = rc.bottom - rc.top + 1;
    width = w->f261e;
    height = w->f2620;
    if (width & 3)
        return FALSE;
    if ((uint16_t)w->f261e > 0x500 || (uint16_t)w->f2620 > 0x500)
        return FALSE;

    w->f2f3e = hdc;
    SetMapMode(hdc, MM_TEXT);
    w->f262a = NULL;
    w->f262c = 0;
    w->f2632.palNumEntries = 0x100;
    w->f2632.palVersion = 0x300;
    w->f37ac = w->f261e;
    w->f37a8 = (uint32_t)(uint16_t)w->f261e * (uint16_t)w->f2620;
    w->f2622 = arg;
    w->f2624 = 0;
    w->f2626 = 0;

    /* bottom-up: the last row is first in the buffer */
    if (height != 0) {
        ofs = 0;
        row = &w->f37ae[height - 1];
        for (i = height; i != 0; i--) {
            *row-- = ofs;
            ofs += width;
        }
    }

    w->f2f48.bmiHeader.biSize = 0x28;
    w->f2f48.bmiHeader.biWidth = width;
    w->f2f48.bmiHeader.biHeight = height;
    w->f2f48.bmiHeader.biPlanes = 1;
    w->f2f48.bmiHeader.biBitCount = 8;
    w->f2f48.bmiHeader.biCompression = BI_RGB;
    w->f2f48.bmiHeader.biSizeImage = (uint32_t)width * height;
    w->f2f48.bmiHeader.biXPelsPerMeter = 100;
    w->f2f48.bmiHeader.biYPelsPerMeter = 100;
    w->f2f48.bmiHeader.biClrUsed = 0x100;
    w->f2f48.bmiHeader.biClrImportant = 0;

    w->f3374.bmiHeader.biSize = 0x28;
    w->f3374.bmiHeader.biWidth = width;
    w->f3374.bmiHeader.biHeight = height;
    w->f3374.bmiHeader.biPlanes = 1;
    w->f3374.bmiHeader.biBitCount = 8;
    w->f3374.bmiHeader.biCompression = BI_RGB;
    w->f3374.bmiHeader.biSizeImage = (uint32_t)width * height;
    w->f3374.bmiHeader.biXPelsPerMeter = 100;
    w->f3374.bmiHeader.biYPelsPerMeter = 100;
    w->f3374.bmiHeader.biClrUsed = 0x100;
    w->f3374.bmiHeader.biClrImportant = 0;

    /* one spare row: the RLE copy in 1:1336 writes up to 4 bytes past a row */
    size = (uint32_t)width * ((uint32_t)height + 1);
    mem = GlobalAlloc(GMEM_MOVEABLE, size);
    if (mem == NULL)
        return FALSE;
    w->f2f40 = GlobalLock(mem);
    if (w->f2f40 == NULL)
        return FALSE;
    w->f2f3a = mem;
    mem = GlobalAlloc(GMEM_MOVEABLE, size);
    if (mem == NULL)
        return FALSE;
    w->f2f44 = GlobalLock(mem);
    if (w->f2f44 == NULL)
        return FALSE;
    w->f2f3c = mem;

    /* DIB_PAL_COLORS: colour i is palette entry i */
    for (i = 0; i < 0x100; i++)
        w->f2f48.bmiColors[i] = (uint16_t)i;
    for (i = 0; i < 0x100; i++)
        w->f3374.bmiColors[i] = (uint16_t)i;
    return TRUE;
}

/* 1:0346 */
/* Shows page 1 or 2 in the view: with the wipe set by sub_1_11a6 (once), or straight. Page 0
 * does nothing. */
BOOL sub_1_0346(WAP *w, uint16_t page)
{
    uint8_t *bits;
    BITMAPINFO_PAL *info;

    if (page == 0)
        return TRUE;
    if (page > 2)
        return FALSE;
    if (w->f2626 != 0) {
        sub_1_0a48(w, page, w->f2626);
        w->f2626 = 0;
        return TRUE;
    }
    if (page == 1) {
        bits = w->f2f40;
        info = &w->f2f48;
    } else if (page == 2) {
        bits = w->f2f44;
        info = &w->f3374;
    } else {
        return FALSE;
    }
    SetDIBitsToDevice(w->f2f3e, w->f2616.left, w->f2616.top, w->f261e, w->f2620, 0, 0, 0,
                      w->f2620, bits, info, DIB_PAL_COLORS);
    return TRUE;
}

/* 1:03f0 */
/* Copies page `from` to page `to`, pixels and colour table; `to` 0 shows `from` instead. */
BOOL sub_1_03f0(WAP *w, uint16_t from, uint16_t to)
{
    uint32_t *src, *dst;
    BITMAPINFO_PAL *srcinfo, *dstinfo;
    uint32_t i;

    if (from == 0 || from > 2 || to > 2)
        return FALSE;
    if (to == from)
        return TRUE;
    if (to == 0)
        return sub_1_0346(w, from);
    if (from == 2 && to == 1) {
        src = (uint32_t *)w->f2f44;
        dst = (uint32_t *)w->f2f40;
        srcinfo = &w->f3374;
        dstinfo = &w->f2f48;
    } else if (from == 1 && to == 2) {
        src = (uint32_t *)w->f2f40;
        dst = (uint32_t *)w->f2f44;
        srcinfo = &w->f2f48;
        dstinfo = &w->f3374;
    } else {
        return FALSE;
    }
    for (i = 0; i < w->f37a8 >> 2; i++)
        *dst++ = *src++;
    /* the whole 1024-byte colour area, as 256 dwords */
    memcpy(dstinfo->bmiColors, srcinfo->bmiColors, sizeof dstinfo->bmiColors);
    return TRUE;
}

/* 1:0602 */
/* Puts the frame on the screen. After a full redraw was asked for (f2624): forgets the pats,
 * frees the sprites marked for deletion, shows page 1 whole and restores page 1 from page 2;
 * otherwise draws only what changed (sub_1_3c74, WAP_ShowSprites). */
BOOL sub_1_0602(WAP *w)
{
    WAPSPRITE *spr;
    int16_t i;

    if (w->f2624 != 0) {
        w->f4bae = 0;
        spr = w->f85ec;
        for (i = 0; i < w->f85da; i++, spr++) {
            if (spr->f00 == -1)
                continue;
            if ((spr->f1c & 1) && spr != NULL) {
                /* one fewer of its class (the class counters, in this order) */
                switch (spr->f18) {
                case 1: w->f85de--; break;
                case 2: w->f85dc--; break;
                case 3: w->f85e0--; break;
                case 4: w->f85e2--; break;
                case 5: w->f85e4--; break;
                case 6: w->f85e6--; break;
                case 7: w->f85e8--; break;
                }
                if ((spr->f20 & 0x2000) && (spr->f20 & 2))
                    spr->f9e->f52 |= 0x4000;    /* byte 53 |= 0x40 */
                spr->f00 = -1;
                spr->fa2 = 0;
                w->f85ea--;
            }
            /* this frame's rectangle becomes the last frame's */
            spr->fe6 = spr->fd4;
            spr->fe8 = spr->fd6;
            spr->fea = spr->fd8;
            spr->fec = spr->fda;
            spr->fee = spr->fdc;
            spr->ff0 = spr->fde;
            spr->fe4 = spr->fd2;
            spr->fd4 = -1;
        }
        sub_1_0346(w, 1);
        sub_1_03f0(w, 2, 1);
        w->f2624 = 0;
    } else {
        sub_1_3c74(w);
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
        bits = w->f2f40;
        info = &w->f2f48;
    } else if (page == 2) {
        bits = w->f2f44;
        info = &w->f3374;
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

    if ((uint32_t)(uint16_t)w->f261e != (uint32_t)bih.biWidth)
        goto fail;
    if ((uint32_t)(uint16_t)w->f2620 != (uint32_t)bih.biHeight)
        goto fail;
    if (bih.biBitCount != 8)
        goto fail;
    if (bih.biCompression == 2)             /* BI_RLE4 */
        goto fail;
    if (bih.biSizeImage == 0) {
        bih.biSizeImage = (uint32_t)(((int32_t)bih.biWidth * bih.biBitCount + 31) / 32) * 4;
        bih.biSizeImage = bih.biSizeImage * (uint32_t)bih.biHeight;
    }
    if (bih.biCompression == BI_RGB && w->f37a8 != bih.biSizeImage)
        goto fail;

    /* the file's colours go in the colour table for now (overwritten below) */
    bytes = (UINT)(uint16_t)(ncolors << 2);
    if (_lread(f, info->bmiColors, bytes) != bytes)
        goto fail;

    if (bih.biCompression == BI_RGB) {
        left = w->f37a8;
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
        if (!sub_2_a30c(w, f, &bih, page))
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
BOOL sub_1_0a48(WAP *w, int16_t page, int16_t effect)
{
    uint8_t *bits;
    BITMAPINFO_PAL *info;
    int16_t width, height, n, a, b, l, r, t, bm, cw, ch;

/* row y and column x of the page, at their place in the view */
#define ROW(y) SetDIBitsToDevice(w->f2f3e, w->f2616.left, w->f2616.top + (y), width, 1, 0, \
                                 w->f2620 - (y) - 1, 0, w->f2620, bits, info, DIB_PAL_COLORS)
#define COL(x) SetDIBitsToDevice(w->f2f3e, w->f2616.left + (x), w->f2616.top, 1, height, (x), \
                                 w->f2620 - height, 0, w->f2620, bits, info, DIB_PAL_COLORS)
/* part of a column (x, rows t..b) and of a row (y, columns l..r) */
#define VSEG(x, t, b) SetDIBitsToDevice(w->f2f3e, w->f2616.left + (x), w->f2616.top + (t), 1, ch, (x), \
                                        w->f2620 - (b) - 1, 0, w->f2620, bits, info, DIB_PAL_COLORS)
#define HSEG(y, l) SetDIBitsToDevice(w->f2f3e, w->f2616.left + (l), w->f2616.top + (y), cw, 1, (l), \
                                     w->f2620 - (y) - 1, 0, w->f2620, bits, info, DIB_PAL_COLORS)

    if (page != 1 && page != 2)
        return TRUE;
    if (effect == 0)
        return sub_1_0346(w, page);
    if (page == 2) {
        bits = w->f2f44;
        info = &w->f3374;
    } else if (page == 1) {
        bits = w->f2f40;
        info = &w->f2f48;
    } else {
        return TRUE;
    }

    if (effect == 99)
        effect = ms_rand() % 6 + 1;

    if (effect == 1) {
        /* rows, from the middle out */
        width = w->f261e;
        height = w->f2620;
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
        width = w->f261e;
        height = w->f2620;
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
        width = w->f261e;
        height = w->f2620;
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
        width = w->f261e;
        height = w->f2620;
        n = width / 2;
        a = n - 1;              /* going left */
        b = n + 1;              /* going right */
        SetDIBitsToDevice(w->f2f3e, w->f2616.left + n, w->f2616.top, 1, height, n, 0, 0, height, bits,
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
        width = w->f261e;
        height = w->f2620;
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
        width = w->f261e;
        height = w->f2620;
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
        return sub_1_0346(w, page);
    }
    return TRUE;

#undef ROW
#undef COL
#undef VSEG
#undef HSEG
}

/* 1:11a6 */
/* Sets the wipe the next sub_1_0346 shows its page with. */
BOOL sub_1_11a6(WAP *w, int16_t effect)
{
    if (w == NULL)
        return FALSE;
    w->f2626 = effect;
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
    w->f4bb2 = GlobalLock(mem);
    if (w->f4bb2 == NULL)
        return FALSE;
    w->f4bb6 = mem;
    return TRUE;
}

/* 1:1226 */
/* Adds a pat (image frame drawn at x, y) to this frame's list; NULL when the list is full. */
WAPPAT *sub_1_1226(WAP *w, int16_t x, int16_t y, int16_t image, int16_t frame)
{
    uint16_t n;
    WAPPAT *pat;

    if (w->f4bae >= 0x400)
        return NULL;
    n = w->f4bae++;
    pat = &w->f4bb2[n];
    pat->f00 = n;
    pat->f02 = x;
    pat->f04 = y;
    pat->f06 = image;
    pat->f08 = frame;
    pat->f0a = 0;
    pat->f0c = 0;
    pat->f18 = -1;
    pat->f0e = -1;
    return pat;
}

/* 1:12b4 */
/* Draws every pat on page 1: RLE images (flag 1) with sub_1_1336, the others with sub_1_179a.
 * Returns how many were drawn. */
uint16_t sub_1_12b4(WAP *w)
{
    uint16_t drawn = 0;
    uint16_t i = 0;
    WAPPAT *pat;

    if (w->f4bae != 0) {
        do {
            pat = &w->f4bb2[i];
            if (pat->f00 != -1) {
                if (pat->f0c & 1)
                    drawn += sub_1_1336(w, pat);
                else
                    drawn += sub_1_179a(w, pat);
            }
            i++;
        } while (w->f4bae > i);
    }
    return drawn;
}

/* 1:1336 */
/* Draws a pat whose image frame is RLE8, centred on (x, y), on page 1, and (unless its flag f0a 1
 * says not to) copies the rectangle to page 2 as well. Not clipped: a pat partly outside the view
 * is not drawn. Records the rectangle drawn in f18 to f26. */
BOOL sub_1_1336(WAP *w, WAPPAT *pat)
{
    int16_t imgi, fr, iw, ih, x0, y0, y, ytop;
    WAPIMAGE *img;
    uint8_t *src, *dst, c1, c2;
    uint32_t *rowp;
    uint32_t ofs;
    int32_t ry;
    uint32_t k;
    uint16_t n;

    if (pat->f00 == -1 || pat->f06 == 0 || pat->f08 == 0)
        return FALSE;
    imgi = pat->f06 - 1;
    fr = pat->f08 - 1;
    img = &w->images[imgi];
    iw = img->f04;
    ih = img->f06;
    x0 = pat->f02 - (int16_t)((uint16_t)iw >> 1) + 1;
    y0 = pat->f04 - (int16_t)((uint16_t)ih >> 1) + 1;
    if (x0 < 0 || y0 < 0)
        return FALSE;
    if ((uint16_t)w->f261e < (uint16_t)(iw + x0))
        return FALSE;
    if ((uint16_t)w->f2620 < (uint16_t)(ih + y0))
        return FALSE;

    src = img->f18 + img->f10[fr];
    y = ih + y0 - 1;            /* RLE8 starts at the bottom row */
    ytop = y0;
    pat->f18 = x0;
    pat->f1a = y0;
    pat->f1c = x0 + iw - 1;
    pat->f1e = y;
    pat->f20 = pat->f1c - pat->f18 + 1;
    pat->f22 = pat->f1e - pat->f1a + 1;
    pat->f24 = (int32_t)(w->f37ae[y0] + (int32_t)pat->f18);
    pat->f16 = w->f2620 - pat->f22 - y0;
    dst = w->f2f40 + w->f37ae[y] + (int32_t)x0;

    if (y >= y0) {
        rowp = &w->f37ae[y];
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
                dst = w->f2f40 + *rowp + (int32_t)x0;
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

    if (pat->f0a & 1)
        return TRUE;

    /* copy the rectangle to page 2, a row at a time from the top, in whole dwords (one more than
     * the width needs) */
    ofs = (uint32_t)pat->f24;
    ry = pat->f1a;
    if ((uint32_t)ry > (uint32_t)(int32_t)pat->f1e)
        return TRUE;
    do {
        uint8_t *s = w->f2f40 + ofs;
        uint8_t *d = w->f2f44 + ofs;
        k = 0;
        do {
            memcpy(d, s, 4);
            s += 4;
            d += 4;
            k++;
        } while ((uint32_t)((uint16_t)pat->f20 >> 2) >= k);
        ofs -= (uint16_t)w->f37ac;
        ry++;
    } while ((uint32_t)(int32_t)pat->f1e >= (uint32_t)ry);
    return TRUE;
}

/* 2:a220 */
/* Two rectangles (left, top, right, bottom) close enough: each left and right edge within dx of
 * the other's, each top and bottom within dy. If so, out gets the rectangle around both, its
 * width and height, and the smaller of ka and kb; returns TRUE. A rectangle with left -1 is none. */
BOOL sub_2_a220(const int16_t *a, uint16_t ka, const int16_t *b, uint16_t kb, int16_t dx,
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
BOOL sub_2_a30c(WAP *w, HFILE f, const BITMAPINFOHEADER *bih, int16_t page)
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
    y = w->f2620 - 1;
    pagebits = page == 1 ? w->f2f40 : w->f2f44;
    dst = pagebits + w->f37ae[y];
    src = buf;
    if (y >= 0) {
        rowp = &w->f37ae[y];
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
                dst = (page == 1 ? w->f2f40 : w->f2f44) + *rowp;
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
        w->f8f28 = 1;
    else
        w->f8f28 = 0;
    ReleaseDC(NULL, dc);
    w->f8f24 = mem;
    w->f8f26 = hwnd;
    w->f8f2a = arg;

    w->f0000 = 0;
    w->f0002 = 0;
    w->f1d06 = NULL;
    w->f2616.left = 0;
    w->f2616.right = 0;
    w->f2616.top = 0;
    w->f2616.bottom = 0;
    w->f261e = 0;
    w->f2620 = 0;
    w->f2622 = 0;
    w->f2f3e = NULL;
    w->f2f40 = NULL;
    w->f2f44 = NULL;
    w->f37a0 = 0;
    w->f37a2 = 0;
    w->f37a4 = 0;
    w->f37a8 = 0;
    w->f37ac = 0;
    w->f4bae = 0;
    w->f4bb0 = 0;
    w->f4bb8 = 0;
    w->f4bba = -1;
    w->f4bbc = 0;
    w->f4bbe = 0;
    w->f4bc0 = 0;
    w->f4bc2 = 0;
    w->f4bc4 = 0;
    w->f4bc6 = 0;
    w->f85ce = 0;
    w->f85cc = 0;
    w->f85d0 = 0;
    w->f85d2 = 0;
    w->f85d4 = 0;
    w->f85d6 = 0;
    w->f85d8 = 0;
    w->f85de = 0;
    w->f85dc = 0;
    w->f85e0 = 0;
    w->f85e2 = 0;
    w->f85e4 = 0;
    w->f85e6 = 0;
    w->f85e8 = 0;
    w->f85ca = 0;
    return w;
}

/* 2:a77a */
/* Frees everything: the images' memory, the palettes, the pages, the rooms' memory, the sprites
 * and the context itself. */
void sub_2_a77a(WAP *w)
{
    int i;
    WAPIMAGE *img;
    WAPROOM *room;

    /* A handle is cleared only when GlobalFree fails (it returns NULL on success): a bug, kept. */
    if (w != NULL) {
        for (i = 0, img = w->images; i < 0x100; i++, img++) {
            if (img->f0a != NULL) {
                GlobalUnlock(img->f0a);
                if (GlobalFree(img->f0a) != NULL)
                    img->f0a = NULL;
            }
            if (img->f0c != NULL) {
                GlobalUnlock(img->f0c);
                if (GlobalFree(img->f0c) != NULL)
                    img->f0c = NULL;
            }
            if (img->f0e != NULL) {
                GlobalUnlock(img->f0e);
                if (GlobalFree(img->f0e) != NULL)
                    img->f0e = NULL;
            }
        }
        if (w->f1d06 != NULL)
            DeleteObject(w->f1d06);
    }
    if (w != NULL) {
        if (w->f2f3a != NULL) {
            GlobalUnlock(w->f2f3a);
            if (GlobalFree(w->f2f3a) != NULL)
                w->f2f3a = NULL;
        }
        if (w->f2f3c != NULL) {
            GlobalUnlock(w->f2f3c);
            if (GlobalFree(w->f2f3c) != NULL)
                w->f2f3c = NULL;
        }
        if (w->f262a != NULL)
            DeleteObject(w->f262a);
    }
    if (w != NULL) {
        for (i = 0, room = w->rooms; i < 0x100; i++, room++) {
            if (room->f12 != NULL) {
                GlobalUnlock(room->f12);
                if (GlobalFree(room->f12) != NULL)
                    room->f12 = NULL;
            }
            if (room->f18 != NULL) {
                GlobalUnlock(room->f18);
                if (GlobalFree(room->f18) != NULL)
                    room->f18 = NULL;
            }
        }
    }
    if (w != NULL) {
        if (w->f8610 != NULL) {
            GlobalUnlock(w->f8610);
            GlobalFree(w->f8610);
        }
    }
    /* the original does this even when w is NULL (and would fault) */
    GlobalUnlock(w->f8f24);
    GlobalFree(w->f8f24);
}
