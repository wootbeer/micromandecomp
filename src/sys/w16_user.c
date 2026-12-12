/* w16_user.c: USER and GDI for the port: windows and their messages, timers, the keyboard, device
 * contexts, palettes and 8-bit DIBs drawn on a palette screen, the way Windows 3.1 did it on a
 * 256-colour display. */
#include "w16_int.h"
#include "state.h"
#include "ui.h"

#include <stdlib.h>
#include <string.h>

/* --- the screen: a 256-colour display ----------------------------------------------------------- */

/* Windows 3.1's 20 static colours, system palette entries 0-9 and 246-255 */
static const PALETTEENTRY static_colors[20] = {
    {0, 0, 0, 0}, {128, 0, 0, 0}, {0, 128, 0, 0}, {128, 128, 0, 0}, {0, 0, 128, 0},
    {128, 0, 128, 0}, {0, 128, 128, 0}, {192, 192, 192, 0}, {192, 220, 192, 0}, {166, 202, 240, 0},
    {255, 251, 240, 0}, {160, 160, 164, 0}, {128, 128, 128, 0}, {255, 0, 0, 0}, {0, 255, 0, 0},
    {255, 255, 0, 0}, {0, 0, 255, 0}, {255, 0, 255, 0}, {0, 255, 255, 0}, {255, 255, 255, 0},
};

static PALETTEENTRY syspal[256];
static int erase_pending;     /* WM_PAINT clears the client area with the class brush first */
static int syspal_nostatic;
static uint8_t *screen;
static int screen_w, screen_h;
static int screen_dirty;

const PALETTEENTRY *w16_system_palette(void) { return syspal; }
uint8_t *w16_screen(void) { return screen; }
void w16_screen_dirty(void) { screen_dirty = 1; }
void w16_client_size(int *w, int *h) { *w = screen_w; *h = screen_h; }

static void reset_system_palette(void)
{
    for (int i = 0; i < 256; i++)
        syspal[i] = (PALETTEENTRY){0, 0, 0, 0};
    for (int i = 0; i < 10; i++) {
        syspal[i] = static_colors[i];
        syspal[246 + i] = static_colors[10 + i];
    }
}

/* the frame and caption Windows put round the client area; the game sizes its window by them */
#define FRAME 4
#define CAPTION 20
#define MENUBAR 18
#define SCREEN_W 640
#define SCREEN_H 480

/* --- objects ---------------------------------------------------------------------------------- */

typedef struct {
    struct w16_object obj;
    int n;
    PALETTEENTRY e[256];
    uint8_t map[256];           /* logical index -> system palette index, after RealizePalette */
} W16Palette;

typedef struct {
    struct w16_object obj;
    W16Window *win;
    W16Palette *pal;
    int mapmode;
} W16DC;

typedef struct {
    char name[64];
    WNDCLASS wc;
} W16Class;

struct W16Window {
    struct w16_object obj;
    WNDPROC proc;
    char cls[64];
    char title[128];
    int x, y, w, h;
    HMENU menu;
    int visible;
    int alive;
    HDC owndc;                  /* CS_OWNDC: the window's one DC, kept for its life */
};

static W16Class classes[8];
static int nclasses;
static W16Window *windows[8];
static int nwindows;
static W16Window *main_win;
static W16Palette default_pal;
static HWND focus;

W16Window *w16_main_window(void) { return main_win; }

static int is_window(HWND h)
{
    for (int i = 0; i < nwindows; i++)
        if ((HWND)windows[i] == h && windows[i]->alive)
            return 1;
    return 0;
}

/* --- messages and timers ---------------------------------------------------------------------- */

#define QSIZE 256
static MSG queue[QSIZE];
static int qhead, qcount;
static int quit_posted, quit_code;
static int close_posted;        /* the player asked to quit: WM_CLOSE went to the main window */
static int running;             /* the game has got to its message loop */
static int close_wanted;        /* the player asked to quit (maybe before the main window exists) */
static int paint_pending;

typedef struct {
    HWND w;
    UINT id;
    uint32_t interval, next;
    TIMERPROC proc;
    int used;
} Timer;
static Timer timers[8];
static Timer gtimer;            /* MICRO1.DLL's multimedia timer */
static uint32_t ticks_done;     /* timer messages handed to the game, for save states */

/* The game's clock: the timers and GetTickCount run on it. It runs at the real clock's rate times
 * the speed (fast-forward), and stands still at speed 0 (while rewinding). */
static uint32_t clock_last, clock_now, clock_frac;
static int clock_speed = 100, clock_started;
static uint32_t last_present;

