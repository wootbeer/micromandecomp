/* w16_kernel.c: KERNEL for the port: memory, files, settings files, the EXE's resources, and the
 * few C run-time routines whose exact behaviour the game depends on. */
#include "w16_int.h"

#include <ctype.h>
#include <errno.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include "hostfs.h"
#include "state.h"

#define PATH_SEP HOST_SEP

static char game_dir[1024] = ".";
static char save_dir[1024] = ".";

/* --- paths ------------------------------------------------------------------------------------ */

static const char *base_name(const char *p)
{
    const char *b = p;
    for (; *p; p++)
        if (*p == '/' || *p == '\\' || *p == ':')
            b = p + 1;
    return b;
}

/* name in dir, in any letter case (hostfs) */
static int find_in_dir(const char *dir, const char *name, char *buf, size_t size)
{
    return hostfs_find(dir, name, buf, size) && hostfs_is_file(buf);
}

const char *w16_game_dir(void) { return game_dir; }
const char *w16_save_dir(void) { return save_dir; }

int w16_find_file(const char *name, char *buf, size_t size)
{
    return find_in_dir(game_dir, base_name(name), buf, size);
}

/* The game's files are read from the game folder; what it writes (micro1.ini, micro1.gsf) lives in
 * the save folder, which is the game folder too unless the port was told otherwise. Paths the game
 * builds (C:\WINDOWS\..., the EXE's own folder) count by their file name only. */
static int is_save_file(const char *name)
{
    const char *b = base_name(name);
    const char *dot = strrchr(b, '.');
    return dot && (strcasecmp(dot, ".ini") == 0 || strcasecmp(dot, ".gsf") == 0);
}

static void resolve(const char *name, int writing, char *buf, size_t size)
{
    const char *b = base_name(name);
    if (is_save_file(b)) {
        if (find_in_dir(save_dir, b, buf, size))
            return;
        /* an old save next to the game files is still read */
        if (!writing && find_in_dir(game_dir, b, buf, size))
            return;
        snprintf(buf, size, "%s%c%s", save_dir, PATH_SEP, b);
        return;
    }
    if (!find_in_dir(game_dir, b, buf, size))
        snprintf(buf, size, "%s%c%s", game_dir, PATH_SEP, b);
}

FILE *w16_fopen_game(const char *name, const char *mode)
{
    char path[1100];
    resolve(name, mode[0] != 'r', path, sizeof path);
    return hostfs_fopen(path, mode);
}

/* --- the arena --------------------------------------------------------------------------------
 * Everything the game allocates (its memory blocks, and the DCs and palettes it makes) comes from one
 * region, laid out the same way whenever the game does the same things. A save state is then a copy
 * of the region's used part: put back, every pointer the game holds into it is right again. Blocks
 * have a header (their size and their neighbour's); the free ones are found first-fit and merged
 * with free neighbours, and the region ends at the last used block. */

#define ARENA_CAP ((size_t)96 << 20)
#define ARENA_ALIGN 16

typedef struct {
    uint32_t size;              /* bytes of the block, header included */
    uint32_t prev;              /* size of the block before (0 for the first) */
    uint32_t used;
    uint32_t pad;
} ArenaHdr;

static unsigned char *arena;
static size_t arena_top, arena_peak;

static void arena_init(void)
{
    if (arena)
        return;
    arena = malloc(ARENA_CAP);
    if (!arena)
        plat_fatal("not enough memory (%u MB)", (unsigned)(ARENA_CAP >> 20));
}

static ArenaHdr *hdr_at(size_t off) { return (ArenaHdr *)(arena + off); }

