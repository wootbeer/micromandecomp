/* A_pages.c: pages and pats (matching build). See src/wap/A_pages.c. */
#include "mm16.h"

/* differs: the shape is right (DWORD width/height copies, the row offsets as i * width, the
 * colour loops two words a pass) but the original reloads width into cx and keeps height from
 * ax, keeps the copies for page 2 in registers, multiplies through push/pop, and its first
 * colour loop loads i + 1 before i */
/* 1:0000 */
BOOL WAP_InitPages(WAP FAR *w, RECT rc, HDC hdc, int arg)
{
    unsigned width, height;
    DWORD i, size;
    DWORD dw, dh;
    LONG lw, lh;
    HGLOBAL mem;

    if (w == NULL || hdc == NULL)
        goto fail;

    w->view = rc;
    w->width = rc.right - rc.left + 1;
    w->height = rc.bottom - rc.top + 1;
    height = w->height;
    width = w->width;
    if (width & 3)
        goto fail;
    if ((unsigned)w->width > 0x500 || (unsigned)w->height > 0x500)
        goto fail;

    w->hdc = hdc;
    SetMapMode(hdc, MM_TEXT);
    w->f262a = NULL;
    w->f262c = NULL;
    w->f2632.palNumEntries = 0x100;
    w->f2632.palVersion = 0x300;
    w->stride = w->width;
    w->page_size = (DWORD)(unsigned)w->width * (unsigned)w->height;
    w->f2622 = arg;
    w->full_redraw = 0;
    w->wipe = 0;
    lw = width;
    dw = width;
    lh = height;
    dh = height;

    for (i = 0; i < height; i++)
        w->row_offset[height - 1 - i] = i * dw;

    w->page1_info.biSize = 0x28;
    w->page1_info.biWidth = lw;
    w->page1_info.biHeight = lh;
    w->page1_info.biPlanes = 1;
    w->page1_info.biBitCount = 8;
    w->page1_info.biCompression = BI_RGB;
    w->page1_info.biSizeImage = dw * dh;
    w->page1_info.biXPelsPerMeter = 100;
    w->page1_info.biYPelsPerMeter = 100;
    w->page1_info.biClrUsed = 0x100;
    w->page1_info.biClrImportant = 0;

    w->page2_info.biSize = 0x28;
    w->page2_info.biWidth = lw;
    w->page2_info.biHeight = lh;
    w->page2_info.biPlanes = 1;
    w->page2_info.biBitCount = 8;
    w->page2_info.biCompression = BI_RGB;
    w->page2_info.biSizeImage = dw * dh;
    w->page2_info.biXPelsPerMeter = 100;
    w->page2_info.biYPelsPerMeter = 100;
    w->page2_info.biClrUsed = 0x100;
    w->page2_info.biClrImportant = 0;

    size = dw * (dh + 1);
    mem = GlobalAlloc(GMEM_MOVEABLE, size);
    if (mem == NULL)
        goto fail;
    w->page1 = (BYTE FAR *)GlobalLock(mem);
    if (w->page1 == NULL)
        goto fail;
    w->page1_mem = mem;
    mem = GlobalAlloc(GMEM_MOVEABLE, size);
    if (mem == NULL)
        goto fail;
    w->page2 = (BYTE FAR *)GlobalLock(mem);
    if (w->page2 == NULL)
        goto fail;
    w->page2_mem = mem;

    for (i = 0; i < 0x100; i += 2) {
        ((WORD FAR *)(&w->page1_info + 1))[(unsigned)i] = (WORD)i;
        ((WORD FAR *)(&w->page1_info + 1))[(unsigned)i + 1] = (WORD)i + 1;
    }
    for (i = 0; i < 0x100; i += 2) {
        ((WORD FAR *)(&w->page2_info + 1))[(unsigned)i] = (WORD)i;
        ((WORD FAR *)(&w->page2_info + 1))[(unsigned)i + 1] = (WORD)i + 1;
    }
    return TRUE;
fail:
    return FALSE;
}

/* differs: the original keeps w in di but `bits` in [bp-4] (page stays live in si); here bits
 * takes si. Control flow and everything else match. */