uint32_t w16_clock(void)
{
    uint32_t real = plat_ticks();
    if (!clock_started) {
        clock_started = 1;
        clock_last = clock_now = real;
    }
    uint64_t t = (uint64_t)(real - clock_last) * (uint32_t)clock_speed + clock_frac;
    clock_last = real;
    clock_now += (uint32_t)(t / 100);
    clock_frac = (uint32_t)(t % 100);
    return clock_now;
}

void w16_set_speed(int percent)
{
    w16_clock();
    clock_speed = percent < 0 ? 0 : percent;
}

int w16_speed(void) { return clock_speed; }
uint32_t w16_ticks_done(void) { return ticks_done; }

void w16_post(HWND w, UINT msg, WPARAM wp, LPARAM lp)
{
    if (qcount == QSIZE)
        return;
    MSG *m = &queue[(qhead + qcount++) % QSIZE];
    m->hwnd = w;
    m->message = msg;
    m->wParam = wp;
    m->lParam = lp;
    m->time = w16_clock();
    m->pt.x = m->pt.y = 0;
}

static int timer_queued(HWND w, UINT id)
{
    for (int i = 0; i < qcount; i++) {
        MSG *m = &queue[(qhead + i) % QSIZE];
        if (m->message == WM_TIMER && m->hwnd == w && m->wParam == id)
            return 1;
    }
    return 0;
}

/* Due timers post WM_TIMER. A late timer posts one message, not one per missed tick (Windows'
 * SetTimer coalesces the same way; the multimedia timer did not, but on a machine fast enough to
 * keep up the difference never shows, and after a pause it keeps the game from racing to catch
 * up). Returns how long until the next one is due. */
static uint32_t run_timers(void)
{
    uint32_t now = w16_clock(), wait = 50;
    Timer *all[9];
    int n = 0;
    for (int i = 0; i < 8; i++)
        if (timers[i].used)
            all[n++] = &timers[i];
    if (gtimer.used)
        all[n++] = &gtimer;
    for (int i = 0; i < n; i++) {
        Timer *t = all[i];
        if ((int32_t)(now - t->next) >= 0) {
            if (!timer_queued(t->w, t->id))
                w16_post(t->w, WM_TIMER, t->id, (LPARAM)(intptr_t)0);
            t->next += t->interval;
            if ((int32_t)(now - t->next) >= 0)
                t->next = now + t->interval;
        }
        uint32_t left = t->next - now;
        if ((int32_t)left < 0)
            left = 0;
        if (left < wait)
            wait = left;
    }
    return wait;
}

UINT SetTimer(HWND w, UINT id, UINT ms, TIMERPROC proc)
{
    for (int i = 0; i < 8; i++) {
        if (timers[i].used && timers[i].w == w && timers[i].id == id) {
            timers[i].interval = ms ? ms : 1;
            timers[i].next = w16_clock() + timers[i].interval;
            timers[i].proc = proc;
            return id;
        }
    }
    for (int i = 0; i < 8; i++) {
        if (!timers[i].used) {
            timers[i] = (Timer){w, id, ms ? ms : 1, w16_clock() + (ms ? ms : 1), proc, 1};
            return id;
        }
    }
    return 0;
}

BOOL KillTimer(HWND w, UINT id)
{
    for (int i = 0; i < 8; i++) {
        if (timers[i].used && timers[i].w == w && timers[i].id == id) {
            timers[i].used = 0;
            /* a WM_TIMER already in the queue stays, as on Windows */
            return TRUE;
        }
    }
    return FALSE;
}

/* GTIMER: the period is kept within what the timer device can do (1 ms to 1000 ms here) */
BOOL TIMER_EXIST(void) { return TRUE; }
UINT TIMER_GETMIN(void) { return 1; }
UINT TIMER_GETMAX(void) { return 1000; }
BOOL TIMER_INIT(UINT ms, UINT resolution, HWND w)
{
    (void)resolution;
    if (ms < 1)
        ms = 1;
    if (ms > 1000)
        ms = 1000;
    gtimer = (Timer){w, 0, ms, w16_clock() + ms, NULL, 1};
    return TRUE;
}
void TIMER_DONE(void) { gtimer.used = 0; }

DWORD GetTickCount(void) { return w16_clock(); }

/* The window was closed (or the system asked to quit): WM_CLOSE goes to the main window once, even
 * from a dialog's loop, as the game's WM_CLOSE frees everything and cannot run twice. */
static void post_close(void)
{
    close_wanted = 1;
    if (!running)
        plat_exit_now();        /* still starting (its WM_CREATE dialogs): its WM_CLOSE would free
                                 * what is not there yet, and there is nothing to keep */
    if (main_win && !quit_posted && !close_posted) {
        close_posted = 1;
        w16_post((HWND)main_win, WM_CLOSE, 0, 0);
    }
}

/* One message, waiting for it if there is none: queued messages first, then WM_PAINT, then timers,
 * as Windows orders them. */