void *w16_alloc(size_t bytes)
{
    arena_init();
    size_t need = (sizeof(ArenaHdr) + (bytes ? bytes : 1) + ARENA_ALIGN - 1) & ~(size_t)(ARENA_ALIGN - 1);
    /* first fit among the free blocks */
    for (size_t off = 0; off < arena_top; off += hdr_at(off)->size) {
        ArenaHdr *h = hdr_at(off);
        if (h->used || h->size < need)
            continue;
        if (h->size - need >= sizeof(ArenaHdr) + ARENA_ALIGN) {
            /* split: the rest stays free */
            size_t rest = h->size - need;
            ArenaHdr *r = hdr_at(off + need);
            r->size = (uint32_t)rest;
            r->prev = (uint32_t)need;
            r->used = 0;
            if (off + h->size < arena_top)
                hdr_at(off + h->size)->prev = (uint32_t)rest;
            h->size = (uint32_t)need;
        }
        h->used = 1;
        memset(h + 1, 0, h->size - sizeof *h);
        return h + 1;
    }
    if (arena_top + need > ARENA_CAP)
        plat_fatal("out of game memory (%u MB)", (unsigned)(ARENA_CAP >> 20));
    ArenaHdr *h = hdr_at(arena_top);
    h->size = (uint32_t)need;
    h->prev = (uint32_t)(arena_top ? 0 : 0);
    /* the block before the end is the last one: find its size */
    if (arena_top) {
        size_t last = 0;
        for (size_t off = 0; off < arena_top; off += hdr_at(off)->size)
            last = off;
        h->prev = hdr_at(last)->size;
    }
    h->used = 1;
    arena_top += need;
    if (arena_top > arena_peak)
        arena_peak = arena_top;
    memset(h + 1, 0, need - sizeof *h);
    return h + 1;
}

void w16_free(void *p)
{
    if (!p)
        return;
    ArenaHdr *h = (ArenaHdr *)p - 1;
    size_t off = (size_t)((unsigned char *)h - arena);
    h->used = 0;
    /* merge with the next block if it is free */
    size_t next = off + h->size;
    if (next < arena_top && !hdr_at(next)->used) {
        h->size += hdr_at(next)->size;
        if (off + h->size < arena_top)
            hdr_at(off + h->size)->prev = h->size;
    }
    /* and with the one before */
    if (h->prev && !hdr_at(off - h->prev)->used) {
        ArenaHdr *b = hdr_at(off - h->prev);
        b->size += h->size;
        if (off - h->prev + b->size < arena_top)
            hdr_at(off - h->prev + b->size)->prev = b->size;
        off -= h->prev;
        h = b;
    }
    /* a free block at the end gives its room back */
    if (off + h->size == arena_top)
        arena_top = off;
}

void *w16_realloc(void *p, size_t bytes)
{
    if (!p)
        return w16_alloc(bytes);
    ArenaHdr *h = (ArenaHdr *)p - 1;
    size_t have = h->size - sizeof *h;
    if (bytes <= have)
        return p;
    void *q = w16_alloc(bytes);
    memcpy(q, p, have);
    w16_free(p);
    return q;
}

int w16_in_arena(const void *p)
{
    return arena && (const unsigned char *)p >= arena && (const unsigned char *)p < arena + ARENA_CAP;
}

size_t w16_arena_used(void) { return arena_top; }
size_t w16_arena_peak(void) { return arena_peak; }
const void *w16_arena_bytes(void) { arena_init(); return arena; }

void w16_arena_restore(const void *bytes, size_t used)
{
    arena_init();
    memcpy(arena, bytes, used);
    arena_top = used;
}

/* --- memory ----------------------------------------------------------------------------------- */

static W16Mem *mem_new(enum w16_kind kind, size_t bytes, int zero)
{
    W16Mem *m = w16_alloc(sizeof *m);
    m->obj.kind = kind;
    m->size = bytes;
    /* always zeroed: the original's memory was whatever Windows left there, and nothing relies on
     * that being anything in particular */
    (void)zero;
    m->data = w16_alloc(bytes);
    return m;
}

static void *mem_resize(W16Mem *m, size_t bytes)
{
    unsigned char *p = w16_realloc(m->data, bytes);
    if (bytes > m->size)
        memset(p + m->size, 0, bytes - m->size);
    m->data = p;
    m->size = bytes;
    return p;
}

HGLOBAL GlobalAlloc(UINT flags, DWORD bytes)
{
    return (HGLOBAL)mem_new(K_GLOBAL, bytes, flags & GMEM_ZEROINIT);
}

HGLOBAL GlobalReAlloc(HGLOBAL h, DWORD bytes, UINT flags)
{
    (void)flags;
    W16Mem *m = (W16Mem *)h;
    if (!m || m->obj.kind != K_GLOBAL || !mem_resize(m, bytes))
        return NULL;
    return h;
}

HGLOBAL GlobalFree(HGLOBAL h)
{
    W16Mem *m = (W16Mem *)h;
    if (m && m->obj.kind == K_GLOBAL) {
        w16_free(m->data);
        m->obj.kind = K_NONE;
        w16_free(m);
    }
    return NULL;
}

void *GlobalLock(HGLOBAL h)
{
    W16Mem *m = (W16Mem *)h;
    if (!m || m->obj.kind != K_GLOBAL)
        return NULL;
    m->locks++;
    return m->data;
}

