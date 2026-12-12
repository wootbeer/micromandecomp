/* B_drawpat.c: drawing the pats (matching build). See src/wap/B_drawpat.c. */
#include "mm16.h"

/* 1:179a: WAP_DrawPat (9434 bytes), not written yet: src/wap/B_drawpat.c is restructured (two row
 * walkers) while the original has one blitter per flip, so it has to be written from the asm */

/* differs: the original zeroes i and sent with xor eax, eax / mov [bp-4], eax and compares
 * pat_count with ax; this stores an immediate dword and compares with 0 */
/* 1:3c74 */
int WAP_ShowPats(WAP FAR *w)
{
    WAPPAT FAR *d = w->pats;
    unsigned i = 0;
    int sent = 0;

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