static void next_message(MSG *msg, int top)
{
    for (;;) {
        if (top)
            state_safe_point();     /* save states, rewinding: between the game's messages */
        if (!plat_pump())
            post_close();
        w16_music_poll();
        uint32_t wait = run_timers();
        if (qcount) {
            *msg = queue[qhead];
            qhead = (qhead + 1) % QSIZE;
            qcount--;
            return;
        }
        if (quit_posted) {
            memset(msg, 0, sizeof *msg);
            msg->message = WM_QUIT;
            msg->wParam = (WPARAM)quit_code;
            return;
        }
        if (paint_pending && main_win) {
            paint_pending = 0;
            memset(msg, 0, sizeof *msg);
            msg->hwnd = (HWND)main_win;
            msg->message = WM_PAINT;
            return;
        }
        /* fast-forward: no more pictures than the screen shows (the game runs between them) */
        if ((screen_dirty || ui_active()) &&
            (clock_speed <= 100 || plat_ticks() - last_present >= 16)) {
            plat_present();
            last_present = plat_ticks();
            screen_dirty = 0;
        }
        if (clock_speed > 100)
            wait = wait * 100 / (uint32_t)clock_speed;
        plat_wait(wait > 16 ? 16 : wait);
    }
}

BOOL GetMessage(MSG *msg, HWND w, UINT first, UINT last)
{
    (void)w;
    (void)first;
    (void)last;
    running = 1;
    next_message(msg, 1);
    return msg->message != WM_QUIT;
}

/* the game has finished starting (its WM_CREATE, with its dialogs) and reached its message loop */
int w16_game_ready(void) { return running; }

/* the player closed the window, or the game is quitting: a dialog or message box ends (as with
 * Cancel), as it would not otherwise ever be answered */
int w16_close_wanted(void)
{
    if (close_wanted && !running)
        plat_exit_now();        /* still starting (a message box about missing files): nothing to keep */
    return close_wanted || quit_posted;
}

/* for modal loops (dialogs, message boxes): handles what is waiting, without blocking */
void w16_pump_once(void)
{
    MSG m;
    if (qcount == 0 && !paint_pending) {
        if (!plat_pump())
            post_close();
        w16_music_poll();
        run_timers();
        if (qcount == 0) {
            plat_present();
            plat_wait(8);
            return;
        }
    }
    next_message(&m, 0);
    if (m.message == WM_QUIT) {
        quit_posted = 1;
        return;
    }
    DispatchMessage(&m);
}

BOOL PostMessage(HWND w, UINT msg, WPARAM wp, LPARAM lp)
{
    w16_post(w, msg, wp, lp);
    return TRUE;
}

LRESULT SendMessage(HWND w, UINT msg, WPARAM wp, LPARAM lp)
{
    W16Window *win = (W16Window *)w;
    if (ui_is_dialog(w))
        return ui_dialog_message(w, msg, wp, lp);
    if (!is_window(w) || !win->proc)
        return 0;
    return win->proc(w, msg, wp, lp);
}

BOOL TranslateMessage(const MSG *msg)
{
    if (msg->message == WM_KEYDOWN) {
        int ch = ui_key_char((int)msg->wParam);
        if (ch)
            w16_post(msg->hwnd, WM_CHAR, (WPARAM)ch, msg->lParam);
    }
    return TRUE;
}

LONG DispatchMessage(const MSG *msg)
{
    if (msg->message == WM_TIMER)
        ticks_done++;           /* a tick of the game: save states take one after it */
    if (msg->message == WM_TIMER && msg->lParam) {
        ((TIMERPROC)(intptr_t)msg->lParam)(msg->hwnd, WM_TIMER, msg->wParam, w16_clock());
        return 0;
    }
    if (msg->message == WM_TIMER) {
        for (int i = 0; i < 8; i++) {
            if (timers[i].used && timers[i].w == msg->hwnd && timers[i].id == msg->wParam &&
                timers[i].proc) {
                timers[i].proc(msg->hwnd, WM_TIMER, msg->wParam, w16_clock());
                return 0;
            }
        }
    }
    return (LONG)SendMessage(msg->hwnd, msg->message, msg->wParam, msg->lParam);
}

void PostQuitMessage(int code)
{
    quit_posted = 1;
    quit_code = code;
}

LRESULT DefWindowProc(HWND w, UINT msg, WPARAM wp, LPARAM lp)
{
    (void)wp;
    (void)lp;
    switch (msg) {
    case WM_CLOSE:
        DestroyWindow(w);
        return 0;
    case WM_ERASEBKGND:
        return 1;
    case WM_QUERYENDSESSION:
        return 1;
    }
    return 0;
}

