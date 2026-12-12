/* B_drawpat.c: drawing the pats (matching build). See src/wap/B_drawpat.c. */
#include "mm16.h"

/* differs: written from the asm, block for block (one blitter per flip, the clipping written
 * out in each, as the original). The code of each block is close to the original; what differs:
 * - the original keeps &w->images[imgi] (less the 0x104 offset) in a far temp at [bp-0x32] and
 *   reuses it in every block; here it is recomputed (imul) each time, and w/spr get si/di, which
 *   shifts register and stack allocation for the whole function
 * - the order the compiler lays the blocks out in (the original puts the rest of the vflip
 *   skip loop after the both block's head; here the noflip skip loop body is moved instead), and
 *   the outside-the-clip block, inline after the first test in the original, goes to the end
 * - the overflow path's "if (flags & 4) goto both; goto vflip;" is cross-jumped onto the vflip
 *   test in the original (jb 18af); here it stays a block of its own */
/* 1:179a */
BOOL WAP_DrawPat(WAP FAR *w, WAPPAT FAR *spr)
{
    int imgi;
    unsigned frame;
    int width, height, left, top, right, bottom;
    unsigned flags;
    BYTE _huge *src;
    BYTE _huge *page;
    int row, last, xs;
    BYTE a, b, whole;
    int done;
    long x, clipl, clipr;
    DWORD i;
    DWORD off, r, k;
    DWORD _huge *s;
    DWORD _huge *d;

    if (spr->index == -1 || spr->image == 0 || spr->frame == 0)
        return 0;
    imgi = spr->image - 1;
    frame = spr->frame - 1;
    width = w->images[imgi].width;
    height = w->images[imgi].height;
    left = spr->x - (int)((unsigned)width >> 1) + 1;
    top = spr->y - (int)((unsigned)height >> 1) + 1;
    if (spr->clip_left == -1) {
        spr->clip_left = 0;
        spr->clip_top = 0;
        spr->clip_right = w->width - 1;
        spr->clip_bottom = w->height - 1;
    }
    if (spr->clip_right < left) {
outside:
        spr->drawn_left = -1;
        return 1;
    }
    if (spr->clip_bottom < top)
        goto outside;
    right = width + left - 1;
    if (right < spr->clip_left)
        goto outside;
    bottom = height + top - 1;
    if (bottom < spr->clip_top)
        goto outside;
    flags = spr->draw_flags;
    if (w->images[imgi].frame_count > frame) {
        if (flags & 8)
            goto both;
        if (flags & 2) {
            if (flags & 4)
                goto both;
vflip:
            src = w->images[imgi].data + w->images[imgi].frame_offset[frame];
            last = bottom;
            row = top;
            if (last > spr->clip_bottom)
                last = spr->clip_bottom;
            while (spr->clip_top > row) {
                row++;
                done = 0;
                do {
                    a = *src++;
                    b = *src++;
                    if (a == 0) {
                        if (b == 2)
                            src += 2;
                        else if (b == 1)
                            return 1;
                        else if (b == 0)
                            done = 1;
                        else {
                            src += b;
                            if (b & 1)
                                src++;
                        }
                    }
                } while (!done);
            }
            spr->drawn_left = spr->clip_left < left ? left : spr->clip_left;
            spr->drawn_top = row;
            spr->drawn_right = spr->clip_right > right ? right : spr->clip_right;
            spr->drawn_bottom = spr->clip_bottom > bottom ? bottom : spr->clip_bottom;
            spr->drawn_width = spr->drawn_right - spr->drawn_left + 1;
            spr->drawn_height = spr->drawn_bottom - spr->drawn_top + 1;
            spr->drawn_offset = w->row_offset[row] + spr->drawn_left;
            spr->dib_y = w->height - spr->drawn_height - row;
            clipl = w->row_offset[row] + spr->clip_left;
            clipr = w->row_offset[row] + spr->clip_right;
            x = w->row_offset[row] + left;
            page = w->page1;
vrow:
            while (row <= last) {
                a = *src++;
                b = *src++;
                while (x < clipl) {
                    if (a == 0) {
                        if (b == 0) {
                            row++;
                            clipl = w->row_offset[row] + spr->clip_left;
                            clipr = w->row_offset[row] + spr->clip_right;
                            x = w->row_offset[row] + left;
                            goto vrow;
                        } else if (b == 1) {
                            goto vdone;
                        } else if (b == 2) {
                            x += *src++;
                            src++;
                            a = *src++;
                            b = *src++;
                        } else if (x + (int)b < clipl) {
                            src += (int)b;
                            if (b & 1)
                                src++;
                            x += (int)b;
                            a = *src++;
                            b = *src++;
                        } else {
                            whole = b;
                            src += clipl - x;
                            b += (BYTE)(x - clipl);
                            x = clipl;
                            if ((int)b + clipl > clipr + 1) {
                                a = (BYTE)(clipr - x + 1);
                                for (i = 0; i < a; i++)
                                    page[x++] = *src++;
                                src += whole - a;
                            } else {
                                for (i = 0; i < (int)b; i++)
                                    page[x++] = *src++;
                            }
                            if (whole & 1)
                                src++;
                            a = *src++;
                            b = *src++;
                        }
                    } else {
                        if (x + a <= clipl) {
                            x += a;
                            a = *src++;
                            b = *src++;
                        } else {
                            a += (BYTE)(x - clipl);
                            x = clipl;
                        }
                    }
                }
                if (x > clipr) {
                    done = 0;
                    do {
                        if (a == 0) {
                            if (b == 2)
                                src += 2;
                            else if (b == 1)
                                goto vdone;
                            else if (b == 0)
                                done = 1;
                            else {
                                src += b;
                                if (b & 1)
                                    src++;
                            }
                        }
                        if (!done) {
                            a = *src++;
                            b = *src++;
                        }
                    } while (!done);
                    row++;
                    clipl = w->row_offset[row] + spr->clip_left;
                    clipr = w->row_offset[row] + spr->clip_right;
                    x = w->row_offset[row] + left;
                    goto vrow;
                }
                if (a == 0) {
                    if (b == 2) {
                        x += *src++;
                        src++;
                    } else if (b == 0) {
                        row++;
                        clipl = w->row_offset[row] + spr->clip_left;
                        clipr = w->row_offset[row] + spr->clip_right;
                        x = w->row_offset[row] + left;
                        goto vrow;
                    } else if (b == 1) {
                        goto vdone;
                    } else {
                        if ((int)b + x > clipr) {
                            a = (BYTE)(clipr - x + 1);
                            for (i = 0; i < a; i++)
                                page[x++] = *src++;
                            src += (int)b - a;
                        } else {
                            for (i = 0; i < (int)b; i++)
                                page[x++] = *src++;
                        }
                        if (b & 1)
                            src++;
                    }
                } else {
                    if (x + a > clipr) {
                        a = (BYTE)(clipr - x + 1);
                        for (i = 0; i < a; i++)
                            page[x++] = b;
                    } else {
                        for (i = 0; i < a; i++)
                            page[x++] = b;
                    }
                }
            }
vdone:
            if (spr->flags & 1)
                return 1;
            goto copy;

        }
        if (flags & 4)
            goto hflip;
        src = w->images[imgi].data + w->images[imgi].frame_offset[frame];
        row = bottom;
        last = top;
        if (spr->clip_top > last)
            last = spr->clip_top;
        while (spr->clip_bottom < row) {
            row--;
            done = 0;
            do {
                a = *src++;
                b = *src++;
                if (a == 0) {
                    if (b == 2)
                        src += 2;
                    else if (b == 1)
                        return 1;
                    else if (b == 0)
                        done = 1;
                    else {
                        src += b;
                        if (b & 1)
                            src++;
                    }
                }
            } while (!done);
        }
        spr->drawn_left = spr->clip_left < left ? left : spr->clip_left;
        spr->drawn_top = last;
        spr->drawn_right = spr->clip_right > right ? right : spr->clip_right;
        spr->drawn_bottom = spr->clip_bottom > bottom ? bottom : spr->clip_bottom;
        spr->drawn_width = spr->drawn_right - spr->drawn_left + 1;
        spr->drawn_height = spr->drawn_bottom - spr->drawn_top + 1;
        spr->drawn_offset = w->row_offset[last] + spr->drawn_left;
        spr->dib_y = w->height - spr->drawn_height - last;
        clipl = w->row_offset[row] + spr->clip_left;
        clipr = w->row_offset[row] + spr->clip_right;
        x = w->row_offset[row] + left;
        page = w->page1;
nrow:
        while (row >= last) {
            a = *src++;
            b = *src++;
            while (x < clipl) {
                if (a == 0) {
                    if (b == 0) {
                        row--;
                        clipl = w->row_offset[row] + spr->clip_left;
                        clipr = w->row_offset[row] + spr->clip_right;
                        x = w->row_offset[row] + left;
                        goto nrow;
                    } else if (b == 1) {
                        goto ndone;
                    } else if (b == 2) {
                        x += *src++;
                        src++;
                        a = *src++;
                        b = *src++;
                    } else if (x + (int)b < clipl) {
                        src += (int)b;
                        if (b & 1)
                            src++;
                        x += (int)b;
                        a = *src++;
                        b = *src++;
                    } else {
                        whole = b;
                        src += clipl - x;
                        b += (BYTE)(x - clipl);
                        x = clipl;
                        if ((int)b + clipl > clipr + 1) {
                            a = (BYTE)(clipr - x + 1);
                            for (i = 0; i < a; i++)
                                page[x++] = *src++;
                            src += whole - a;
                        } else {
                            for (i = 0; i < (int)b; i++)
                                page[x++] = *src++;
                        }
                        if (whole & 1)
                            src++;
                        a = *src++;
                        b = *src++;
                    }
                } else {
                    if (x + a <= clipl) {
                        x += a;
                        a = *src++;
                        b = *src++;
                    } else {
                        a += (BYTE)(x - clipl);
                        x = clipl;
                    }
                }
            }
            if (x > clipr) {
                done = 0;
                do {
                    if (a == 0) {
                        if (b == 2)
                            src += 2;
                        else if (b == 1)
                            goto ndone;
                        else if (b == 0)
                            done = 1;
                        else {
                            src += b;
                            if (b & 1)
                                src++;
                        }
                    }
                    if (!done) {
                        a = *src++;
                        b = *src++;
                    }
                } while (!done);
                row--;
                clipl = w->row_offset[row] + spr->clip_left;
                clipr = w->row_offset[row] + spr->clip_right;
                x = w->row_offset[row] + left;
                goto nrow;
            }
            if (a == 0) {
                if (b == 2) {
                    x += *src++;
                    src++;
                } else if (b == 0) {
                    row--;
                    clipl = w->row_offset[row] + spr->clip_left;
                    clipr = w->row_offset[row] + spr->clip_right;
                    x = w->row_offset[row] + left;
                    goto nrow;
                } else if (b == 1) {
                    goto ndone;
                } else {
                    if ((int)b + x > clipr) {
                        a = (BYTE)(clipr - x + 1);
                        for (i = 0; i < a; i++)
                            page[x++] = *src++;
                        src += (int)b - a;
                    } else {
                        for (i = 0; i < (int)b; i++)
                            page[x++] = *src++;
                    }
                    if (b & 1)
                        src++;
                }
            } else {
                if (x + a > clipr) {
                    a = (BYTE)(clipr - x + 1);
                    for (i = 0; i < a; i++)
                        page[x++] = b;
                } else {
                    for (i = 0; i < a; i++)
                        page[x++] = b;
                }
            }
        }
ndone:
        if (spr->flags & 1)
            return 1;
        goto copy;

    } else {
        frame -= w->images[imgi].frame_count;
        if (frame < w->images[imgi].frame_count)
            goto hflip;
        frame -= w->images[imgi].frame_count;
        if (frame < w->images[imgi].frame_count) {
            if (flags & 4)
                goto both;
            goto vflip;
        }
        frame -= w->images[imgi].frame_count;
        if (frame >= w->images[imgi].frame_count)
            return 0;
both:
        src = w->images[imgi].data + w->images[imgi].frame_offset[frame];
        last = bottom;
        row = top;
        if (last > spr->clip_bottom)
            last = spr->clip_bottom;
        while (spr->clip_top > row) {
            row++;
            done = 0;
            do {
                a = *src++;
                b = *src++;
                if (a == 0) {
                    if (b == 2)
                        src += 2;
                    else if (b == 1)
                        return 1;
                    else if (b == 0)
                        done = 1;
                    else {
                        src += b;
                        if (b & 1)
                            src++;
                    }
                }
            } while (!done);
        }
        spr->drawn_left = spr->clip_left < left ? left : spr->clip_left;
        spr->drawn_top = row;
        spr->drawn_right = spr->clip_right > right ? right : spr->clip_right;
        spr->drawn_bottom = spr->clip_bottom > bottom ? bottom : spr->clip_bottom;
        spr->drawn_width = spr->drawn_right - spr->drawn_left + 1;
        spr->drawn_height = spr->drawn_bottom - spr->drawn_top + 1;
        spr->drawn_offset = w->row_offset[row] + spr->drawn_left;
        spr->dib_y = w->height - spr->drawn_height - row;
        xs = right;
        clipl = w->row_offset[row] + spr->clip_left;
        clipr = w->row_offset[row] + spr->clip_right;
        x = w->row_offset[row] + xs;
        page = w->page1;
brow:
        while (row <= last) {
            a = *src++;
            b = *src++;
            while (clipr < x) {
                if (a == 0) {
                    if (b == 0) {
                        row++;
                        clipl = w->row_offset[row] + spr->clip_left;
                        clipr = w->row_offset[row] + spr->clip_right;
                        x = w->row_offset[row] + right;
                        goto brow;
                    } else if (b == 1) {
                        goto bdone;
                    } else if (b == 2) {
                        x -= *src++;
                        src++;
                        a = *src++;
                        b = *src++;
                    } else if (x - (int)b > clipr) {
                        src += (int)b;
                        if (b & 1)
                            src++;
                        x -= (int)b;
                        a = *src++;
                        b = *src++;
                    } else {
                        whole = b;
                        src += x - clipr;
                        b += (BYTE)(clipr - x);
                        x = clipr;
                        if (clipr - (int)b < clipl - 1) {
                            a = (BYTE)(x - clipl + 1);
                            for (i = 0; i < a; i++)
                                page[x--] = *src++;
                            src += whole - a;
                        } else {
                            for (i = 0; i < (int)b; i++)
                                page[x--] = *src++;
                        }
                        if (whole & 1)
                            src++;
                        a = *src++;
                        b = *src++;
                    }
                } else {
                    if (x - a >= clipr) {
                        x -= a;
                        a = *src++;
                        b = *src++;
                    } else {
                        a += (BYTE)(clipr - x);
                        x = clipr;
                    }
                }
            }
            if (clipl > x) {
                done = 0;
                do {
                    if (a == 0) {
                        if (b == 2)
                            src += 2;
                        else if (b == 1)
                            goto bdone;
                        else if (b == 0)
                            done = 1;
                        else {
                            src += b;
                            if (b & 1)
                                src++;
                        }
                    }
                    if (!done) {
                        a = *src++;
                        b = *src++;
                    }
                } while (!done);
                row++;
                clipl = w->row_offset[row] + spr->clip_left;
                clipr = w->row_offset[row] + spr->clip_right;
                x = w->row_offset[row] + right;
                goto brow;
            }
            if (a == 0) {
                if (b == 2) {
                    x -= *src++;
                    src++;
                } else if (b == 0) {
                    row++;
                    clipl = w->row_offset[row] + spr->clip_left;
                    clipr = w->row_offset[row] + spr->clip_right;
                    x = w->row_offset[row] + right;
                    goto brow;
                } else if (b == 1) {
                    goto bdone;
                } else {
                    if (x - (int)b < clipl) {
                        a = (BYTE)(x - clipl + 1);
                        for (i = 0; i < a; i++)
                            page[x--] = *src++;
                        src += (int)b - a;
                    } else {
                        for (i = 0; i < (int)b; i++)
                            page[x--] = *src++;
                    }
                    if (b & 1)
                        src++;
                }
            } else {
                if (x - a < clipl) {
                    a = (BYTE)(x - clipl + 1);
                    for (i = 0; i < a; i++)
                        page[x--] = b;
                } else {
                    for (i = 0; i < a; i++)
                        page[x--] = b;
                }
            }
        }
bdone:
        if (spr->flags & 1)
            return 1;
        goto copy;

    }
hflip:
    src = w->images[imgi].data + w->images[imgi].frame_offset[frame];
    row = bottom;
    last = top;
    if (spr->clip_top > last)
        last = spr->clip_top;
    while (spr->clip_bottom < row) {
        row--;
        done = 0;
        do {
            a = *src++;
            b = *src++;
            if (a == 0) {
                if (b == 2)
                    src += 2;
                else if (b == 1)
                    return 1;
                else if (b == 0)
                    done = 1;
                else {
                    src += b;
                    if (b & 1)
                        src++;
                }
            }
        } while (!done);
    }
    spr->drawn_left = spr->clip_left < left ? left : spr->clip_left;
    spr->drawn_top = last;
    spr->drawn_right = spr->clip_right > right ? right : spr->clip_right;
    spr->drawn_bottom = spr->clip_bottom > bottom ? bottom : spr->clip_bottom;
    spr->drawn_width = spr->drawn_right - spr->drawn_left + 1;
    spr->drawn_height = spr->drawn_bottom - spr->drawn_top + 1;
    spr->drawn_offset = w->row_offset[last] + spr->drawn_left;
    spr->dib_y = w->height - spr->drawn_height - last;
    xs = right;
    clipl = w->row_offset[row] + spr->clip_left;
    clipr = w->row_offset[row] + spr->clip_right;
    x = w->row_offset[row] + xs;
    page = w->page1;
hrow:
    while (row >= last) {
        a = *src++;
        b = *src++;
        while (clipr < x) {
            if (a == 0) {
                if (b == 0) {
                    row--;
                    clipl = w->row_offset[row] + spr->clip_left;
                    clipr = w->row_offset[row] + spr->clip_right;
                    x = w->row_offset[row] + right;
                    goto hrow;
                } else if (b == 1) {
                    goto hdone;
                } else if (b == 2) {
                    x -= *src++;
                    src++;
                    a = *src++;
                    b = *src++;
                } else if (x - (int)b > clipr) {
                    src += (int)b;
                    if (b & 1)
                        src++;
                    x -= (int)b;
                    a = *src++;
                    b = *src++;
                } else {
                    whole = b;
                    src += x - clipr;
                    b += (BYTE)(clipr - x);
                    x = clipr;
                    if (clipr - (int)b < clipl - 1) {
                        a = (BYTE)(x - clipl + 1);
                        for (i = 0; i < a; i++)
                            page[x--] = *src++;
                        src += whole - a;
                    } else {
                        for (i = 0; i < (int)b; i++)
                            page[x--] = *src++;
                    }
                    if (whole & 1)
                        src++;
                    a = *src++;
                    b = *src++;
                }
            } else {
                if (x - a >= clipr) {
                    x -= a;
                    a = *src++;
                    b = *src++;
                } else {
                    a += (BYTE)(clipr - x);
                    x = clipr;
                }
            }
        }
        if (clipl > x) {
            done = 0;
            do {
                if (a == 0) {
                    if (b == 2)
                        src += 2;
                    else if (b == 1)
                        goto hdone;
                    else if (b == 0)
                        done = 1;
                    else {
                        src += b;
                        if (b & 1)
                            src++;
                    }
                }
                if (!done) {
                    a = *src++;
                    b = *src++;
                }
            } while (!done);
            row--;
            clipl = w->row_offset[row] + spr->clip_left;
            clipr = w->row_offset[row] + spr->clip_right;
            x = w->row_offset[row] + right;
            goto hrow;
        }
        if (a == 0) {
            if (b == 2) {
                x -= *src++;
                src++;
            } else if (b == 0) {
                row--;
                clipl = w->row_offset[row] + spr->clip_left;
                clipr = w->row_offset[row] + spr->clip_right;
                x = w->row_offset[row] + right;
                goto hrow;
            } else if (b == 1) {
                goto hdone;
            } else {
                if (x - (int)b < clipl) {
                    a = (BYTE)(x - clipl + 1);
                    for (i = 0; i < a; i++)
                        page[x--] = *src++;
                    src += (int)b - a;
                } else {
                    for (i = 0; i < (int)b; i++)
                        page[x--] = *src++;
                }
                if (b & 1)
                    src++;
            }
        } else {
            if (x - a < clipl) {
                a = (BYTE)(x - clipl + 1);
                for (i = 0; i < a; i++)
                    page[x--] = b;
            } else {
                for (i = 0; i < a; i++)
                    page[x--] = b;
            }
        }
    }
hdone:
    if (spr->flags & 1)
        return 1;
    goto copy;

copy:
    s = (DWORD _huge *)(w->page1 + (off = spr->drawn_offset));
    d = (DWORD _huge *)(w->page2 + off);
    for (r = spr->drawn_top; r <= (DWORD)(long)spr->drawn_bottom; r++) {
        for (k = 0; (DWORD)((unsigned)spr->drawn_width >> 2) >= k; k++)
            *d++ = *s++;
        s = (DWORD _huge *)(w->page1 + (off -= w->stride));
        d = (DWORD _huge *)(w->page2 + off);
    }
    return 1;
}

/* 1:3c74 */
int WAP_ShowPats(WAP FAR *w)
{
    WAPPAT FAR *d = w->pats;
    unsigned i;
    unsigned sent;

    sent = 0;   /* this order (and both unsigned) gives xor eax,eax / mov [bp-4],eax */
    i = 0;
    if (w->pat_count != 0) {
        do {
            if (d->index != -1 && d->drawn_left != -1) {
                SetDIBitsToDevice(w->hdc, d->drawn_left + w->view.left, d->drawn_top + w->view.top,
                                  d->drawn_width, d->drawn_height, d->drawn_left, d->dib_y, 0,
                                  w->height, w->page1, (LPBITMAPINFO)&w->page1_info, DIB_PAL_COLORS);
                sent++;
            }
            d++;
            i++;
        } while (w->pat_count > i);
    }
    w->pat_count = 0;
    return sent;
}