BOOL GlobalUnlock(HGLOBAL h)
{
    W16Mem *m = (W16Mem *)h;
    if (m && m->obj.kind == K_GLOBAL && m->locks > 0)
        m->locks--;
    return m && m->locks > 0;
}

DWORD GlobalSize(HGLOBAL h)
{
    W16Mem *m = (W16Mem *)h;
    return m && m->obj.kind == K_GLOBAL ? (DWORD)m->size : 0;
}

HLOCAL LocalAlloc(UINT flags, UINT bytes)
{
    return (HLOCAL)mem_new(K_LOCAL, bytes, flags & LMEM_ZEROINIT);
}

HLOCAL LocalReAlloc(HLOCAL h, UINT bytes, UINT flags)
{
    (void)flags;
    W16Mem *m = (W16Mem *)h;
    if (!m || m->obj.kind != K_LOCAL || !mem_resize(m, bytes))
        return NULL;
    return h;
}

HLOCAL LocalFree(HLOCAL h)
{
    W16Mem *m = (W16Mem *)h;
    if (m && m->obj.kind == K_LOCAL) {
        w16_free(m->data);
        m->obj.kind = K_NONE;
        w16_free(m);
    }
    return NULL;
}

UINT LocalSize(HLOCAL h)
{
    W16Mem *m = (W16Mem *)h;
    return m && m->obj.kind == K_LOCAL ? (UINT)m->size : 0;
}

HANDLE LockSegment(UINT seg) { (void)seg; return NULL; }
void UnlockSegment(UINT seg) { (void)seg; }

/* --- files ------------------------------------------------------------------------------------ */

#define MAX_FILES 32
static FILE *files[MAX_FILES];

static HFILE file_slot(FILE *f)
{
    if (!f)
        return HFILE_ERROR;
    for (int i = 0; i < MAX_FILES; i++) {
        if (!files[i]) {
            files[i] = f;
            return i + 5;       /* DOS handles past the standard five */
        }
    }
    fclose(f);
    return HFILE_ERROR;
}

static FILE *file_of(HFILE h)
{
    return h >= 5 && h < 5 + MAX_FILES ? files[h - 5] : NULL;
}

HFILE _lopen(LPCSTR path, int mode)
{
    char full[1100];
    const char *m = (mode & 3) == OF_READ ? "rb" : "r+b";
    resolve(path, (mode & 3) != OF_READ, full, sizeof full);
    FILE *f = hostfs_fopen(full, m);
    if (!f)
        plat_log("cannot open %s (as %s): %s", path, full, strerror(errno));
    return file_slot(f);
}

HFILE _lcreat(LPCSTR path, int attr)
{
    (void)attr;
    char full[1100];
    resolve(path, 1, full, sizeof full);
    return file_slot(hostfs_fopen(full, "w+b"));
}

HFILE _lclose(HFILE h)
{
    FILE *f = file_of(h);
    if (!f)
        return HFILE_ERROR;
    fclose(f);
    files[h - 5] = NULL;
    return 0;
}

UINT _lread(HFILE h, void *buf, UINT bytes)
{
    FILE *f = file_of(h);
    if (!f) {
        plat_log("read from file %d, which is not open", (int)h);
        return (UINT)HFILE_ERROR;
    }
    UINT n = (UINT)fread(buf, 1, bytes, f);
    if (n != bytes)
        plat_log("read from file %d: %u of %u bytes%s", (int)h, n, bytes,
                 ferror(f) ? " (an error)" : " (its end)");
    return n;
}

UINT _lwrite(HFILE h, const void *buf, UINT bytes)
{
    FILE *f = file_of(h);
    if (!f)
        return (UINT)HFILE_ERROR;
    if (bytes == 0)
        return 0;               /* on DOS a write of 0 bytes truncates; the game does not do it */
    return (UINT)fwrite(buf, 1, bytes, f);
}

LONG _llseek(HFILE h, LONG offset, int origin)
{
    FILE *f = file_of(h);
    if (!f || fseek(f, offset, origin == 0 ? SEEK_SET : origin == 1 ? SEEK_CUR : SEEK_END))
        return HFILE_ERROR;
    return (LONG)ftell(f);
}

LPSTR lstrcpy(LPSTR dst, LPCSTR src) { return strcpy(dst, src); }

/* --- settings files --------------------------------------------------------------------------- */