/* --- windows ---------------------------------------------------------------------------------- */

BOOL InitApp(HINSTANCE inst) { (void)inst; return TRUE; }

BOOL RegisterClass(const WNDCLASS *wc)
{
    if (nclasses == 8)
        return FALSE;
    W16Class *c = &classes[nclasses++];
    c->wc = *wc;
    snprintf(c->name, sizeof c->name, "%s", wc->lpszClassName);
    return TRUE;
}

HWND FindWindow(LPCSTR cls, LPCSTR title)
{
    (void)title;
    for (int i = 0; i < nwindows; i++)
        if (windows[i]->alive && cls && strcmp(windows[i]->cls, cls) == 0)
            return (HWND)windows[i];
    return NULL;
}

HWND CreateWindow(LPCSTR cls, LPCSTR title, DWORD style, int x, int y, int w, int h, HWND parent,
                  HMENU menu, HINSTANCE inst, void *param)
{
    (void)style;
    (void)parent;
    (void)inst;
    (void)param;
    W16Class *c = NULL;
    for (int i = 0; i < nclasses; i++)
        if (strcmp(classes[i].name, cls) == 0)
            c = &classes[i];
    if (!c || nwindows == 8)
        return NULL;
    W16Window *win = calloc(1, sizeof *win);
    win->obj.kind = K_WINDOW;
    win->proc = c->wc.lpfnWndProc;
    snprintf(win->cls, sizeof win->cls, "%s", cls);
    snprintf(win->title, sizeof win->title, "%s", title ? title : "");
    win->x = x == CW_USEDEFAULT ? 0 : x;
    win->y = y == CW_USEDEFAULT ? 0 : y;
    win->w = w == CW_USEDEFAULT ? SCREEN_W : w;
    win->h = h == CW_USEDEFAULT ? SCREEN_H : h;
    win->menu = menu ? menu : (c->wc.lpszMenuName ? ui_load_menu(c->wc.lpszMenuName) : NULL);
    win->alive = 1;
    windows[nwindows++] = win;
    if (!main_win) {
        main_win = win;
        focus = (HWND)win;
        /* the client area: the window less its frame, caption and menu bar */
        screen_w = win->w - 2 * FRAME;
        screen_h = win->h - 2 * FRAME - CAPTION - (win->menu ? MENUBAR : 0);
        if (screen_w < 64)
            screen_w = SCREEN_W - 2 * FRAME;
        if (screen_h < 64)
            screen_h = SCREEN_H - 2 * FRAME - CAPTION - MENUBAR;
        free(screen);
        screen = calloc(1, (size_t)screen_w * screen_h);
        erase_pending = 1;
        plat_log("window \"%s\": %dx%d, client area %dx%d", win->title, win->w, win->h, screen_w,
                 screen_h);
    }
    if (win->proc)
        win->proc((HWND)win, WM_CREATE, 0, 0);
    return (HWND)win;
}

BOOL ShowWindow(HWND w, int cmd)
{
    W16Window *win = (W16Window *)w;
    if (!is_window(w))
        return FALSE;
    int was = win->visible;
    win->visible = cmd != SW_HIDE;
    if (win->visible)
        paint_pending = 1;
    return was;
}

BOOL DestroyWindow(HWND w)
{
    W16Window *win = (W16Window *)w;
    if (!is_window(w))
        return FALSE;
    if (win->proc)
        win->proc(w, WM_DESTROY, 0, 0);
    win->alive = 0;
    for (int i = 0; i < 8; i++)
        if (timers[i].used && timers[i].w == w)
            timers[i].used = 0;
    return TRUE;
}

HWND SetActiveWindow(HWND w) { return w; }
HWND SetFocus(HWND w)
{
    HWND old = focus;
    if (ui_is_dialog(w))
        ui_focus(w);
    else
        focus = w;
    return old;
}
HWND GetFocus(void) { return focus; }
HWND GetDesktopWindow(void) { static struct w16_object desk = {K_WINDOW}; return (HWND)&desk; }

void InvalidateRect(HWND w, const RECT *r, BOOL erase)
{
    (void)r;
    if (erase)
        erase_pending = 1;
    if (w == (HWND)main_win || w == NULL)
        paint_pending = 1;
}

/* the system-palette index of a class's background brush ((HBRUSH)(COLOR_x + 1)), as Windows 3.1's
 * default colours */
static int brush_index(HBRUSH b)
{
    switch ((uintptr_t)b) {
    case COLOR_APPWORKSPACE + 1:
    case 5 + 1:                 /* COLOR_WINDOW */
        return 255;             /* white */
    case 15 + 1:                /* COLOR_BTNFACE */
        return 7;               /* light grey */
    case 1 + 1:                 /* COLOR_BACKGROUND */
        return 248;             /* dark grey */
    default:
        return 0;
    }
}

