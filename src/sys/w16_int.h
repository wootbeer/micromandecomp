/* w16_int.h: what the parts of the Windows 3.1 layer share. Not for the game's code. */
#ifndef W16_INT_H
#define W16_INT_H

#include "win16.h"
#include <stdio.h>
#include <string.h>

/* what POSIX and Windows spell differently */
#ifdef _MSC_VER
#define strcasecmp _stricmp
#define strncasecmp _strnicmp
#define strdup _strdup
#else
#include <strings.h>
#endif

/* every handle points at one of these */
enum w16_kind {
    K_NONE, K_GLOBAL, K_LOCAL, K_WINDOW, K_DC, K_PALETTE, K_MENU, K_ICON, K_CURSOR, K_ACCEL,
    K_RSRC, K_RESDATA, K_INSTANCE, K_MIXER
};

struct w16_object {
    enum w16_kind kind;
};

/* --- kernel: memory, files, resources (w16_kernel.c) --- */

typedef struct {
    struct w16_object obj;
    size_t size;
    int locks;
    unsigned char *data;
} W16Mem;

typedef struct {
    struct w16_object obj;
    const char *type;           /* "WAVE", "DIALOG", ... or the numbered types' names */
    const char *name;
    const unsigned char *data;
    size_t size;
} W16Res;

/* the arena: what the game allocates (see w16_kernel.c); zeroed */
void *w16_alloc(size_t bytes);
void *w16_realloc(void *p, size_t bytes);
void w16_free(void *p);
int w16_in_arena(const void *p);
size_t w16_arena_used(void);
size_t w16_arena_peak(void);
const void *w16_arena_bytes(void);
void w16_arena_restore(const void *bytes, size_t used);

void w16_kernel_init(const char *game_dir, const char *save_dir);
const char *w16_game_dir(void);
const char *w16_save_dir(void);
/* a game file by name in any letter case: the full path in buf, or 0 */
int w16_find_file(const char *name, char *buf, size_t size);
FILE *w16_fopen_game(const char *name, const char *mode);
/* the EXE's resources: by type name and name ("#123" for numbered ones), or NULL */
const W16Res *w16_resource(const char *type, const char *name);
int w16_resource_count(void);
const W16Res *w16_resource_at(int i);

/* settings files (the game's micro1.ini and the port's own) */
int w16_ini_get(const char *file, const char *section, const char *key, char *out, size_t size);
void w16_ini_set(const char *file, const char *section, const char *key, const char *value);

/* --- user: windows, messages, drawing (w16_user.c) --- */

typedef struct W16Window W16Window;

void w16_user_init(void);
void w16_post(HWND w, UINT msg, WPARAM wp, LPARAM lp);
/* the window the game draws in; its client area in pixels */
W16Window *w16_main_window(void);
void w16_client_size(int *w, int *h);
/* the screen: system-palette indices, w16_client_size() big */
uint8_t *w16_screen(void);
const PALETTEENTRY *w16_system_palette(void);
void w16_screen_dirty(void);

/* --- sound and music (w16_sound.c) --- */

void w16_sound_init(void);
void w16_sound_quit(void);
void w16_music_poll(void);      /* end-of-song notifications, from the message loop */

/* --- the platform (platform.c) --- */

/* SDL events into messages; presents the screen; returns 0 when the program should quit */
int plat_pump(void);
void plat_present(void);
uint32_t plat_ticks(void);
void plat_wait(uint32_t ms);
void plat_log(const char *fmt, ...);
void plat_fatal(const char *fmt, ...);
void plat_exit_now(void);
int w16_game_ready(void);       /* the game has reached its message loop */
const char *plat_version(void);
void plat_open_url(const char *url);           /* the window was closed before the game was running: quit */
/* the port's interface over the game: menus, dialogs, message boxes (ui.c) */
int ui_active(void);
int ui_modal(void);

#endif