/* 1:0346 */
BOOL WAP_ShowPage(WAP FAR *w, unsigned page)
{
    BYTE FAR *bits;
    LPBITMAPINFO info;

    if (page != 0) {
        if (page <= 2) {
            if (w->wipe != 0) {
                WAP_WipePage(w, page, w->wipe);
                w->wipe = 0;
            } else {
                if (page == 1) {
                    bits = w->page1;
                    info = (LPBITMAPINFO)&w->page1_info;
                } else {
                    if (page != 2)
                        return FALSE;
                    bits = w->page2;
                    info = (LPBITMAPINFO)&w->page2_info;
                }
                SetDIBitsToDevice(w->hdc, w->view.left, w->view.top, w->width, w->height, 0, 0, 0,
                                  w->height, bits, info, DIB_PAL_COLORS);
            }
        } else
            return FALSE;
    }
    return TRUE;
}

/* matches but for the padding byte after it: 90 (nop) here, 00 in MICRO1.EXE */
/* 1:0602 */
BOOL WAP_ShowFrame(WAP FAR *w)
{
    WAPSPRITE FAR *spr;
    int i;

    if (w->full_redraw != 0) {
        w->pat_count = 0;
        spr = w->sprites;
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
                spr->proc = 0;
                w->sprites_live--;
            }
            *(RECT FAR *)&spr->old_left = *(RECT FAR *)&spr->drawn_left;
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

/* differs: w is in si and ncolors/ok in di in the original (swapped here), the file handle stays
 * in memory there, and the colour-table loop is unrolled (two words a pass) differently */
/* 1:0780 */
BOOL WAP_LoadPage(WAP FAR *w, LPCSTR name, int page)
{
    char path[128];
    BITMAPFILEHEADER bfh;
    BITMAPINFO bi;
    BITMAPINFO FAR *info;
    HFILE f = HFILE_ERROR;
    BYTE FAR *bits;
    BYTE _huge *p;
    LPBITMAPINFOHEADER lpbi;
    DWORD left;
    int ncolors;
    BOOL ok;
    unsigned i;

    if (w == NULL || name == NULL || page == 0 || (unsigned)page > 2)
        goto fail;
    if (page == 1) {
        bits = w->page1;
        info = (BITMAPINFO FAR *)&w->page1_info;
    } else if (page == 2) {
        bits = w->page2;
        info = (BITMAPINFO FAR *)&w->page2_info;
    } else {
        goto fail;
    }
    lpbi = &bi.bmiHeader;

    lstrcpy(path, name);
    f = _lopen(path, OF_READ);
    if (f == HFILE_ERROR)
        goto fail;
    if (_lread(f, &bfh, 14) != 14)
        goto fail;
    if (_lread(f, &bi.bmiHeader, 0x28) != 0x28)
        goto fail;

    if (bi.bmiHeader.biClrUsed != 0) {
        ncolors = (int)bi.bmiHeader.biClrUsed;
    } else {
        switch (bi.bmiHeader.biBitCount) {
        case 1: ncolors = 2; break;
        case 4: ncolors = 16; break;
        case 8: ncolors = 256; break;
        default: ncolors = 0; break;
        }
    }
    lpbi->biClrUsed = ncolors;

    if ((DWORD)(unsigned)w->width != (DWORD)lpbi->biWidth)
        goto fail;
    if ((DWORD)(unsigned)w->height != (DWORD)bi.bmiHeader.biHeight)
        goto fail;
    if (bi.bmiHeader.biBitCount != 8)
        goto fail;
    if (bi.bmiHeader.biCompression == BI_RLE4)
        goto fail;
    if (bi.bmiHeader.biSizeImage == 0) {
        lpbi->biSizeImage = (lpbi->biWidth * lpbi->biBitCount + 31) / 32 * 4;
        lpbi->biSizeImage = lpbi->biSizeImage * lpbi->biHeight;
    }
    if (bi.bmiHeader.biCompression == BI_RGB && w->page_size != bi.bmiHeader.biSizeImage)
        goto fail;

    if (_lread(f, info->bmiColors, ncolors * sizeof(RGBQUAD)) != ncolors * sizeof(RGBQUAD))
        goto fail;

    if (bi.bmiHeader.biCompression == BI_RGB) {
        left = w->page_size;
        p = bits;
        while (left > 0x8000) {
            if (_lread(f, p, 0x8000) != 0x8000) {
                ok = FALSE;
                goto read_done;
            }
            p += 0x8000;
            left -= 0x8000;
        }
        ok = _lread(f, p, (UINT)left) != (UINT)left ? FALSE : TRUE;
    read_done:
        if (!ok)
            goto fail;
    } else if (bi.bmiHeader.biCompression == BI_RLE8) {
        if (!WAP_LoadPageRLE(w, f, &bi.bmiHeader, page))
            goto fail;
    } else {
        goto fail;
    }

    for (i = 0; i < 0x100; i += 2) {
        ((WORD FAR *)info->bmiColors)[i] = i;
        ((WORD FAR *)info->bmiColors)[i + 1] = i + 1;
    }
    _lclose(f);
    return TRUE;

fail:
    if (f != HFILE_ERROR)
        _lclose(f);
    return FALSE;
}

/* differs: the code is close but the frame is 0x20 (0x1c in the original: its stack slots are
 * packed differently), effect 2 uses si for b (the original keeps w in si), effects 3, 5 and 6
 * load width and height in another order, and in 5/6 ch and cw are stored after the pushes */
/* 1:0a48 */
BOOL WAP_WipePage(WAP FAR *w, int page, int effect)
{
    BYTE FAR *bits;
    LPBITMAPINFO info;
    int a, b, n, i, width, height, l, r, t, bm, cw, ch;

#define ROW(y) SetDIBitsToDevice(w->hdc, w->view.left, w->view.top + (y), width, 1, 0, \
                                 w->height - (y) - 1, 0, w->height, bits, info, DIB_PAL_COLORS)
#define COL(x) SetDIBitsToDevice(w->hdc, w->view.left + (x), w->view.top, 1, height, (x), \
                                 w->height - height, 0, w->height, bits, info, DIB_PAL_COLORS)