HDC BeginPaint(HWND w, PAINTSTRUCT *ps)
{
    W16Window *win = is_window(w) ? (W16Window *)w : NULL;
    if (erase_pending && win && win == main_win && screen) {
        int bg = 0;
        for (int i = 0; i < nclasses; i++)
            if (!strcasecmp(classes[i].name, win->cls))
                bg = brush_index(classes[i].wc.hbrBackground);
        memset(screen, bg, (size_t)screen_w * screen_h);
        screen_dirty = 1;
    }
    erase_pending = 0;
    memset(ps, 0, sizeof *ps);
    ps->hdc = GetDC(w);
    ps->rcPaint.right = (int16_t)screen_w;
    ps->rcPaint.bottom = (int16_t)screen_h;
    paint_pending = 0;
    return ps->hdc;
}

void EndPaint(HWND w, const PAINTSTRUCT *ps) { ReleaseDC(w, ps->hdc); }

void SetRect(RECT *r, int left, int top, int right, int bottom)
{
    r->left = (int16_t)left;
    r->top = (int16_t)top;
    r->right = (int16_t)right;
    r->bottom = (int16_t)bottom;
}

int GetSystemMetrics(int index)
{
    switch (index) {
    case SM_CXSCREEN: return SCREEN_W;
    case SM_CYSCREEN: return SCREEN_H;
    case SM_CXFRAME:
    case SM_CYFRAME: return FRAME;
    case SM_CYCAPTION: return CAPTION;
    case SM_CYMENU: return MENUBAR;
    }
    return 0;
}

void GetCursorPos(POINT *pt)
{
    pt->x = 320;
    pt->y = 240;
}

int MessageBox(HWND owner, LPCSTR text, LPCSTR caption, UINT type)
{
    (void)owner;
    return ui_message_box(text, caption, type);
}

int DrawText(HDC dc, LPCSTR text, int len, RECT *r, UINT fmt)
{
    (void)dc;
    (void)len;
    (void)r;
    (void)fmt;
    ui_status_text(text);
    return 16;
}

/* --- menus ------------------------------------------------------------------------------------ */

HMENU GetMenu(HWND w)
{
    return is_window(w) ? ((W16Window *)w)->menu : NULL;
}

void DrawMenuBar(HWND w) { (void)w; }

/* --- the keyboard ----------------------------------------------------------------------------- */

static uint8_t key_down[256], key_pressed[256];

/* from the platform: a key went down or up (virtual key code) */
void w16_key(int vk, int down)
{
    if (vk <= 0 || vk > 255)
        return;
    if (down) {
        if (!key_down[vk])
            key_pressed[vk] = 1;
        key_down[vk] = 1;
    } else {
        key_down[vk] = 0;
    }
    if (ui_active())
        return;
    if (main_win)
        w16_post(focus ? focus : (HWND)main_win, down ? WM_KEYDOWN : WM_KEYUP, (WPARAM)vk,
                 down ? 1 : (LPARAM)0xC0000001L);
}

int w16_key_is_down(int vk) { return vk > 0 && vk < 256 && key_down[vk]; }

void w16_keys_release_all(void)
{
    for (int i = 0; i < 256; i++)
        key_down[i] = 0;
}

int16_t GetAsyncKeyState(int vk)
{
    if (vk <= 0 || vk > 255 || ui_active())
        return 0;
    int16_t r = (int16_t)((key_down[vk] ? 0x8000 : 0) | key_pressed[vk]);
    key_pressed[vk] = 0;
    return r;
}

/* Accelerators: the ACCELERATOR resource, entries of flags (byte), key, command. ASCII entries
 * match WM_CHAR, VIRTKEY ones (flag 1) WM_KEYDOWN with the shift and control flags (4, 8). */
typedef struct {
    struct w16_object obj;
    const uint8_t *data;
    int n;
} W16Accel;

HACCEL LoadAccelerators(HINSTANCE inst, LPCSTR name)
{
    (void)inst;
    const W16Res *r = w16_resource("ACCELERATOR", name);
    if (!r)
        return NULL;
    W16Accel *a = calloc(1, sizeof *a);
    a->obj.kind = K_ACCEL;
    a->data = r->data;
    for (a->n = 0; (size_t)(a->n + 1) * 5 <= r->size; a->n++)
        if (r->data[a->n * 5] & 0x80) {
            a->n++;
            break;
        }
    return (HACCEL)a;
}