typedef struct {
    char path[1100];
    char *text;
} IniFile;

static IniFile inis[4];

static IniFile *ini_load(const char *file)
{
    char path[1100];
    resolve(file, 0, path, sizeof path);
    for (int i = 0; i < 4; i++)
        if (inis[i].path[0] && strcmp(inis[i].path, path) == 0)
            return &inis[i];
    IniFile *f = NULL;
    for (int i = 0; i < 4 && !f; i++)
        if (!inis[i].path[0])
            f = &inis[i];
    if (!f) {
        f = &inis[0];
        free(f->text);
    }
    snprintf(f->path, sizeof f->path, "%s", path);
    f->text = NULL;
    FILE *fp = hostfs_fopen(path, "rb");
    if (fp) {
        fseek(fp, 0, SEEK_END);
        long n = ftell(fp);
        fseek(fp, 0, SEEK_SET);
        f->text = malloc(n + 1);
        if (f->text) {
            n = (long)fread(f->text, 1, n, fp);
            f->text[n] = 0;
        }
        fclose(fp);
    }
    if (!f->text)
        f->text = calloc(1, 1);
    return f;
}

/* finds section/key: returns the start of the value (and its end in *end), or NULL. With key NULL
 * returns the line after the section header. */
static char *ini_find(char *t, const char *section, const char *key, char **end, char **sec_end)
{
    char *p = t;
    int in = 0;
    *sec_end = NULL;
    while (*p) {
        char *line = p;
        char *nl = strchr(p, '\n');
        char *next = nl ? nl + 1 : p + strlen(p);
        while (*line == ' ' || *line == '\t')
            line++;
        if (*line == '[') {
            char *close = strchr(line, ']');
            if (in) {
                *sec_end = p;
                return NULL;
            }
            if (close && (size_t)(close - line - 1) == strlen(section) &&
                strncasecmp(line + 1, section, close - line - 1) == 0) {
                in = 1;
                *sec_end = next;
                if (!key)
                    return next;
            }
        } else if (in && key) {
            char *eq = strchr(line, '=');
            if (eq && (!nl || eq < nl)) {
                char *k = eq;
                while (k > line && (k[-1] == ' ' || k[-1] == '\t'))
                    k--;
                if ((size_t)(k - line) == strlen(key) && strncasecmp(line, key, k - line) == 0) {
                    char *v = eq + 1;
                    char *e = nl ? nl : v + strlen(v);
                    while (e > v && (e[-1] == '\r' || e[-1] == ' ' || e[-1] == '\t'))
                        e--;
                    while (v < e && (*v == ' ' || *v == '\t'))
                        v++;
                    *end = e;
                    return v;
                }
            }
            *sec_end = next;
        }
        p = next;
    }
    if (in)
        *sec_end = p;
    return NULL;
}

int w16_ini_get(const char *file, const char *section, const char *key, char *out, size_t size)
{
    IniFile *f = ini_load(file);
    char *end, *sec_end;
    char *v = ini_find(f->text, section, key, &end, &sec_end);
    if (!v)
        return 0;
    size_t n = (size_t)(end - v);
    if (n >= size)
        n = size - 1;
    memcpy(out, v, n);
    out[n] = 0;
    return 1;
}

void w16_ini_set(const char *file, const char *section, const char *key, const char *value)
{
    IniFile *f = ini_load(file);
    char *end, *sec_end;
    char *v = ini_find(f->text, section, key, &end, &sec_end);
    size_t len = strlen(f->text);
    char *t;
    if (v) {
        size_t before = (size_t)(v - f->text), after = len - (size_t)(end - f->text);
        t = malloc(before + strlen(value) + after + 1);
        memcpy(t, f->text, before);
        strcpy(t + before, value);
        memcpy(t + before + strlen(value), end, after + 1);
    } else if (sec_end) {
        size_t at = (size_t)(sec_end - f->text);
        size_t add = strlen(key) + strlen(value) + 3;
        t = malloc(len + add + 2);
        memcpy(t, f->text, at);
        int need_nl = at > 0 && t[at - 1] != '\n';
        size_t k = at;
        if (need_nl)
            t[k++] = '\n';
        k += sprintf(t + k, "%s=%s\n", key, value);
        strcpy(t + k, f->text + at);
    } else {
        t = malloc(len + strlen(section) + strlen(key) + strlen(value) + 16);
        strcpy(t, f->text);
        if (len && t[len - 1] != '\n')
            strcat(t, "\n");
        sprintf(t + strlen(t), "%s[%s]\n%s=%s\n", len ? "\n" : "", section, key, value);
    }
    free(f->text);
    f->text = t;
    FILE *fp = hostfs_fopen(f->path, "wb");
    if (fp) {
        fputs(f->text, fp);
        fclose(fp);
    }
}