#define VSEG(x, t, b) SetDIBitsToDevice(w->hdc, w->view.left + (x), w->view.top + (t), 1, ch, (x), \
                                        w->height - (b) - 1, 0, w->height, bits, info, DIB_PAL_COLORS)
#define HSEG(y, l) SetDIBitsToDevice(w->hdc, w->view.left + (l), w->view.top + (y), cw, 1, (l), \
                                     w->height - (y) - 1, 0, w->height, bits, info, DIB_PAL_COLORS)

    if (page == 1 || page == 2) {
        if (effect == 0)
            return WAP_ShowPage(w, page);
        if (page == 2) {
            bits = w->page2;
            info = (LPBITMAPINFO)&w->page2_info;
        } else if (page == 1) {
            bits = w->page1;
            info = (LPBITMAPINFO)&w->page1_info;
        } else
            return TRUE;

        if (effect == 99)
            effect = rand() % 6 + 1;

        if (effect == 1) {
            width = w->width;
            height = w->height;
            n = (unsigned)height >> 1;
            a = n - 1;
            b = n + 1;
            ROW(n);
            for (i = 0; i < n; i++) {
                if (a >= 0)
                    ROW(a);
                if (height > b)
                    ROW(b);
                if (a > 0)
                    a--;
                if (height > b)
                    b++;
            }
        } else if (effect == 2) {
            width = w->width;
            height = w->height;
            b = height - 1;
            a = 0;
            for (i = 0; i < height / 2; i++) {
                if (height > a)
                    ROW(a);
                if (b >= 0)
                    ROW(b);
                if (height > a)
                    a++;
                if (b > 0)
                    b--;
            }
        } else if (effect == 3) {
            width = w->width;
            height = w->height;
            b = width - 1;
            a = 0;
            for (i = 0; i < width / 2; i++) {
                if (width > a)
                    COL(a);
                if (b >= 0)
                    COL(b);
                if (width > a)
                    a++;
                if (b > 0)
                    b--;
            }
        } else if (effect == 4) {
            width = w->width;
            height = w->height;
            n = width / 2;
            a = n - 1;
            b = n + 1;
            COL(n);
            for (i = 0; i < n; i++) {
                if (a >= 0)
                    COL(a);
                if (width > b)
                    COL(b);
                if (a > 0)
                    a--;
                if (width - 1 > a)
                    b++;
            }
        } else if (effect == 5) {
            width = w->width;
            height = w->height;
            l = r = width / 2;
            t = bm = height / 2;
            for (i = 0; i <= max(width, height); i++) {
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
            }
        } else if (effect == 6) {
            width = w->width;
            height = w->height;
            r = width - 1;
            bm = height - 1;
            l = 0;
            t = 0;
            for (i = 0; i <= max(width, height); i++) {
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
            }
        } else
            return WAP_ShowPage(w, page);
    }
    return TRUE;