int TranslateAccelerator(HWND w, HACCEL acc, MSG *msg)
{
    W16Accel *a = (W16Accel *)acc;
    if (!a || (msg->message != WM_KEYDOWN && msg->message != WM_CHAR))
        return 0;
    for (int i = 0; i < a->n; i++) {
        const uint8_t *e = a->data + i * 5;
        int flags = e[0], key = e[1] | e[2] << 8, cmd = e[3] | e[4] << 8;
        if (flags & 1) {
            if (msg->message != WM_KEYDOWN || (int)msg->wParam != key)
                continue;
            if (!!(flags & 4) != !!key_down[VK_SHIFT] || !!(flags & 8) != !!key_down[VK_CONTROL])
                continue;
        } else if (msg->message != WM_CHAR || (int)msg->wParam != key) {
            continue;
        }
        SendMessage(w, WM_COMMAND, (WPARAM)cmd, MAKELONG(0, 1));
        return 1;
    }
    return 0;
}

HCURSOR LoadCursor(HINSTANCE inst, LPCSTR name)
{
    (void)inst;
    (void)name;
    static struct w16_object c = {K_CURSOR};
    return (HCURSOR)&c;
}

HICON LoadIcon(HINSTANCE inst, LPCSTR name)
{
    (void)inst;
    (void)name;
    static struct w16_object i = {K_ICON};
    return (HICON)&i;
}

/* --- device contexts and palettes ------------------------------------------------------------- */

static int class_style(const char *name)
{
    for (int i = 0; i < nclasses; i++)
        if (!strcasecmp(classes[i].name, name))
            return classes[i].wc.style;
    return 0;
}

HDC GetDC(HWND w)
{
    W16Window *win = is_window(w) ? (W16Window *)w : NULL;
    if (win && win->owndc)
        return win->owndc;
    W16DC *dc = w16_alloc(sizeof *dc);    /* in the arena: part of a save state */
    dc->obj.kind = K_DC;
    dc->win = is_window(w) ? (W16Window *)w : NULL;
    dc->pal = &default_pal;
    dc->mapmode = MM_TEXT;
    if (win && (class_style(win->cls) & CS_OWNDC))
        win->owndc = (HDC)dc;
    return (HDC)dc;
}

int ReleaseDC(HWND w, HDC h)
{
    (void)w;
    W16DC *dc = (W16DC *)h;
    if (dc && dc->win && dc->win->owndc == h)
        return 1;               /* a window's own DC is never released */
    if (dc && dc->obj.kind == K_DC) {
        dc->obj.kind = K_NONE;
        w16_free(dc);
        return 1;
    }
    return 0;
}

int SetMapMode(HDC h, int mode)
{
    W16DC *dc = (W16DC *)h;
    int old = MM_TEXT;
    if (dc && dc->obj.kind == K_DC) {
        old = dc->mapmode;
        dc->mapmode = mode;
    }
    return old;
}

int GetDeviceCaps(HDC dc, int index)
{
    (void)dc;
    switch (index) {
    case HORZRES: return SCREEN_W;
    case VERTRES: return SCREEN_H;
    case BITSPIXEL: return 8;
    case PLANES: return 1;
    case NUMCOLORS: return 20;
    case RASTERCAPS: return RC_PALETTE | 0x0001 | 0x0008 | 0x0200 | 0x0800;
    case SIZEPALETTE: return 256;
    case NUMRESERVED: return syspal_nostatic ? 2 : 20;
    case COLORRES: return 18;
    }
    return 0;
}

BOOL GetTextMetrics(HDC dc, TEXTMETRIC *tm)
{
    (void)dc;
    memset(tm, 0, sizeof *tm);
    tm->tmHeight = 16;
    tm->tmAscent = 13;
    tm->tmDescent = 3;
    tm->tmExternalLeading = 0;
    tm->tmAveCharWidth = 7;
    tm->tmMaxCharWidth = 14;
    tm->tmWeight = 700;
    return TRUE;
}

static int nearest_index(const PALETTEENTRY *e, int n, int r, int g, int b)
{
    int best = 0, bestd = 0x7fffffff;
    for (int i = 0; i < n; i++) {
        int dr = e[i].peRed - r, dg = e[i].peGreen - g, db = e[i].peBlue - b;
        int d = dr * dr + dg * dg + db * db;
        if (d < bestd) {
            bestd = d;
            best = i;
        }
    }
    return best;
}

static void palette_identity_map(W16Palette *p)
{
    for (int i = 0; i < 256; i++)
        p->map[i] = (uint8_t)i;
}

HPALETTE CreatePalette(const LOGPALETTE *lp)
{
    W16Palette *p = w16_alloc(sizeof *p);
    p->obj.kind = K_PALETTE;
    p->n = lp->palNumEntries > 256 ? 256 : lp->palNumEntries;
    memcpy(p->e, lp->palPalEntry, p->n * sizeof(PALETTEENTRY));
    palette_identity_map(p);
    return (HPALETTE)p;
}