UINT GetPrivateProfileInt(LPCSTR section, LPCSTR key, int def, LPCSTR file)
{
    char buf[64];
    if (!w16_ini_get(file, section, key, buf, sizeof buf))
        return (UINT)def;
    /* like Windows: the leading digits, 0 if none */
    return (UINT)(uint16_t)atoi(buf);
}

BOOL WritePrivateProfileString(LPCSTR section, LPCSTR key, LPCSTR value, LPCSTR file)
{
    if (section && key && value)
        w16_ini_set(file, section, key, value);
    return TRUE;
}

/* --- resources -------------------------------------------------------------------------------- */

static unsigned char *exe;
static size_t exe_size;
static W16Res *res;
static int nres;

static unsigned rd16(const unsigned char *p) { return p[0] | p[1] << 8; }
static unsigned long rd32(const unsigned char *p) { return rd16(p) | (unsigned long)rd16(p + 2) << 16; }

static char *res_name(const unsigned char *table, unsigned v)
{
    char *s;
    if (v & 0x8000) {
        s = malloc(8);
        sprintf(s, "#%u", v & 0x7fff);
    } else {
        const unsigned char *p = table + v;
        s = malloc(p[0] + 1);
        memcpy(s, p + 1, p[0]);
        s[p[0]] = 0;
    }
    return s;
}

static void load_resources(void)
{
    char path[1100];
    if (!w16_find_file("MICRO1.EXE", path, sizeof path))
        plat_fatal("MICRO1.EXE not found in %s", game_dir);
    FILE *f = hostfs_fopen(path, "rb");
    if (!f)
        plat_fatal("cannot open %s", path);
    fseek(f, 0, SEEK_END);
    exe_size = (size_t)ftell(f);
    fseek(f, 0, SEEK_SET);
    exe = malloc(exe_size);
    if (!exe || fread(exe, 1, exe_size, f) != exe_size)
        plat_fatal("cannot read %s", path);
    fclose(f);
    if (exe_size < 0x40 || rd32(exe + 0x3c) + 0x40 > exe_size)
        plat_fatal("%s is not MicroMan's MICRO1.EXE", path);
    const unsigned char *ne = exe + rd32(exe + 0x3c);
    if (ne[0] != 'N' || ne[1] != 'E')
        plat_fatal("%s is not MicroMan's MICRO1.EXE", path);
    const unsigned char *table = ne + rd16(ne + 0x24);
    unsigned shift = rd16(table);
    static const char *types[] = {NULL, "CURSOR", "BITMAP", "ICON", "MENU", "DIALOG", "STRING",
                                  "FONTDIR", "FONT", "ACCELERATOR", "RCDATA", NULL, "GROUP_CURSOR",
                                  NULL, "GROUP_ICON"};
    for (const unsigned char *p = table + 2; rd16(p); ) {
        unsigned tid = rd16(p), cnt = rd16(p + 2);
        char *type = (tid & 0x8000) && (tid & 0x7fff) < 15 && types[tid & 0x7fff]
                         ? strdup(types[tid & 0x7fff]) : res_name(table, tid);
        p += 8;
        res = realloc(res, (nres + cnt) * sizeof *res);
        for (unsigned i = 0; i < cnt; i++, p += 12) {
            W16Res *r = &res[nres++];
            r->obj.kind = K_RSRC;
            r->type = type;
            r->name = res_name(table, rd16(p + 6));
            size_t off = (size_t)rd16(p) << shift, len = (size_t)rd16(p + 2) << shift;
            if (off + len > exe_size)
                len = off < exe_size ? exe_size - off : 0;
            r->data = exe + off;
            r->size = len;
        }
    }
}

const W16Res *w16_resource(const char *type, const char *name)
{
    for (int i = 0; i < nres; i++)
        if (strcasecmp(res[i].type, type) == 0 && strcasecmp(res[i].name, name) == 0)
            return &res[i];
    return NULL;
}

int w16_resource_count(void) { return nres; }
const W16Res *w16_resource_at(int i) { return &res[i]; }