#undef ROW
#undef COL
#undef VSEG
#undef HSEG
}

/* 1:11a6 */
BOOL WAP_SetWipe(WAP FAR *w, int effect)
{
    if (w == NULL)
        return FALSE;
    w->wipe = effect;
    return TRUE;
}

/* matches but for the padding byte after it: 90 (nop) here, 00 in MICRO1.EXE */
/* 1:11c8 */
BOOL WAP_InitPats(WAP FAR *w, unsigned arg)
{
    HGLOBAL mem;

    if (w != NULL) {
        w->f4bb0 = arg;
        mem = GlobalAlloc(GMEM_FIXED, 0xA000);
        if (mem != NULL) {
            w->pats = (WAPPAT FAR *)GlobalLock(mem);
            if (w->pats != NULL) {
                w->pats_mem = mem;
                return TRUE;
            }
        }
    }
    return FALSE;
}

/* 1:1226 */
WAPPAT FAR *WAP_AddPat(WAP FAR *w, unsigned x, unsigned y, int image, int frame)
{
    unsigned n;

    if (w->pat_count >= 0x400)
        return NULL;
    n = w->pat_count++;
    w->pats[n].index = n;
    w->pats[n].x = x;
    w->pats[n].y = y;
    w->pats[n].image = image;
    w->pats[n].frame = frame;
    w->pats[n].flags = 0;
    w->pats[n].draw_flags = 0;
    w->pats[n].drawn_left = -1;
    w->pats[n].clip_left = -1;
    return &w->pats[n];
}

/* 1:12b4 */
unsigned WAP_DrawPats(WAP FAR *w)
{
    unsigned i;
    unsigned drawn;

    i = 0;
    drawn = 0;
    if (w->pat_count != 0) {
        do {
            if (w->pats[i].index != -1) {
                if (w->pats[i].draw_flags & 1)
                    drawn += WAP_DrawPatNoClip(w, &w->pats[i]);
                else
                    drawn += WAP_DrawPat(w, &w->pats[i]);
            }
            i++;
        } while (w->pat_count > i);
    }
    return drawn;
}

/* differs: a first draft from the port (huge pointers); not worked on */
/* 1:1336 */
BOOL WAP_DrawPatNoClip(WAP FAR *w, WAPPAT FAR *pat)
{
    int imgi, fr, iw, ih, x0, y0, y, ytop;
    WAPIMAGE FAR *img;
    BYTE _huge *src;
    BYTE _huge *dst;
    BYTE c1, c2;
    DWORD FAR *rowp;
    DWORD ofs;
    long ry;
    DWORD k;
    unsigned n;

    if (pat->index == -1 || pat->image == 0 || pat->frame == 0)
        return FALSE;
    imgi = pat->image - 1;
    fr = pat->frame - 1;
    img = &w->images[imgi];
    iw = img->width;
    ih = img->height;
    x0 = pat->x - (int)((unsigned)iw >> 1) + 1;
    y0 = pat->y - (int)((unsigned)ih >> 1) + 1;
    if (x0 < 0 || y0 < 0)
        return FALSE;
    if ((unsigned)w->width < (unsigned)(iw + x0))
        return FALSE;
    if ((unsigned)w->height < (unsigned)(ih + y0))
        return FALSE;

    src = (BYTE _huge *)img->data + img->frame_offset[fr];
    y = ih + y0 - 1;
    ytop = y0;
    pat->drawn_left = x0;
    pat->drawn_top = y0;
    pat->drawn_right = x0 + iw - 1;
    pat->drawn_bottom = y;
    pat->drawn_width = pat->drawn_right - pat->drawn_left + 1;
    pat->drawn_height = pat->drawn_bottom - pat->drawn_top + 1;
    pat->drawn_offset = (long)(w->row_offset[y0] + (long)pat->drawn_left);
    pat->dib_y = w->height - pat->drawn_height - y0;
    dst = (BYTE _huge *)w->page1 + w->row_offset[y] + (long)x0;

    if (y >= y0) {
        rowp = &w->row_offset[y];
        do {
            c1 = *src++;
            c2 = *src++;
            if (c1 != 0) {
                for (n = c1; n != 0; n--)
                    *dst++ = c2;
            } else if (c2 == 2) {
                dst += *src++;
                src++;
            } else if (c2 == 0) {
                y--;
                rowp--;
                dst = (BYTE _huge *)w->page1 + *rowp + (long)x0;
            } else if (c2 == 1) {
                break;
            } else {
                for (n = c2; n != 0; n--)
                    *dst++ = *src++;
                if (c2 & 1)
                    src++;
            }
        } while (y >= ytop);
    }

    if (pat->flags & 1)
        return TRUE;

    ofs = (DWORD)pat->drawn_offset;
    ry = pat->drawn_top;
    if ((DWORD)ry > (DWORD)(long)pat->drawn_bottom)
        return TRUE;
    do {
        DWORD _huge *s = (DWORD _huge *)((BYTE _huge *)w->page1 + ofs);
        DWORD _huge *d = (DWORD _huge *)((BYTE _huge *)w->page2 + ofs);
        k = 0;
        do {
            *d++ = *s++;
            k++;
        } while ((DWORD)((unsigned)pat->drawn_width >> 2) >= k);
        ofs -= (unsigned)w->stride;
        ry++;
    } while ((DWORD)(long)pat->drawn_bottom >= (DWORD)ry);
    return TRUE;
}

