/* D_drawsprite.c: drawing a sprite with clipping and flips (matching build). See
 * src/wap/D_drawsprite.c for what the function does; the original has the RLE decoder written out
 * four times (as drawn, upside down, mirrored, both), and so does this file.
 *
 * differs: not matching. The code of each part is close to the original (about 90% of the
 * instructions agree once stack offsets are ignored), but:
 *  - the order of the blocks differs: the original interleaves the four copies (as drawn's head,
 *    upside down's head, as drawn's body, the frame chain, both's head, upside down's body, both's
 *    body, mirrored), and moves the tail of the as-drawn and upside-down row-skipping loops away;
 *    the compiler lays the blocks out from the flow graph (moving labels or copies around in the
 *    source does not change the output), and no shape found so far gives the original's order;
 *  - several locals have other stack slots (row, page, width, left, right, bottom, i) and the
 *    original keeps row in di across the clip-rectangle code;
 *  - the original compares pos with the clip edges by loading pos (eax, and dx for a 16-bit
 *    compare of the far edge right after); this build loads the edge instead;
 *  - the pixel loops store i = 0 as two words (bp-8, and its high word at bp-2 later); a long i
 *    here stores one dword, an int i gives a 16-bit loop.
 */
#include "mm16.h"

/* 1:4cd8 */
int WAP_DrawSprite(WAP FAR *w, WAPSPRITE FAR *spr)
{
    int done;
    BYTE count, n0, code;
    long i;
    long hi, lo, pos;
    int xstart, ylimit, row;
    BYTE _huge *page;
    BYTE _huge *src;
    unsigned flags;
    int bottom, right, top, left, height, width;
    unsigned frame, image;

    if (spr->id == -1 || spr->image == 0 || spr->frame == 0)
        goto fail;
    if (spr->draw_flags & 0x80) {
        if (spr->draw_flags & 0x100) {
            spr->draw_flags &= ~0x100;
            goto fail;
        }
        spr->draw_flags |= 0x100;
    }
    image = spr->image - 1;
    frame = spr->frame - 1;
    width = w->images[image].width;
    height = w->images[image].height;
    left = spr->x - ((unsigned)width >> 1) + 1;
    top = spr->y - ((unsigned)height >> 1) + 1;

    if (spr->clip_left == -1) {
        spr->clip_left = 0;
        spr->clip_top = 0;
        spr->clip_right = w->width - 1;
        spr->clip_bottom = w->height - 1;
    } else if (spr->clip_left > spr->clip_right || spr->clip_top > spr->clip_bottom) {
        spr->drawn_left = -1;
        return 1;
    }
    if (spr->clip_right < left) {
        spr->drawn_left = -1;
        return 1;
    }
    if (spr->clip_bottom < top) {
        spr->drawn_left = -1;
        return 1;
    }
    right = width + left - 1;
    if (right < spr->clip_left) {
        spr->drawn_left = -1;
        return 1;
    }
    bottom = height + top - 1;
    if (bottom < spr->clip_top) {
        spr->drawn_left = -1;
        return 1;
    }

    if (w->images[image].slot == -1)
        goto fail;
    flags = spr->draw_flags;
    if (frame < w->images[image].frame_count) {
        if (flags & 8)
            goto both;
        if (flags & 2) {
        vflip:
            if (flags & 4)
                goto both;
        src = w->images[image].data + w->images[image].frame_offset[frame];
        ylimit = bottom;
        row = top;
        if (spr->clip_bottom < ylimit)
            ylimit = spr->clip_bottom;
        if (spr->clip_top > row) {
            do {
                row++;
                done = 0;
                do {
                    count = *src++;
                    code = *src++;
                    if (count == 0) {
                        if (code == 2)
                            src += 2;
                        else if (code == 1)
                            return 1;
                        else if (code == 0)
                            done = 1;
                        else {
                            src += code;
                            if (code & 1)
                                src++;
                        }
                    }
                } while (!done);
            } while (spr->clip_top > row);
        }
        spr->drawn_left = spr->clip_left < left ? left : spr->clip_left;
        spr->drawn_top = row;
        spr->drawn_right = spr->clip_right > right ? right : spr->clip_right;
        spr->drawn_bottom = spr->clip_bottom > bottom ? bottom : spr->clip_bottom;
        spr->drawn_width = spr->drawn_right - spr->drawn_left + 1;
        spr->drawn_height = spr->drawn_bottom - spr->drawn_top + 1;
        spr->drawn_ofs = spr->drawn_left + w->row_offset[row];
        spr->drawn_row = w->height - spr->drawn_height - row;
        lo = spr->clip_left + w->row_offset[row];
        hi = spr->clip_right + w->row_offset[row];
        pos = left + w->row_offset[row];
        page = w->page1;
    top2:
        if (ylimit < row)
            return 1;
    next2:
        count = *src++;
        code = *src++;
        while (lo > pos) {
            if (count == 0) {
                if (code == 0)
                    goto eol2a;
                if (code == 1)
                    return 1;
                if (code == 2) {
                    pos += *src++;
                    src++;
                    count = *src++;
                    code = *src++;
                } else if ((int)code + pos < lo) {
                    src += (int)code;
                    if (code & 1)
                        src++;
                    pos += (int)code;
                    count = *src++;
                    code = *src++;
                } else {
                    n0 = code;
                    src += lo - pos;
                    code += (BYTE)pos - (BYTE)lo;
                    pos = lo;
                    if ((int)code + pos > hi + 1) {
                        count = (BYTE)hi - (BYTE)pos + 1;
                        for (i = 0; i < count; i++) {
                            page[pos] = *src++;
                            pos++;
                        }
                        src += n0 - count;
                    } else {
                        for (i = 0; i < (int)code; i++) {
                            page[pos] = *src++;
                            pos++;
                        }
                    }
                    if (n0 & 1)
                        src++;
                    count = *src++;
                    code = *src++;
                }
            } else if (count + pos <= lo) {
                pos += count;
                count = *src++;
                code = *src++;
            } else {
                count += (BYTE)pos - (BYTE)lo;
                pos = lo;
            }
        }
        if (hi < pos)
            goto skip2;
        if (count == 0) {
            if (code == 2) {
                pos += *src++;
                src++;
            } else if (code == 0) {
                goto eol2b;
            } else if (code == 1) {
                return 1;
            } else {
                if ((int)code + pos > hi) {
                    count = (BYTE)hi - (BYTE)pos + 1;
                    for (i = 0; i < count; i++) {
                        page[pos] = *src++;
                        pos++;
                    }
                    src += code - count;
                } else {
                    for (i = 0; i < (int)code; i++) {
                        page[pos] = *src++;
                        pos++;
                    }
                }
                if (code & 1)
                    src++;
            }
        } else {
            if (count + pos > hi) {
                count = (BYTE)hi - (BYTE)pos + 1;
                for (i = 0; i < count; i++) {
                    page[pos] = code;
                    pos++;
                }
            } else {
                for (i = 0; i < count; i++) {
                    page[pos] = code;
                    pos++;
                }
            }
        }
        if (row <= ylimit)
            goto next2;
        return 1;
    eol2a:
        row++;
        lo = spr->clip_left + w->row_offset[row];
        hi = spr->clip_right + w->row_offset[row];
        pos = left + w->row_offset[row];
        goto top2;
    skip2:
        done = 0;
        do {
            if (count == 0) {
                if (code == 2)
                    src += 2;
                else if (code == 1)
                    return 1;
                else if (code == 0)
                    done = 1;
                else {
                    src += code;
                    if (code & 1)
                        src++;
                }
            }
            if (!done) {
                count = *src++;
                code = *src++;
            }
        } while (!done);
        row++;
        lo = spr->clip_left + w->row_offset[row];
        hi = spr->clip_right + w->row_offset[row];
        pos = left + w->row_offset[row];
        goto top2;
    eol2b:
        row++;
        lo = spr->clip_left + w->row_offset[row];
        hi = spr->clip_right + w->row_offset[row];
        pos = left + w->row_offset[row];
        goto top2;
        }
        if (flags & 4) {
        hflip:
        src = w->images[image].data + w->images[image].frame_offset[frame];
        ylimit = top;
        if (spr->clip_top > top)
            ylimit = spr->clip_top;
        row = bottom;
        if (spr->clip_bottom < row) {
            do {
                row--;
                done = 0;
                do {
                    count = *src++;
                    code = *src++;
                    if (count == 0) {
                        if (code == 2)
                            src += 2;
                        else if (code == 1)
                            return 1;
                        else if (code == 0)
                            done = 1;
                        else {
                            src += code;
                            if (code & 1)
                                src++;
                        }
                    }
                } while (!done);
            } while (spr->clip_bottom < row);
        }
        spr->drawn_left = spr->clip_left < left ? left : spr->clip_left;
        spr->drawn_top = ylimit;
        spr->drawn_right = spr->clip_right > right ? right : spr->clip_right;
        spr->drawn_bottom = spr->clip_bottom > bottom ? bottom : spr->clip_bottom;
        spr->drawn_width = spr->drawn_right - spr->drawn_left + 1;
        spr->drawn_height = spr->drawn_bottom - spr->drawn_top + 1;
        spr->drawn_ofs = spr->drawn_left + w->row_offset[ylimit];
        spr->drawn_row = w->height - spr->drawn_height - ylimit;
        xstart = right;
        lo = spr->clip_left + w->row_offset[row];
        hi = spr->clip_right + w->row_offset[row];
        pos = xstart + w->row_offset[row];
        page = w->page1;
    top3:
        if (ylimit > row)
            return 1;
    next3:
        count = *src++;
        code = *src++;
        while (pos > hi) {
            if (count == 0) {
                if (code == 0)
                    goto eol3a;
                if (code == 1)
                    return 1;
                if (code == 2) {
                    pos -= *src++;
                    src++;
                    count = *src++;
                    code = *src++;
                } else if (pos - (int)code > hi) {
                    src += (int)code;
                    if (code & 1)
                        src++;
                    pos -= (int)code;
                    count = *src++;
                    code = *src++;
                } else {
                    n0 = code;
                    src += pos - hi;
                    code += (BYTE)hi - (BYTE)pos;
                    pos = hi;
                    if (pos - (int)code < lo - 1) {
                        count = (BYTE)pos - (BYTE)lo + 1;
                        for (i = 0; i < count; i++) {
                            page[pos] = *src++;
                            pos--;
                        }
                        src += n0 - count;
                    } else {
                        for (i = 0; i < (int)code; i++) {
                            page[pos] = *src++;
                            pos--;
                        }
                    }
                    if (n0 & 1)
                        src++;
                    count = *src++;
                    code = *src++;
                }
            } else if (pos - count >= hi) {
                pos -= count;
                count = *src++;
                code = *src++;
            } else {
                count += (BYTE)hi - (BYTE)pos;
                pos = hi;
            }
        }
        if (pos < lo)
            goto skip3;
        if (count == 0) {
            if (code == 2) {
                pos -= *src++;
                src++;
            } else if (code == 0) {
                goto eol3b;
            } else if (code == 1) {
                return 1;
            } else {
                if (pos - (int)code < lo) {
                    count = (BYTE)pos - (BYTE)lo + 1;
                    for (i = 0; i < count; i++) {
                        page[pos] = *src++;
                        pos--;
                    }
                    src += code - count;
                } else {
                    for (i = 0; i < (int)code; i++) {
                        page[pos] = *src++;
                        pos--;
                    }
                }
                if (code & 1)
                    src++;
            }
        } else {
            if (pos - count < lo) {
                count = (BYTE)pos - (BYTE)lo + 1;
                for (i = 0; i < count; i++) {
                    page[pos] = code;
                    pos--;
                }
            } else {
                for (i = 0; i < count; i++) {
                    page[pos] = code;
                    pos--;
                }
            }
        }
        if (row >= ylimit)
            goto next3;
        return 1;
    eol3a:
        row--;
        lo = spr->clip_left + w->row_offset[row];
        hi = spr->clip_right + w->row_offset[row];
        pos = xstart + w->row_offset[row];
        goto top3;
    skip3:
        done = 0;
        do {
            if (count == 0) {
                if (code == 2)
                    src += 2;
                else if (code == 1)
                    return 1;
                else if (code == 0)
                    done = 1;
                else {
                    src += code;
                    if (code & 1)
                        src++;
                }
            }
            if (!done) {
                count = *src++;
                code = *src++;
            }
        } while (!done);
        row--;
        lo = spr->clip_left + w->row_offset[row];
        hi = spr->clip_right + w->row_offset[row];
        pos = xstart + w->row_offset[row];
        goto top3;
    eol3b:
        row--;
        lo = spr->clip_left + w->row_offset[row];
        hi = spr->clip_right + w->row_offset[row];
        pos = xstart + w->row_offset[row];
        goto top3;
        }
        src = w->images[image].data + w->images[image].frame_offset[frame];
        ylimit = top;
        if (spr->clip_top > top)
            ylimit = spr->clip_top;
        row = bottom;
        if (spr->clip_bottom < row) {
            do {
                row--;
                done = 0;
                do {
                    count = *src++;
                    code = *src++;
                    if (count == 0) {
                        if (code == 2)
                            src += 2;
                        else if (code == 1)
                            return 1;
                        else if (code == 0)
                            done = 1;
                        else {
                            src += code;
                            if (code & 1)
                                src++;
                        }
                    }
                } while (!done);
            } while (spr->clip_bottom < row);
        }
        spr->drawn_left = spr->clip_left < left ? left : spr->clip_left;
        spr->drawn_top = ylimit;
        spr->drawn_right = spr->clip_right > right ? right : spr->clip_right;
        spr->drawn_bottom = spr->clip_bottom > bottom ? bottom : spr->clip_bottom;
        spr->drawn_width = spr->drawn_right - spr->drawn_left + 1;
        spr->drawn_height = spr->drawn_bottom - spr->drawn_top + 1;
        spr->drawn_ofs = spr->drawn_left + w->row_offset[ylimit];
        spr->drawn_row = w->height - spr->drawn_height - ylimit;
        lo = spr->clip_left + w->row_offset[row];
        hi = spr->clip_right + w->row_offset[row];
        pos = left + w->row_offset[row];
        page = w->page1;
    top1:
        if (ylimit > row)
            return 1;
    next1:
        count = *src++;
        code = *src++;
        while (lo > pos) {
            if (count == 0) {
                if (code == 0)
                    goto eol1a;
                if (code == 1)
                    return 1;
                if (code == 2) {
                    pos += *src++;
                    src++;
                    count = *src++;
                    code = *src++;
                } else if ((int)code + pos < lo) {
                    src += (int)code;
                    if (code & 1)
                        src++;
                    pos += (int)code;
                    count = *src++;
                    code = *src++;
                } else {
                    n0 = code;
                    src += lo - pos;
                    code += (BYTE)pos - (BYTE)lo;
                    pos = lo;
                    if ((int)code + pos > hi + 1) {
                        count = (BYTE)hi - (BYTE)pos + 1;
                        for (i = 0; i < count; i++) {
                            page[pos] = *src++;
                            pos++;
                        }
                        src += n0 - count;
                    } else {
                        for (i = 0; i < (int)code; i++) {
                            page[pos] = *src++;
                            pos++;
                        }
                    }
                    if (n0 & 1)
                        src++;
                    count = *src++;
                    code = *src++;
                }
            } else if (count + pos <= lo) {
                pos += count;
                count = *src++;
                code = *src++;
            } else {
                count += (BYTE)pos - (BYTE)lo;
                pos = lo;
            }
        }
        if (hi < pos)
            goto skip1;
        if (count == 0) {
            if (code == 2) {
                pos += *src++;
                src++;
            } else if (code == 0) {
                goto eol1b;
            } else if (code == 1) {
                return 1;
            } else {
                if ((int)code + pos > hi) {
                    count = (BYTE)hi - (BYTE)pos + 1;
                    for (i = 0; i < count; i++) {
                        page[pos] = *src++;
                        pos++;
                    }
                    src += code - count;
                } else {
                    for (i = 0; i < (int)code; i++) {
                        page[pos] = *src++;
                        pos++;
                    }
                }
                if (code & 1)
                    src++;
            }
        } else {
            if (count + pos > hi) {
                count = (BYTE)hi - (BYTE)pos + 1;
                for (i = 0; i < count; i++) {
                    page[pos] = code;
                    pos++;
                }
            } else {
                for (i = 0; i < count; i++) {
                    page[pos] = code;
                    pos++;
                }
            }
        }
        if (row >= ylimit)
            goto next1;
        return 1;
    eol1a:
        row--;
        lo = spr->clip_left + w->row_offset[row];
        hi = spr->clip_right + w->row_offset[row];
        pos = left + w->row_offset[row];
        goto top1;
    skip1:
        done = 0;
        do {
            if (count == 0) {
                if (code == 2)
                    src += 2;
                else if (code == 1)
                    return 1;
                else if (code == 0)
                    done = 1;
                else {
                    src += code;
                    if (code & 1)
                        src++;
                }
            }
            if (!done) {
                count = *src++;
                code = *src++;
            }
        } while (!done);
        row--;
        lo = spr->clip_left + w->row_offset[row];
        hi = spr->clip_right + w->row_offset[row];
        pos = left + w->row_offset[row];
        goto top1;
    eol1b:
        row--;
        lo = spr->clip_left + w->row_offset[row];
        hi = spr->clip_right + w->row_offset[row];
        pos = left + w->row_offset[row];
        goto top1;
    } else {
        frame -= w->images[image].frame_count;
        if (frame < w->images[image].frame_count)
            goto hflip;
        frame -= w->images[image].frame_count;
        if (frame < w->images[image].frame_count)
            goto vflip;
        frame -= w->images[image].frame_count;
        if (frame >= w->images[image].frame_count)
            goto fail;
    both:
        src = w->images[image].data + w->images[image].frame_offset[frame];
        ylimit = bottom;
        row = top;
        if (spr->clip_bottom < ylimit)
            ylimit = spr->clip_bottom;
        if (spr->clip_top > row) {
            do {
                row++;
                done = 0;
                do {
                    count = *src++;
                    code = *src++;
                    if (count == 0) {
                        if (code == 2)
                            src += 2;
                        else if (code == 1)
                            return 1;
                        else if (code == 0)
                            done = 1;
                        else {
                            src += code;
                            if (code & 1)
                                src++;
                        }
                    }
                } while (!done);
            } while (spr->clip_top > row);
        }
        spr->drawn_left = spr->clip_left < left ? left : spr->clip_left;
        spr->drawn_top = row;
        spr->drawn_right = spr->clip_right > right ? right : spr->clip_right;
        spr->drawn_bottom = spr->clip_bottom > bottom ? bottom : spr->clip_bottom;
        spr->drawn_width = spr->drawn_right - spr->drawn_left + 1;
        spr->drawn_height = spr->drawn_bottom - spr->drawn_top + 1;
        spr->drawn_ofs = spr->drawn_left + w->row_offset[row];
        spr->drawn_row = w->height - spr->drawn_height - row;
        xstart = right;
        lo = spr->clip_left + w->row_offset[row];
        hi = spr->clip_right + w->row_offset[row];
        pos = xstart + w->row_offset[row];
        page = w->page1;
    top4:
        if (ylimit < row)
            return 1;
    next4:
        count = *src++;
        code = *src++;
        while (pos > hi) {
            if (count == 0) {
                if (code == 0)
                    goto eol4a;
                if (code == 1)
                    return 1;
                if (code == 2) {
                    pos -= *src++;
                    src++;
                    count = *src++;
                    code = *src++;
                } else if (pos - (int)code > hi) {
                    src += (int)code;
                    if (code & 1)
                        src++;
                    pos -= (int)code;
                    count = *src++;
                    code = *src++;
                } else {
                    n0 = code;
                    src += pos - hi;
                    code += (BYTE)hi - (BYTE)pos;
                    pos = hi;
                    if (pos - (int)code < lo - 1) {
                        count = (BYTE)pos - (BYTE)lo + 1;
                        for (i = 0; i < count; i++) {
                            page[pos] = *src++;
                            pos--;
                        }
                        src += n0 - count;
                    } else {
                        for (i = 0; i < (int)code; i++) {
                            page[pos] = *src++;
                            pos--;
                        }
                    }
                    if (n0 & 1)
                        src++;
                    count = *src++;
                    code = *src++;
                }
            } else if (pos - count >= hi) {
                pos -= count;
                count = *src++;
                code = *src++;
            } else {
                count += (BYTE)hi - (BYTE)pos;
                pos = hi;
            }
        }
        if (pos < lo)
            goto skip4;
        if (count == 0) {
            if (code == 2) {
                pos -= *src++;
                src++;
            } else if (code == 0) {
                goto eol4b;
            } else if (code == 1) {
                return 1;
            } else {
                if (pos - (int)code < lo) {
                    count = (BYTE)pos - (BYTE)lo + 1;
                    for (i = 0; i < count; i++) {
                        page[pos] = *src++;
                        pos--;
                    }
                    src += code - count;
                } else {
                    for (i = 0; i < (int)code; i++) {
                        page[pos] = *src++;
                        pos--;
                    }
                }
                if (code & 1)
                    src++;
            }
        } else {
            if (pos - count < lo) {
                count = (BYTE)pos - (BYTE)lo + 1;
                for (i = 0; i < count; i++) {
                    page[pos] = code;
                    pos--;
                }
            } else {
                for (i = 0; i < count; i++) {
                    page[pos] = code;
                    pos--;
                }
            }
        }
        if (row <= ylimit)
            goto next4;
        return 1;
    eol4a:
        row++;
        lo = spr->clip_left + w->row_offset[row];
        hi = spr->clip_right + w->row_offset[row];
        pos = xstart + w->row_offset[row];
        goto top4;
    skip4:
        done = 0;
        do {
            if (count == 0) {
                if (code == 2)
                    src += 2;
                else if (code == 1)
                    return 1;
                else if (code == 0)
                    done = 1;
                else {
                    src += code;
                    if (code & 1)
                        src++;
                }
            }
            if (!done) {
                count = *src++;
                code = *src++;
            }
        } while (!done);
        row++;
        lo = spr->clip_left + w->row_offset[row];
        hi = spr->clip_right + w->row_offset[row];
        pos = xstart + w->row_offset[row];
        goto top4;
    eol4b:
        row++;
        lo = spr->clip_left + w->row_offset[row];
        hi = spr->clip_right + w->row_offset[row];
        pos = xstart + w->row_offset[row];
        goto top4;
    }

fail:
    return 0;
}
