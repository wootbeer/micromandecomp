/* A_pages.c: pages and pats (matching build). See src/wap/A_pages.c. */
#include "mm16.h"

/* 1:11a6 */
BOOL WAP_SetWipe(WAP FAR *w, int effect)
{
    if (w == NULL)
        return FALSE;
    w->wipe = effect;
    return TRUE;
}