/* 2:a220 */
BOOL WAP_MergeRects(const int FAR *a, unsigned ka, const int FAR *b, unsigned kb, int dx,
                    int dy, int FAR *out)
{
    int d;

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

/* differs: a first draft from the port; the start (to the read) matches */
/* 2:a30c */
BOOL WAP_LoadPageRLE(WAP FAR *w, HFILE f, const BITMAPINFOHEADER FAR *bih, int page)
{
    HGLOBAL mem;
    BYTE _huge *buf;
    BYTE _huge *src;
    BYTE _huge *dst;
    BYTE _huge *p;
    DWORD size, left;
    DWORD FAR *rowp;
    int y;
    BYTE c1, c2;
    unsigned n;
    BOOL ok;

    if (f == HFILE_ERROR || bih == NULL)
        goto fail;
    if (page != 1 && page != 2)
        goto fail;
    if (bih->biSizeImage == 0)
        goto fail;
    size = bih->biSizeImage;
    mem = GlobalAlloc(GMEM_FIXED, size);
    if (mem == NULL)
        goto fail;
    buf = (BYTE _huge *)GlobalLock(mem);
    if (buf == NULL) {
        GlobalFree(mem);
        goto fail;
    }

    left = size;
    p = buf;
    while (left > 0x8000) {
        if (_lread(f, p, 0x8000) != 0x8000) {
            ok = FALSE;
            goto read_done;
        }
        p += 0x8000;
        left -= 0x8000;
    }
    ok = _lread(f, p, (UINT)left) != (UINT)left ? FALSE : TRUE;
read_done:
    if (!ok) {
        GlobalUnlock(mem);
        GlobalFree(mem);
        goto fail;
    }

    y = w->height - 1;
    dst = (BYTE _huge *)(page == 1 ? w->page1 : w->page2) + w->row_offset[y];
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
                dst += *src++;
                src++;
            } else if (c2 == 0) {
                rowp--;
                y--;
                dst = (BYTE _huge *)(page == 1 ? w->page1 : w->page2) + *rowp;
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
fail:
    return FALSE;
}

/* differs: only in which zero register (ax or cx) some of the stores use: the original makes
 * ecx 0 before view.left and stores view.left, view.top and f37a0 from cx */
/* 2:a602 */
WAP FAR *WAP_Init(HWND hwnd, int arg)
{
    HGLOBAL mem;
    WAP FAR *w;
    HDC dc;

    if (hwnd == NULL)
        goto fail;
    mem = GlobalAlloc(GMEM_FIXED, sizeof(WAP));
    if (mem == NULL)
        goto fail;
    w = (WAP FAR *)GlobalLock(mem);
    if (w == NULL) {
        GlobalFree(mem);
        goto fail;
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
    w->view.left = (int)0;
    w->view.right = 0;
    w->view.top = (int)0;
    w->view.bottom = 0;
    w->width = 0;
    w->height = 0;
    w->f2622 = 0;
    w->hdc = NULL;
    w->page1 = NULL;
    w->page2 = NULL;
    w->f37a0 = (int)0;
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
fail:
    return NULL;
}

/* matches but for the padding byte after it: 90 (nop) here, 00 in MICRO1.EXE */
/* 2:a77a */
void WAP_Done(WAP FAR *w)
{
    int i;

    if (w != NULL) {
        for (i = 0; i < 0x100; i++) {
            if (w->images[i].frame_offset_mem != NULL) {
                GlobalUnlock(w->images[i].frame_offset_mem);
                if (GlobalFree(w->images[i].frame_offset_mem) != NULL)
                    w->images[i].frame_offset_mem = NULL;
            }
            if (w->images[i].frame_size_mem != NULL) {
                GlobalUnlock(w->images[i].frame_size_mem);
                if (GlobalFree(w->images[i].frame_size_mem) != NULL)
                    w->images[i].frame_size_mem = NULL;
            }
            if (w->images[i].data_mem != NULL) {
                GlobalUnlock(w->images[i].data_mem);
                if (GlobalFree(w->images[i].data_mem) != NULL)
                    w->images[i].data_mem = NULL;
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
        for (i = 0; i < 0x100; i++) {
            if (w->rooms[i].tile_map_mem != NULL) {
                GlobalUnlock(w->rooms[i].tile_map_mem);
                if (GlobalFree(w->rooms[i].tile_map_mem) != NULL)
                    w->rooms[i].tile_map_mem = NULL;
            }
            if (w->rooms[i].objects_mem != NULL) {
                GlobalUnlock(w->rooms[i].objects_mem);
                if (GlobalFree(w->rooms[i].objects_mem) != NULL)
                    w->rooms[i].objects_mem = NULL;
            }
        }
    }
    if (w != NULL) {
        if (w->sprites_mem != NULL) {
            GlobalUnlock(w->sprites_mem);
            GlobalFree(w->sprites_mem);
        }
    }
    GlobalUnlock(w->self_mem);
    GlobalFree(w->self_mem);
}

/* WAP_CopyPage (1:03f0) is last here, out of order: the original compiled it without optimisation
 * (huge pointers, __AHINCR, mov ax, 0, so #pragma optimize). It is 529 bytes and nothing pads it
 * here, so in its place it would put the next function at an odd offset (the original pads with a
 * 00 byte) and shift ShowFrame's jump table alignment. */
#pragma optimize("", off)
/* 1:03f0 */
BOOL WAP_CopyPage(WAP FAR *w, unsigned from, unsigned to)
{
    BYTE FAR *src;
    BYTE FAR *dst;
    BITMAPINFO FAR *srcinfo;
    BITMAPINFO FAR *dstinfo;
    DWORD i;
    DWORD _huge *s;
    DWORD _huge *d;

    if (from == 0)
        goto fail;
    if (from > 2)
        goto fail;
    if (to > 2)
        goto fail;
    if (to == from)
        goto ok;
    if (to == 0)
        return WAP_ShowPage(w, from);
    if (from == 2 && to == 1) {
        src = w->page2;
        dst = w->page1;
        srcinfo = (BITMAPINFO FAR *)&w->page2_info;
        dstinfo = (BITMAPINFO FAR *)&w->page1_info;
        s = (DWORD _huge *)w->page2;
        d = (DWORD _huge *)w->page1;
    } else if (from == 1 && to == 2) {
        src = w->page1;
        dst = w->page2;
        srcinfo = (BITMAPINFO FAR *)&w->page1_info;
        dstinfo = (BITMAPINFO FAR *)&w->page2_info;
        s = (DWORD _huge *)w->page1;
        d = (DWORD _huge *)w->page2;
    } else
        goto fail;
    for (i = 0; i < w->page_size >> 2; i++)
        *d++ = *s++;
    for (i = 0; i < 0x100; i++)
        dstinfo->bmiColors[i] = srcinfo->bmiColors[i];
ok:
    return TRUE;
fail:
    return FALSE;
}
#pragma optimize("", on)