BOOL DeleteObject(HGDIOBJ obj)
{
    struct w16_object *o = (struct w16_object *)obj;
    if (!o || (W16Palette *)o == &default_pal)
        return FALSE;
    if (o->kind == K_PALETTE) {
        o->kind = K_NONE;
        w16_free(o);
        return TRUE;
    }
    return FALSE;
}

UINT GetPaletteEntries(HPALETTE h, UINT start, UINT count, PALETTEENTRY *out)
{
    W16Palette *p = (W16Palette *)h;
    if (!p || p->obj.kind != K_PALETTE)
        return 0;
    UINT n = 0;
    for (; n < count && start + n < (UINT)p->n; n++)
        out[n] = p->e[start + n];
    return n;
}

UINT GetNearestPaletteIndex(HPALETTE h, DWORD rgb)
{
    W16Palette *p = (W16Palette *)h;
    if (!p || p->obj.kind != K_PALETTE || p->n == 0)
        return 0;
    return (UINT)nearest_index(p->e, p->n, rgb & 0xff, (rgb >> 8) & 0xff, (rgb >> 16) & 0xff);
}

UINT GetSystemPaletteUse(HDC dc)
{
    (void)dc;
    return syspal_nostatic ? SYSPAL_NOSTATIC : SYSPAL_STATIC;
}

UINT GetSystemPaletteEntries(HDC dc, UINT start, UINT count, PALETTEENTRY *out)
{
    (void)dc;
    UINT n = 0;
    for (; n < count && start + n < 256; n++)
        out[n] = syspal[start + n];
    return n;
}

HPALETTE SelectPalette(HDC h, HPALETTE pal, BOOL background)
{
    (void)background;
    W16DC *dc = (W16DC *)h;
    if (!dc || dc->obj.kind != K_DC)
        return NULL;
    W16Palette *old = dc->pal;
    dc->pal = pal ? (W16Palette *)pal : &default_pal;
    return (HPALETTE)old;
}

/* The palette goes into the system palette as an identity palette: entry i at system index i,
 * except that entries over the 20 static colours map to the nearest static colour (unless the
 * palette is the whole 256: then the statics are taken over, as SYSPAL_NOSTATIC would). Screen
 * pixels are system indices, so this recolours what is already on the screen, as on a real
 * 256-colour display. */
UINT RealizePalette(HDC h)
{
    W16DC *dc = (W16DC *)h;
    if (!dc || dc->obj.kind != K_DC || !dc->pal || dc->pal == &default_pal)
        return 0;
    W16Palette *p = dc->pal;
    UINT changed = 0;
    for (int i = 0; i < p->n; i++) {
        int is_static = i < 10 || i >= 246;
        if (is_static && !syspal_nostatic) {
            p->map[i] = (uint8_t)nearest_index(syspal, 256, p->e[i].peRed, p->e[i].peGreen,
                                               p->e[i].peBlue);
            /* the static colour itself if it matches exactly */
            if (memcmp(&syspal[i], &p->e[i], 3) == 0)
                p->map[i] = (uint8_t)i;
            continue;
        }
        if (memcmp(&syspal[i], &p->e[i], 3) != 0)
            changed++;
        syspal[i] = p->e[i];
        syspal[i].peFlags = 0;
        p->map[i] = (uint8_t)i;
    }
    if (changed)
        screen_dirty = 1;
    return changed;
}

/* Bottom-up 8-bit DIB scan lines [startscan, startscan + numscans) in bits; the source rectangle's
 * lower-left corner is (srcx, srcy) counted from the DIB's bottom row; DIB_PAL_COLORS: each pixel is
 * an index into bmiColors, which index the DC's palette. */
int SetDIBitsToDevice(HDC h, int x, int y, int w, int hgt, int srcx, int srcy, UINT startscan,
                      UINT numscans, const void *bits, const void *info, UINT usage)
{
    W16DC *dc = (W16DC *)h;
    const BITMAPINFO_PAL *bi = (const BITMAPINFO_PAL *)info;
    if (!dc || dc->obj.kind != K_DC || !bi || !bits || !screen)
        return 0;
    int bw = (int)bi->bmiHeader.biWidth, bh = (int)bi->bmiHeader.biHeight;
    if (bi->bmiHeader.biBitCount != 8 || bh <= 0)
        return 0;
    int stride = (bw + 3) & ~3;
    uint8_t lut[256];
    for (int i = 0; i < 256; i++) {
        int li = usage == DIB_PAL_COLORS ? bi->bmiColors[i] : i;
        lut[i] = dc->pal == &default_pal ? (uint8_t)li : dc->pal->map[li & 0xff];
    }
    const uint8_t *src = bits;
    int lines = 0;
    for (int k = 0; k < hgt; k++) {
        int row = srcy + k;                    /* DIB row from the bottom */
        int dy = y + hgt - 1 - k;
        if (row < (int)startscan || row >= (int)(startscan + numscans) || row >= bh)
            continue;
        if (dy < 0 || dy >= screen_h)
            continue;
        const uint8_t *s = src + (size_t)(row - startscan) * stride;
        uint8_t *d = screen + (size_t)dy * screen_w;
        for (int i = 0; i < w; i++) {
            int sx = srcx + i, dx = x + i;
            if (sx < 0 || sx >= bw || dx < 0 || dx >= screen_w)
                continue;
            d[dx] = lut[s[sx]];
        }
        lines++;
    }
    screen_dirty = 1;
    return lines;
}

