/* crt.c: what MICRO1.EXE took from Microsoft's C runtime (2:8A04 to 2:A220) and the port does not
 * get from the system's: _splitpath. sprintf, strcpy and the rest are the system's; rand and srand
 * are ms_rand and ms_srand (w16_kernel.c), the same generator as the original's. */
#include "game.h"

/* 2:9EAC _splitpath: "C:\DIR\NAME.EXT" into "C:", "\DIR\", "NAME", ".EXT" (any part may be NULL).
 * The parts are cut at the original's limits: drive 3, dir 256, name 256, ext 256 bytes. */
void w16_splitpath(const char *path, char *drive, char *dir, char *fname, char *ext)
{
    const char *p = path, *slash = NULL, *dot = NULL, *q;
    size_t n;

    if (p[0] && p[1] == ':') {
        if (drive) {
            drive[0] = p[0];
            drive[1] = ':';
            drive[2] = 0;
        }
        p += 2;
    } else if (drive) {
        drive[0] = 0;
    }
    for (q = p; *q; q++) {
        if (*q == '\\' || *q == '/')
            slash = q;
        else if (*q == '.')
            dot = q;
    }
    if (dot && slash && dot < slash)
        dot = NULL;
    if (dir) {
        n = slash ? (size_t)(slash + 1 - p) : 0;
        if (n > 255)
            n = 255;
        memcpy(dir, p, n);
        dir[n] = 0;
    }
    if (slash)
        p = slash + 1;
    if (fname) {
        n = (size_t)((dot ? dot : q) - p);
        if (n > 255)
            n = 255;
        memcpy(fname, p, n);
        fname[n] = 0;
    }
    if (ext) {
        n = dot ? (size_t)(q - dot) : 0;
        if (n > 255)
            n = 255;
        if (dot)
            memcpy(ext, dot, n);
        ext[n] = 0;
    }
}