/* a resource name: a string, or MAKEINTRESOURCE(n) */
static void res_key(LPCSTR s, char *buf, size_t size)
{
    if ((uintptr_t)s < 0x10000)
        snprintf(buf, size, "#%u", (unsigned)(uintptr_t)s);
    else
        snprintf(buf, size, "%s", s);
}

HRSRC FindResource(HINSTANCE inst, LPCSTR name, LPCSTR type)
{
    (void)inst;
    char n[64], t[64];
    res_key(name, n, sizeof n);
    res_key(type, t, sizeof t);
    return (HRSRC)w16_resource(t, n);
}

HGLOBAL LoadResource(HINSTANCE inst, HRSRC r)
{
    (void)inst;
    return (HGLOBAL)r;
}

void *LockResource(HGLOBAL r)
{
    const W16Res *x = (const W16Res *)r;
    return x && x->obj.kind == K_RSRC ? (void *)x->data : NULL;
}

BOOL FreeResource(HGLOBAL r) { (void)r; return FALSE; }

/* --- the rest of KERNEL ----------------------------------------------------------------------- */

void FatalExit(int code) { plat_fatal("FatalExit(%d)", code); }
void FatalAppExit(UINT action, LPCSTR msg) { (void)action; plat_fatal("%s", msg); }
DWORD GetVersion(void) { return 0x0a03; }          /* Windows 3.10 (MS-DOS 0 in the high word) */
DWORD GetWinFlags(void) { return WF_PMODE | WF_ENHANCED | WF_CPU486 | WF_80x87; }
LPSTR GetDOSEnvironment(void) { static char env[] = "\0"; return env; }
BOOL WaitEvent(HANDLE task) { (void)task; return TRUE; }

/* The game is given DOS paths, as on Windows 3.1, not the host's: it cuts MICRO1.EXE's path at
 * the first '.' to name MICRO1.INI, and splits both paths into 128-byte buffers, so a folder with a
 * '.' in its name (./gamefiles, ~/my.games) or a long one would break it. Every file the game opens
 * is found by its name alone (resolve()), so the folders here never matter. */
UINT GetWindowsDirectory(LPSTR buf, UINT size)
{
    snprintf(buf, size, "C:\\WINDOWS");
    return (UINT)strlen(buf);
}

int GetModuleFileName(HINSTANCE inst, LPSTR buf, int size)
{
    (void)inst;
    snprintf(buf, size, "C:\\MICROMAN\\MICRO1.EXE");
    return (int)strlen(buf);
}

FARPROC MakeProcInstance(FARPROC proc, HINSTANCE inst) { (void)inst; return proc; }
void FreeProcInstance(FARPROC proc) { (void)proc; }

/* Microsoft C's rand(): seed * 214013 + 2531011, bits 16-30 */
static uint32_t ms_seed = 1;
void ms_srand(unsigned seed) { ms_seed = seed; }
int ms_rand(void)
{
    ms_seed = ms_seed * 214013u + 2531011u;
    return (int)((ms_seed >> 16) & 0x7fff);
}

void w16_kernel_init(const char *gdir, const char *sdir)
{
    snprintf(game_dir, sizeof game_dir, "%s", gdir && *gdir ? gdir : ".");
    snprintf(save_dir, sizeof save_dir, "%s", sdir && *sdir ? sdir : game_dir);
    load_resources();
}

/* --- save states (state.c) -------------------------------------------------------------------- */

void w16_kernel_state_save(StateOut *o)
{
    uint64_t top = arena_top;
    state_put(o, &ms_seed, sizeof ms_seed);
    state_put(o, &top, sizeof top);
    state_put(o, arena, arena_top);
}

void w16_kernel_state_load(StateIn *in)
{
    uint64_t top = 0;
    uint32_t seed = 0;
    state_get(in, &seed, sizeof seed);
    state_get(in, &top, sizeof top);
    const void *bytes = top <= ARENA_CAP ? state_peek(in, (size_t)top) : NULL;
    if (!bytes)
        in->bad = 1;
    if (in->bad || in->dry)
        return;
    ms_seed = seed;
    w16_arena_restore(bytes, (size_t)top);
}

/* where a state's pointers may point besides the arena and the program: the EXE and its resource
 * table */
int w16_kernel_object_range(int i, const void **base, size_t *size)
{
    switch (i) {
    case 0: *base = exe; *size = exe_size; return 1;
    case 1: *base = res; *size = (size_t)nres * sizeof *res; return 1;
    }
    return 0;
}
