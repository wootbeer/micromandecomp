/* hostfs.c: see hostfs.h */
#include "hostfs.h"

#include <SDL.h>
#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#ifdef _WIN32
#include <direct.h>
#include <io.h>
#include <wchar.h>

/* UTF-8 to the UTF-16 Windows takes (SDL's converter, so no <windows.h> here) */
static wchar_t *wide(const char *s)
{
    return (wchar_t *)SDL_iconv_string("UTF-16LE", "UTF-8", s, strlen(s) + 1);
}

FILE *hostfs_fopen(const char *path, const char *mode)
{
    wchar_t *wp = wide(path), *wm = wide(mode);
    errno = 0;
    FILE *f = wp && wm ? _wfopen(wp, wm) : NULL;
    int e = wp && wm ? errno : EILSEQ;      /* the name could not be converted */
    SDL_free(wp);
    SDL_free(wm);
    errno = e;                              /* for the caller's message */
    return f;
}

static int wstat_mode(const char *path, unsigned *mode)
{
    wchar_t *wp = wide(path);
    struct _stat64 st;
    int ok = wp && _wstat64(wp, &st) == 0;
    SDL_free(wp);
    if (ok)
        *mode = st.st_mode;
    return ok;
}

int hostfs_is_file(const char *path)
{
    unsigned m;
    return wstat_mode(path, &m) && (m & _S_IFMT) == _S_IFREG;
}

int hostfs_is_dir(const char *path)
{
    unsigned m;
    return wstat_mode(path, &m) && (m & _S_IFMT) == _S_IFDIR;
}

int hostfs_remove(const char *path)
{
    wchar_t *wp = wide(path);
    int r = wp ? _wremove(wp) : -1;
    SDL_free(wp);
    return r == 0;
}

int hostfs_rename(const char *from, const char *to)
{
    wchar_t *wf = wide(from), *wt = wide(to);
    int r = wf && wt ? _wrename(wf, wt) : -1;
    SDL_free(wf);
    SDL_free(wt);
    return r == 0;
}

static int make_dir(const char *path)
{
    wchar_t *wp = wide(path);
    int r = wp ? _wmkdir(wp) : -1;
    SDL_free(wp);
    return r == 0;
}

const char *hostfs_getenv(const char *name)
{
    static char *val;
    wchar_t *wn = wide(name);
    const wchar_t *wv = wn ? _wgetenv(wn) : NULL;
    SDL_free(wn);
    SDL_free(val);
    val = wv ? SDL_iconv_string("UTF-8", "UTF-16LE", (const char *)wv, (wcslen(wv) + 1) * sizeof(wchar_t))
             : NULL;
    return val;
}

#else
#include <dirent.h>
#include <strings.h>
#include <unistd.h>

FILE *hostfs_fopen(const char *path, const char *mode) { return fopen(path, mode); }

int hostfs_is_file(const char *path)
{
    struct stat st;
    return stat(path, &st) == 0 && S_ISREG(st.st_mode);
}

int hostfs_is_dir(const char *path)
{
    struct stat st;
    return stat(path, &st) == 0 && S_ISDIR(st.st_mode);
}

int hostfs_remove(const char *path) { return remove(path) == 0; }
int hostfs_rename(const char *from, const char *to) { return rename(from, to) == 0; }

static int make_dir(const char *path) { return mkdir(path, 0755) == 0; }

const char *hostfs_getenv(const char *name) { return getenv(name); }
#endif

int hostfs_find(const char *dir, const char *name, char *buf, size_t size)
{
    /* the name as it is first, then (where case counts) any entry that differs only in case */
    snprintf(buf, size, "%s%c%s", dir, HOST_SEP, name);
    if (hostfs_is_file(buf) || hostfs_is_dir(buf))
        return 1;
#ifndef _WIN32
    DIR *d = opendir(dir);
    if (!d)
        return 0;
    struct dirent *e;
    int found = 0;
    while (!found && (e = readdir(d)))
        if (strcasecmp(e->d_name, name) == 0) {
            snprintf(buf, size, "%s%c%s", dir, HOST_SEP, e->d_name);
            found = 1;
        }
    closedir(d);
    if (!found)
        snprintf(buf, size, "%s%c%s", dir, HOST_SEP, name);
    return found;
#else
    return 0;
#endif
}

int hostfs_mkdirs(const char *path)
{
    if (!path || !*path)
        return 0;
    if (hostfs_is_dir(path))
        return 1;
    char *p = SDL_strdup(path);
    for (char *s = p + 1; *s; s++) {
        if (*s != '/' && *s != '\\')
            continue;
#ifdef _WIN32
        if (s[-1] == ':')
            continue;           /* C:\ */
#endif
        char c = *s;
        *s = 0;
        if (!hostfs_is_dir(p))
            make_dir(p);
        *s = c;
    }
    make_dir(p);
    SDL_free(p);
    return hostfs_is_dir(path);
}

int hostfs_writable(const char *dir)
{
    char path[1100];
    snprintf(path, sizeof path, "%s%c.microman-write-test", dir, HOST_SEP);
    FILE *f = hostfs_fopen(path, "wb");
    if (!f)
        return 0;
    fclose(f);
    hostfs_remove(path);
    return 1;
}