void w16_user_init(void)
{
    reset_system_palette();
    default_pal.obj.kind = K_PALETTE;
    default_pal.n = 20;
    for (int i = 0; i < 10; i++) {
        default_pal.e[i] = static_colors[i];
        default_pal.e[10 + i] = static_colors[10 + i];
    }
    palette_identity_map(&default_pal);
}

/* --- save states (state.c) --------------------------------------------------------------------
 * The screen and palette, the timers (as time left on the game's clock), the messages waiting
 * (not the keyboard's: those are the player's, now). */

typedef struct {
    int32_t used;
    uint32_t left;
    Timer t;
} SavedTimer;

static int input_message(UINT m)
{
    return m == WM_KEYDOWN || m == WM_KEYUP || m == WM_CHAR || m == WM_SYSKEYDOWN || m == WM_SYSKEYUP;
}

static void save_timer(StateOut *o, const Timer *t, uint32_t now)
{
    SavedTimer s = {t->used, t->used ? t->next - now : 0, *t};
    state_put(o, &s, sizeof s);
}

void w16_user_state_save(StateOut *o)
{
    uint32_t now = w16_clock();
    int32_t head[6] = {screen_w, screen_h, syspal_nostatic, erase_pending, paint_pending, 0};
    state_put(o, head, sizeof head);
    state_put(o, syspal, sizeof syspal);
    state_put(o, screen, (size_t)screen_w * screen_h);
    for (int i = 0; i < 8; i++)
        save_timer(o, &timers[i], now);
    save_timer(o, &gtimer, now);
    MSG keep[QSIZE];
    int32_t n = 0;
    for (int i = 0; i < qcount; i++) {
        const MSG *m = &queue[(qhead + i) % QSIZE];
        if (!input_message(m->message))
            keep[n++] = *m;
    }
    state_put(o, &n, sizeof n);
    state_put(o, keep, (size_t)n * sizeof *keep);
}

void w16_user_state_load(StateIn *in)
{
    int32_t head[6];
    state_get(in, head, sizeof head);
    if (head[0] != screen_w || head[1] != screen_h) {
        in->bad = 1;
        return;
    }
    const void *pal = state_peek(in, sizeof syspal);
    const void *scr = state_peek(in, (size_t)screen_w * screen_h);
    SavedTimer st[9];
    for (int i = 0; i < 9; i++)
        state_get(in, &st[i], sizeof st[i]);
    int32_t n = 0;
    state_get(in, &n, sizeof n);
    const MSG *msgs = n >= 0 && n <= QSIZE ? state_peek(in, (size_t)n * sizeof(MSG)) : NULL;
    if (!pal || !scr || !msgs)
        in->bad = 1;
    if (in->bad || in->dry)
        return;
    syspal_nostatic = head[2];
    erase_pending = head[3];
    paint_pending = head[4];
    memcpy(syspal, pal, sizeof syspal);
    memcpy(screen, scr, (size_t)screen_w * screen_h);
    uint32_t now = w16_clock();
    for (int i = 0; i < 9; i++) {
        Timer *t = i < 8 ? &timers[i] : &gtimer;
        *t = st[i].t;
        t->used = st[i].used;
        t->next = now + st[i].left;
    }
    /* the keys waiting stay; the rest is the state's */
    MSG keys[QSIZE];
    int nk = 0;
    for (int i = 0; i < qcount; i++) {
        const MSG *m = &queue[(qhead + i) % QSIZE];
        if (input_message(m->message))
            keys[nk++] = *m;
    }
    qhead = qcount = 0;
    for (int i = 0; i < n && qcount < QSIZE; i++)
        queue[qcount++] = msgs[i];
    for (int i = 0; i < nk && qcount < QSIZE; i++)
        queue[qcount++] = keys[i];
    screen_dirty = 1;
}

int w16_user_object_range(int i, const void **base, size_t *size)
{
    if (i < 0 || i >= nwindows)
        return 0;
    *base = windows[i];
    *size = sizeof *windows[i];
    return 1;
}
