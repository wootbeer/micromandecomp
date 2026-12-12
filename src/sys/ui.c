/* ui.c: the game's menu bar, dialogs and message boxes, drawn by the port in the style of
 * Windows 3.1 from the EXE's own MENU and DIALOG resources, and driven by keyboard, mouse or
 * gamepad. The game's dialog procedures get the messages Windows would send them. */
#include "ui.h"
#include "font8x16.h"
#include "w16_int.h"
#include "state.h"

#include <stdlib.h>
#include <string.h>

/* --- drawing ---------------------------------------------------------------------------------- */

#define C_BLACK 0xff000000u
#define C_WHITE 0xffffffffu
#define C_FACE 0xffc0c0c0u
#define C_SHADOW 0xff808080u
#define C_CAPTION 0xffa6caf0u
#define C_CAPTION_TEXT 0xff000000u
#define C_HILITE 0xff000080u
#define C_GRAY_TEXT 0xff808080u
#define C_DIM 0x60000000u

static uint32_t *cv;            /* the canvas being drawn */

static void fill(int x, int y, int w, int h, uint32_t c)
{
    for (int j = y < 0 ? 0 : y; j < y + h && j < UI_H; j++)
        for (int i = x < 0 ? 0 : x; i < x + w && i < UI_W; i++)
            cv[j * UI_W + i] = c;
}

static void blend(int x, int y, int w, int h, uint32_t c)
{
    unsigned a = c >> 24;
    for (int j = y < 0 ? 0 : y; j < y + h && j < UI_H; j++)
        for (int i = x < 0 ? 0 : x; i < x + w && i < UI_W; i++) {
            uint32_t d = cv[j * UI_W + i];
            unsigned da = d >> 24;
            unsigned na = a + da * (255 - a) / 255;
            cv[j * UI_W + i] = na << 24 | (d & 0xffffff);
            (void)na;
        }
}

static void frame(int x, int y, int w, int h, uint32_t c)
{
    fill(x, y, w, 1, c);
    fill(x, y + h - 1, w, 1, c);
    fill(x, y, 1, h, c);
    fill(x + w - 1, y, 1, h, c);
}

static void bevel(int x, int y, int w, int h, int pressed)
{
    fill(x, y, w, h, C_FACE);
    frame(x, y, w, h, C_BLACK);
    fill(x + 1, y + 1, w - 2, 1, pressed ? C_SHADOW : C_WHITE);
    fill(x + 1, y + 1, 1, h - 2, pressed ? C_SHADOW : C_WHITE);
    if (!pressed) {
        fill(x + 1, y + h - 2, w - 2, 1, C_SHADOW);
        fill(x + w - 2, y + 1, 1, h - 2, C_SHADOW);
    }
}

/* a filled circle */
static void disc(int cx, int cy, int r, uint32_t c)
{
    for (int y = -r; y <= r; y++)
        for (int x = -r; x <= r; x++)
            if (x * x + y * y <= r * r)
                fill(cx + x, cy + y, 1, 1, c);
}

static int glyph_of(unsigned char ch)
{
    if (ch == 0xa9)
        ch = 'c';
    if (ch < 32 || ch > 126)
        ch = '?';
    return ch - 32;
}

/* The font is proportional, like Windows' System font: each glyph of the 8x16 font is drawn from
 * its first lit column and advances by its lit width plus one. */
static signed char glyph_left[95], glyph_adv[95];

static void font_init(void)
{
    if (glyph_adv[1])
        return;
    for (int g = 0; g < 95; g++) {
        int lo = 8, hi = -1;
        for (int row = 0; row < 16; row++)
            for (int b = 0; b < 8; b++)
                if (font8x16[g][row] & (0x80 >> b)) {
                    if (b < lo)
                        lo = b;
                    if (b > hi)
                        hi = b;
                }
        if (hi < 0) {
            glyph_left[g] = 0;
            glyph_adv[g] = 4;   /* space */
        } else {
            glyph_left[g] = (signed char)lo;
            glyph_adv[g] = (signed char)(hi - lo + 2);
        }
    }
}

static int char_width(unsigned char ch)
{
    font_init();
    return glyph_adv[glyph_of(ch)];
}

/* text at (x, y), up to n chars; '&' marks the mnemonic (underlined) */
static int text_n(int x, int y, const char *s, int n, uint32_t c)
{
    int cx = x, ul = 0;
    font_init();
    for (int k = 0; k < n && s[k]; k++) {
        unsigned char ch = (unsigned char)s[k];
        if (ch == '&' && s[k + 1] && s[k + 1] != '&') {
            ul = 1;
            continue;
        }
        if (ch == '\t')
            break;
        int g = glyph_of(ch);
        const unsigned char *bits = font8x16[g];
        for (int row = 0; row < 16; row++)
            for (int b = 0; b < 8; b++)
                if (bits[row] & (0x80 >> b)) {
                    int px = cx + b - glyph_left[g], py = y + row;
                    if (px >= 0 && px < UI_W && py >= 0 && py < UI_H)
                        cv[py * UI_W + px] = c;
                }
        if (ul) {
            fill(cx, y + 14, glyph_adv[g] - 1, 1, c);
            ul = 0;
        }
        cx += glyph_adv[g];
    }
    return cx - x;
}

/* the width of up to n chars of s */
static int text_width_n(const char *s, int n)
{
    int w = 0;
    for (int k = 0; k < n && s[k] && s[k] != '\t'; k++)
        if (!(s[k] == '&' && s[k + 1] && s[k + 1] != '&'))
            w += char_width((unsigned char)s[k]);
    return w;
}

static int text_width(const char *s) { return text_width_n(s, 1 << 30); }

/* how many chars of s fit in w pixels */
static int fit_chars(const char *s, int w)
{
    int n = 0, x = 0;
    while (s[n] && x + char_width((unsigned char)s[n]) <= w)
        x += char_width((unsigned char)s[n++]);
    return n;
}

static void text(int x, int y, const char *s, uint32_t c) { text_n(x, y, s, 1 << 30, c); }

/* word-wrapped text in a box; align 0 left, 1 centre, 2 right */
static void text_box(int x, int y, int w, int h, const char *s, int align, uint32_t c)
{
    int line = 0;
    while (*s && (line == 0 || (line + 1) * 16 <= h + 8)) {
        int n = 0;
        while (s[n] && s[n] != '\n' && s[n] != '\r')
            n++;
        int take = fit_chars(s, w);
        if (take >= n) {
            take = n;
        } else {
            int t = take;
            while (t > 0 && s[t] != ' ')
                t--;
            take = t > 0 ? t : (take > 0 ? take : 1);
        }
        int lw = text_width_n(s, take);
        int lx = align == 1 ? x + (w - lw) / 2 : align == 2 ? x + w - lw : x;
        text_n(lx, y + line * 16, s, take, c);
        s += take;
        if (*s == '\r')
            s++;
        if (*s == '\n')
            s++;
        else
            while (*s == ' ')
                s++;
        line++;
    }
}

/* --- menus ------------------------------------------------------------------------------------ */

static void settings_show(void);
static void settings_about(void);

typedef struct MenuItem {
    char text[64];
    int id;                     /* 0 for a separator or a popup */
    int flags;                  /* MF_GRAYED, MF_CHECKED */
    struct MenuItem *sub;
    int nsub;
} MenuItem;

typedef struct {
    struct w16_object obj;
    MenuItem *bar;
    int nbar;
} W16Menu;

static int parse_menu(const uint8_t *b, size_t size, size_t *p, MenuItem **out)
{
    int n = 0;
    MenuItem *items = NULL;
    while (*p + 2 <= size) {
        int fl = b[*p] | b[*p + 1] << 8;
        *p += 2;
        items = realloc(items, (n + 1) * sizeof *items);
        MenuItem *it = &items[n++];
        memset(it, 0, sizeof *it);
        if (fl & 0x10) {
            snprintf(it->text, sizeof it->text, "%s", (const char *)b + *p);
            *p += strlen((const char *)b + *p) + 1;
            it->nsub = parse_menu(b, size, p, &it->sub);
        } else {
            it->id = b[*p] | b[*p + 1] << 8;
            *p += 2;
            snprintf(it->text, sizeof it->text, "%s", (const char *)b + *p);
            *p += strlen((const char *)b + *p) + 1;
        }
        it->flags = fl & (MF_GRAYED | MF_DISABLED | MF_CHECKED);
        if (fl & 0x80)
            break;
    }
    *out = items;
    return n;
}

static W16Menu *the_menu;

#define ID_PORT_SETTINGS 0x7F01   /* the port's own menu items: not commands the game knows */
#define ID_QUICK_SAVE 0x7F02
#define ID_QUICK_LOAD 0x7F03
#define ID_LOAD_AUTOSAVE 0x7F04
#define ID_ABOUT_PORT 0x7F05

/* The port's own menu, before Help: the save states, Port Settings and About. The game's menus
 * stay as the original has them. */
static void menu_add_port(W16Menu *m)
{
    static const struct { int id; const char *text; } add[] = {
        {ID_QUICK_SAVE, "&Quick Save\tF5"}, {ID_QUICK_LOAD, "Quick &Load\tF7"},
        {ID_LOAD_AUTOSAVE, "Load &Autosave"}, {0, ""},
        {ID_PORT_SETTINGS, "Port &Settings...\tF9"}, {0, ""},
        {ID_ABOUT_PORT, "A&bout MicroMan Port..."},
    };
    int at = m->nbar > 1 ? m->nbar - 1 : m->nbar;     /* before Help */
    m->bar = realloc(m->bar, (m->nbar + 1) * sizeof *m->bar);
    memmove(&m->bar[at + 1], &m->bar[at], (m->nbar - at) * sizeof *m->bar);
    m->nbar++;
    MenuItem *pop = &m->bar[at];
    memset(pop, 0, sizeof *pop);
    snprintf(pop->text, sizeof pop->text, "&Port");
    int n = (int)(sizeof add / sizeof add[0]);
    pop->sub = calloc(n, sizeof *pop->sub);
    for (int i = 0; i < n; i++) {
        if (add[i].id == ID_LOAD_AUTOSAVE && !state_files())
            continue;                           /* a 32-bit build has no autosave */
        MenuItem *it = &pop->sub[pop->nsub++];
        it->id = add[i].id;
        snprintf(it->text, sizeof it->text, "%s", add[i].text);
    }
}

HMENU ui_load_menu(LPCSTR name)
{
    char key[64];
    if ((uintptr_t)name < 0x10000)
        snprintf(key, sizeof key, "#%u", (unsigned)(uintptr_t)name);
    else
        snprintf(key, sizeof key, "%s", name);
    const W16Res *r = w16_resource("MENU", key);
    if (!r)
        return NULL;
    W16Menu *m = calloc(1, sizeof *m);
    m->obj.kind = K_MENU;
    size_t p = 4;
    m->nbar = parse_menu(r->data, r->size, &p, &m->bar);
    if (!the_menu) {
        the_menu = m;
        menu_add_port(m);
    }
    return (HMENU)m;
}

static MenuItem *menu_find(MenuItem *items, int n, int id)
{
    for (int i = 0; i < n; i++) {
        if (items[i].id == id && !items[i].sub)
            return &items[i];
        if (items[i].sub) {
            MenuItem *f = menu_find(items[i].sub, items[i].nsub, id);
            if (f)
                return f;
        }
    }
    return NULL;
}

BOOL CheckMenuItem(HMENU h, UINT id, UINT flags)
{
    W16Menu *m = (W16Menu *)h;
    MenuItem *it = m && m->obj.kind == K_MENU ? menu_find(m->bar, m->nbar, (int)id) : NULL;
    if (!it)
        return (BOOL)-1;
    int old = it->flags & MF_CHECKED;
    it->flags = (it->flags & ~MF_CHECKED) | (flags & MF_CHECKED);
    return old;
}

BOOL EnableMenuItem(HMENU h, UINT id, UINT flags)
{
    W16Menu *m = (W16Menu *)h;
    MenuItem *it = m && m->obj.kind == K_MENU ? menu_find(m->bar, m->nbar, (int)id) : NULL;
    if (!it)
        return (BOOL)-1;
    int old = it->flags & (MF_GRAYED | MF_DISABLED);
    it->flags = (it->flags & ~(MF_GRAYED | MF_DISABLED)) | (flags & (MF_GRAYED | MF_DISABLED));
    return old;
}

static int menu_open = 0;       /* the bar is up */
static int menu_top = 0;        /* the popup open */
static int menu_sel = -1;       /* the item picked in it, -1 none */

static int item_usable(const MenuItem *it) { return it->id && !(it->flags & (MF_GRAYED | MF_DISABLED)); }

static void menu_close(int send)
{
    menu_open = 0;
    HWND w = (HWND)w16_main_window();
    if (send && w)
        SendMessage(w, WM_MENUSELECT, 0, MAKELONG(0xFFFF, 0));
}

void ui_open_menu(void)
{
    /* not while the game is starting or in one of its dialogs: Windows disables the window under a
     * modal dialog, and the game's commands would run on a game that is not there yet */
    if (!the_menu || menu_open || ui_modal() || !w16_game_ready())
        return;
    HWND w = (HWND)w16_main_window();
    if (w) {
        SendMessage(w, WM_INITMENU, (WPARAM)(uintptr_t)0, 0);
        SendMessage(w, WM_MENUSELECT, 0, MAKELONG(0x10, 0));
    }
    menu_open = 1;
    menu_top = 0;
    menu_sel = -1;
    w16_keys_release_all();
}

static void menu_step(int d)
{
    MenuItem *pop = &the_menu->bar[menu_top];
    for (int k = 0; k < pop->nsub; k++) {
        menu_sel = (menu_sel + d + pop->nsub + (menu_sel < 0 && d < 0 ? 1 : 0)) % pop->nsub;
        if (pop->sub[menu_sel].id)
            return;
    }
}

static void menu_choose(void)
{
    MenuItem *pop = &the_menu->bar[menu_top];
    if (menu_sel < 0 || menu_sel >= pop->nsub || !item_usable(&pop->sub[menu_sel]))
        return;
    int id = pop->sub[menu_sel].id;
    if (id == ID_PORT_SETTINGS || id == ID_ABOUT_PORT) {
        menu_close(0);                  /* the game stays paused as if the menu were open */
        settings_show();
        if (id == ID_ABOUT_PORT)
            settings_about();
        return;
    }
    menu_close(1);
    if (id == ID_QUICK_SAVE || id == ID_QUICK_LOAD || id == ID_LOAD_AUTOSAVE) {
        if (id == ID_QUICK_SAVE)
            state_request_save(0);
        else
            state_request_load(id == ID_QUICK_LOAD ? 0 : STATE_AUTO_SLOT);
        return;
    }
    w16_post((HWND)w16_main_window(), WM_COMMAND, (WPARAM)id, 0);
}

static int menu_bar_x(int i)
{
    int x = 4;
    for (int k = 0; k < i; k++)
        x += text_width(the_menu->bar[k].text) + 16;
    return x;
}

static void menu_popup_rect(int *x, int *y, int *w, int *h)
{
    MenuItem *pop = &the_menu->bar[menu_top];
    int tw = 0;
    for (int i = 0; i < pop->nsub; i++) {
        const char *t = pop->sub[i].text, *tab = strchr(t, '\t');
        int a = text_width(t) + (tab ? 24 + text_width(tab + 1) : 0);
        if (a > tw)
            tw = a;
    }
    *x = menu_bar_x(menu_top);
    *y = 22;
    *w = tw + 40;
    *h = 0;
    for (int i = 0; i < pop->nsub; i++)
        *h += pop->sub[i].id ? 20 : 8;
    *h += 4;
    if (*x + *w > UI_W)
        *x = UI_W - *w;
}

static void menu_draw(void)
{
    fill(0, 0, UI_W, 22, C_WHITE);
    fill(0, 22, UI_W, 1, C_BLACK);
    for (int i = 0; i < the_menu->nbar; i++) {
        int x = menu_bar_x(i), w = text_width(the_menu->bar[i].text) + 16;
        if (i == menu_top) {
            fill(x, 1, w, 21, C_HILITE);
            text(x + 8, 3, the_menu->bar[i].text, C_WHITE);
        } else {
            text(x + 8, 3, the_menu->bar[i].text, C_BLACK);
        }
    }
    int px, py, pw, ph;
    menu_popup_rect(&px, &py, &pw, &ph);
    fill(px, py, pw, ph, C_WHITE);
    frame(px, py, pw, ph, C_BLACK);
    fill(px + pw, py + 3, 2, ph, C_SHADOW);
    fill(px + 3, py + ph, pw, 2, C_SHADOW);
    MenuItem *pop = &the_menu->bar[menu_top];
    int y = py + 2;
    for (int i = 0; i < pop->nsub; i++) {
        MenuItem *it = &pop->sub[i];
        if (!it->id) {
            fill(px + 1, y + 3, pw - 2, 1, C_BLACK);
            y += 8;
            continue;
        }
        uint32_t c = (it->flags & (MF_GRAYED | MF_DISABLED)) ? C_GRAY_TEXT : C_BLACK;
        if (i == menu_sel) {
            fill(px + 2, y, pw - 4, 20, C_HILITE);
            if (c == C_BLACK)
                c = C_WHITE;
        }
        if (it->flags & MF_CHECKED) {
            /* a check mark */
            for (int k = 0; k < 3; k++)
                fill(px + 6 + k, y + 10 + k, 2, 2, c);
            for (int k = 0; k < 6; k++)
                fill(px + 9 + k, y + 11 - k, 2, 2, c);
        }
        text(px + 20, y + 2, it->text, c);
        const char *tab = strchr(it->text, '\t');
        if (tab)
            text(px + pw - 12 - text_width(tab + 1), y + 2, tab + 1, c);
        y += 20;
    }
}

static int menu_key(int vk)
{
    switch (vk) {
    case VK_LEFT:
        menu_top = (menu_top + the_menu->nbar - 1) % the_menu->nbar;
        menu_sel = -1;
        menu_step(1);
        break;
    case VK_RIGHT:
        menu_top = (menu_top + 1) % the_menu->nbar;
        menu_sel = -1;
        menu_step(1);
        break;
    case VK_UP: menu_step(-1); break;
    case VK_DOWN: menu_step(1); break;
    case VK_RETURN:
    case VK_SPACE: menu_choose(); break;
    case VK_ESCAPE:
    case VK_F10:
    case VK_MENU: menu_close(1); break;
    default: {
        /* a mnemonic letter */
        MenuItem *pop = &the_menu->bar[menu_top];
        for (int i = 0; i < pop->nsub; i++) {
            const char *a = strchr(pop->sub[i].text, '&');
            if (a && (a[1] & ~0x20) == vk && item_usable(&pop->sub[i])) {
                menu_sel = i;
                menu_choose();
                break;
            }
        }
    }
    }
    return 1;
}

static int menu_mouse(int x, int y, int down)
{
    if (y < 22) {
        if (down)
            for (int i = 0; i < the_menu->nbar; i++)
                if (x >= menu_bar_x(i) && x < menu_bar_x(i + 1)) {
                    menu_top = i;
                    menu_sel = -1;
                }
        return 1;
    }
    int px, py, pw, ph;
    menu_popup_rect(&px, &py, &pw, &ph);
    if (x < px || x >= px + pw || y < py || y >= py + ph) {
        if (down)
            menu_close(1);
        return 1;
    }
    MenuItem *pop = &the_menu->bar[menu_top];
    int iy = py + 2;
    for (int i = 0; i < pop->nsub; i++) {
        int h = pop->sub[i].id ? 20 : 8;
        if (y >= iy && y < iy + h && pop->sub[i].id) {
            menu_sel = i;
            if (!down)
                menu_choose();
        }
        iy += h;
    }
    return 1;
}

/* --- dialogs ---------------------------------------------------------------------------------- */

enum { CT_BUTTON, CT_DEFBUTTON, CT_CHECK, CT_RADIO, CT_GROUP, CT_EDIT, CT_STATIC, CT_FRAME, CT_ICON };

typedef struct {
    struct w16_object obj;      /* K_WINDOW: a control is a window to the game */
    int type;
    int id;
    int x, y, w, h;             /* canvas pixels */
    DWORD style;
    char text[256];
    int checked;
    int readonly;
    int limit;
    int align;
    int group;                  /* WS_GROUP: starts a group of radio buttons */
} Control;

typedef struct Dialog {
    struct w16_object obj;
    DLGPROC proc;
    char caption[128];
    int x, y, w, h;
    Control *ctl;
    int nctl;
    int focus;
    int ended, result;
    int pressed;                /* the button held by the mouse, -1 none */
    struct Dialog *prev;
} Dialog;

static Dialog *dlg;             /* the top one; dialogs nest */

/* dialog units to canvas pixels */
#define DUX(v) ((v) * 2)
#define DUY(v) ((v) * 17 / 10)

static int focusable(const Control *c)
{
    return c->type == CT_BUTTON || c->type == CT_DEFBUTTON || c->type == CT_CHECK ||
           c->type == CT_RADIO || (c->type == CT_EDIT && !c->readonly);
}

static Dialog *dialog_of(HWND h, Control **ctl)
{
    *ctl = NULL;
    for (Dialog *d = dlg; d; d = d->prev) {
        if ((HWND)d == h)
            return d;
        for (int i = 0; i < d->nctl; i++)
            if ((HWND)&d->ctl[i] == h) {
                *ctl = &d->ctl[i];
                return d;
            }
    }
    return NULL;
}

int ui_is_dialog(HWND h)
{
    Control *c;
    return dialog_of(h, &c) != NULL;
}

static const char *rd_str(const uint8_t *b, size_t *p, char *out, size_t size, int *num)
{
    if (num)
        *num = -1;
    if (b[*p] == 0xff) {
        if (num)
            *num = b[*p + 1] | b[*p + 2] << 8;
        if (out)
            snprintf(out, size, "#%d", b[*p + 1] | b[*p + 2] << 8);
        *p += 3;
        return out;
    }
    const char *s = (const char *)b + *p;
    if (out)
        snprintf(out, size, "%s", s);
    *p += strlen(s) + 1;
    return out;
}

static Dialog *dialog_build(const W16Res *r)
{
    const uint8_t *b = r->data;
    Dialog *d = calloc(1, sizeof *d);
    d->obj.kind = K_WINDOW;
    DWORD style = b[0] | b[1] << 8 | (DWORD)b[2] << 16 | (DWORD)b[3] << 24;
    int n = b[4];
    int w = b[9] | b[10] << 8, h = b[11] | b[12] << 8;
    size_t p = 13;
    rd_str(b, &p, NULL, 0, NULL);                       /* menu */
    rd_str(b, &p, NULL, 0, NULL);                       /* class */
    rd_str(b, &p, d->caption, sizeof d->caption, NULL);
    if (style & 0x40) {                                 /* DS_SETFONT */
        p += 2;
        rd_str(b, &p, NULL, 0, NULL);
    }
    d->w = DUX(w) + 2;
    d->h = DUY(h) + 22;
    if (d->w > UI_W)
        d->w = UI_W;
    if (d->h > UI_H)
        d->h = UI_H;
    d->x = (UI_W - d->w) / 2;
    d->y = (UI_H - d->h) / 2;
    d->ctl = calloc(n ? n : 1, sizeof *d->ctl);
    d->pressed = -1;
    d->focus = -1;
    for (int i = 0; i < n; i++) {
        Control *c = &d->ctl[d->nctl++];
        c->obj.kind = K_WINDOW;
        int cx = b[p] | b[p + 1] << 8, cy = b[p + 2] | b[p + 3] << 8;
        int cw = b[p + 4] | b[p + 5] << 8, ch = b[p + 6] | b[p + 7] << 8;
        c->id = (int16_t)(b[p + 8] | b[p + 9] << 8);
        c->style = b[p + 10] | b[p + 11] << 8 | (DWORD)b[p + 12] << 16 | (DWORD)b[p + 13] << 24;
        p += 14;
        char cls[32] = "";
        int klass = 0;
        if (b[p] & 0x80) {
            klass = b[p++];
        } else {
            rd_str(b, &p, cls, sizeof cls, NULL);
            if (!strcasecmp(cls, "button")) klass = 0x80;
            else if (!strcasecmp(cls, "edit")) klass = 0x81;
            else if (!strcasecmp(cls, "static")) klass = 0x82;
        }
        int num;
        rd_str(b, &p, c->text, sizeof c->text, &num);
        p += 1 + b[p];
        c->x = d->x + 1 + DUX(cx);
        c->y = d->y + 21 + DUY(cy);
        c->w = DUX(cw);
        c->h = DUY(ch);
        c->group = (c->style & 0x00020000) != 0;
        int bs = c->style & 0xf;
        if (klass == 0x80) {
            c->type = bs == 1 ? CT_DEFBUTTON : bs == 2 || bs == 3 ? CT_CHECK
                    : bs == 4 || bs == 9 ? CT_RADIO : bs == 7 ? CT_GROUP : CT_BUTTON;
        } else if (klass == 0x81) {
            c->type = CT_EDIT;
            c->readonly = (c->style & 0x0800) != 0;
            c->text[0] = 0;
            c->limit = 255;
        } else {
            c->type = bs == 3 ? CT_ICON : bs >= 4 && bs <= 9 ? CT_FRAME : CT_STATIC;
            c->align = bs <= 2 ? bs : 0;
        }
        if (d->focus < 0 && focusable(c) && c->type != CT_EDIT)
            d->focus = d->nctl - 1;
    }
    for (int i = 0; i < d->nctl && d->focus < 0; i++)
        if (focusable(&d->ctl[i]))
            d->focus = i;
    return d;
}

static void dialog_command(Dialog *d, int id, int notify)
{
    Control *c = NULL;
    for (int i = 0; i < d->nctl; i++)
        if (d->ctl[i].id == id)
            c = &d->ctl[i];
    if (d->proc)
        d->proc((HWND)d, WM_COMMAND, (WPARAM)id, MAKELONG((uintptr_t)c & 0xffff, notify));
}

static void dialog_click(Dialog *d, int i)
{
    Control *c = &d->ctl[i];
    if (c->type == CT_RADIO && (c->style & 0xf) == 9) {
        /* an auto radio button: the others of its group go off */
        int start = i, end = i;
        while (start > 0 && !d->ctl[start].group && d->ctl[start - 1].type == CT_RADIO)
            start--;
        while (end + 1 < d->nctl && d->ctl[end + 1].type == CT_RADIO && !d->ctl[end + 1].group)
            end++;
        for (int k = start; k <= end; k++)
            d->ctl[k].checked = 0;
        c->checked = 1;
    } else if (c->type == CT_CHECK && (c->style & 0xf) == 3) {
        c->checked = !c->checked;
    }
    dialog_command(d, c->id, 0);
}

static void dialog_default(Dialog *d)
{
    if (d->focus >= 0 && (d->ctl[d->focus].type == CT_BUTTON || d->ctl[d->focus].type == CT_DEFBUTTON)) {
        dialog_click(d, d->focus);
        return;
    }
    for (int i = 0; i < d->nctl; i++)
        if (d->ctl[i].type == CT_DEFBUTTON) {
            dialog_click(d, i);
            return;
        }
    dialog_command(d, IDOK, 0);
}

int DialogBox(HINSTANCE inst, LPCSTR name, HWND owner, DLGPROC proc)
{
    (void)inst;
    (void)owner;
    char key[64];
    if ((uintptr_t)name < 0x10000)
        snprintf(key, sizeof key, "#%u", (unsigned)(uintptr_t)name);
    else
        snprintf(key, sizeof key, "%s", name);
    const W16Res *r = w16_resource("DIALOG", key);
    if (!r) {
        plat_log("dialog %s not found", key);
        return -1;
    }
    Dialog *d = dialog_build(r);
    d->proc = proc;
    d->prev = dlg;
    dlg = d;
    if (menu_open)
        menu_close(1);
    w16_keys_release_all();
    int f = d->focus;
    if (proc && proc((HWND)d, WM_INITDIALOG, (WPARAM)(uintptr_t)(f >= 0 ? &d->ctl[f] : NULL), 0) &&
        d->focus < 0)
        d->focus = f;
    while (!d->ended && !w16_close_wanted())
        w16_pump_once();
    int result = d->ended ? d->result : IDCANCEL;
    dlg = d->prev;
    free(d->ctl);
    d->obj.kind = K_NONE;
    free(d);
    return result;
}

void EndDialog(HWND h, int result)
{
    Control *c;
    Dialog *d = dialog_of(h, &c);
    if (d && !c) {
        d->ended = 1;
        d->result = result;
    }
}

HWND GetDlgItem(HWND h, int id)
{
    Control *c;
    Dialog *d = dialog_of(h, &c);
    if (!d)
        return NULL;
    for (int i = 0; i < d->nctl; i++)
        if (d->ctl[i].id == (int16_t)id)
            return (HWND)&d->ctl[i];
    return NULL;
}

void SetDlgItemText(HWND h, int id, LPCSTR s)
{
    Control *c = (Control *)GetDlgItem(h, id);
    if (c)
        snprintf(c->text, sizeof c->text, "%s", s ? s : "");
}

int GetDlgItemText(HWND h, int id, LPSTR buf, int size)
{
    Control *c = (Control *)GetDlgItem(h, id);
    if (!c || size <= 0)
        return 0;
    snprintf(buf, size, "%s", c->text);
    return (int)strlen(buf);
}

BOOL CheckDlgButton(HWND h, int id, UINT check)
{
    Control *c = (Control *)GetDlgItem(h, id);
    if (c)
        c->checked = check != 0;
    return c != NULL;
}

UINT IsDlgButtonChecked(HWND h, int id)
{
    Control *c = (Control *)GetDlgItem(h, id);
    return c ? (UINT)c->checked : 0;
}

LRESULT ui_dialog_message(HWND h, UINT msg, WPARAM wp, LPARAM lp)
{
    Control *c;
    Dialog *d = dialog_of(h, &c);
    if (!d)
        return 0;
    if (c) {
        switch (msg) {
        case EM_LIMITTEXT: c->limit = wp ? (int)wp : 255; return 0;
        case BM_SETCHECK: c->checked = wp != 0; return 0;
        case WM_SETFOCUS: break;
        }
        return 0;
    }
    return d->proc ? d->proc(h, msg, wp, lp) : 0;
}

/* SetFocus on a control moves the dialog's focus */
void ui_focus(HWND h)
{
    Control *c;
    Dialog *d = dialog_of(h, &c);
    if (d && c)
        d->focus = (int)(c - d->ctl);
}

static void dialog_move_focus(Dialog *d, int dir)
{
    for (int k = 0; k < d->nctl; k++) {
        d->focus = (d->focus + dir + d->nctl) % d->nctl;
        if (focusable(&d->ctl[d->focus]))
            return;
    }
}

static int dialog_key(Dialog *d, int vk)
{
    Control *f = d->focus >= 0 ? &d->ctl[d->focus] : NULL;
    switch (vk) {
    case VK_TAB:
        dialog_move_focus(d, w16_key_is_down(VK_SHIFT) ? -1 : 1);
        return 1;
    case VK_UP:
    case VK_LEFT:
        dialog_move_focus(d, -1);
        if (d->focus >= 0 && d->ctl[d->focus].type == CT_RADIO)
            dialog_click(d, d->focus);
        return 1;
    case VK_DOWN:
    case VK_RIGHT:
        dialog_move_focus(d, 1);
        if (d->focus >= 0 && d->ctl[d->focus].type == CT_RADIO)
            dialog_click(d, d->focus);
        return 1;
    case VK_RETURN:
        dialog_default(d);
        return 1;
    case VK_ESCAPE:
        dialog_command(d, IDCANCEL, 0);
        return 1;
    case VK_SPACE:
        if (f && f->type != CT_EDIT) {
            dialog_click(d, d->focus);
            return 1;
        }
        return 0;
    case VK_BACK:
        if (f && f->type == CT_EDIT && !f->readonly && f->text[0])
            f->text[strlen(f->text) - 1] = 0;
        return 1;
    }
    return 1;
}

static void dialog_text(Dialog *d, const char *s)
{
    Control *f = d->focus >= 0 ? &d->ctl[d->focus] : NULL;
    if (!f || f->type != CT_EDIT || f->readonly)
        return;
    for (; *s; s++) {
        unsigned char ch = (unsigned char)*s;
        size_t n = strlen(f->text);
        if (ch >= 32 && ch < 127 && (int)n < f->limit && n + 1 < sizeof f->text) {
            f->text[n] = (char)ch;
            f->text[n + 1] = 0;
        }
    }
}

static int dialog_hit(Dialog *d, int x, int y)
{
    for (int i = d->nctl - 1; i >= 0; i--) {
        Control *c = &d->ctl[i];
        if (focusable(c) && x >= c->x && x < c->x + c->w && y >= c->y && y < c->y + c->h)
            return i;
    }
    return -1;
}

static int dialog_mouse(Dialog *d, int x, int y, int down)
{
    int i = dialog_hit(d, x, y);
    if (down) {
        d->pressed = i;
        if (i >= 0)
            d->focus = i;
    } else {
        if (i >= 0 && i == d->pressed && d->ctl[i].type != CT_EDIT)
            dialog_click(d, i);
        d->pressed = -1;
    }
    return 1;
}

static void dialog_draw(Dialog *d, int top)
{
    if (top)
        blend(0, 0, UI_W, UI_H, C_DIM);
    fill(d->x + 4, d->y + 4, d->w, d->h, 0x80000000u);
    fill(d->x, d->y, d->w, d->h, C_WHITE);
    frame(d->x, d->y, d->w, d->h, C_BLACK);
    fill(d->x + 1, d->y + 1, d->w - 2, 19, C_CAPTION);
    fill(d->x + 1, d->y + 20, d->w - 2, 1, C_BLACK);
    text(d->x + (d->w - text_width(d->caption)) / 2, d->y + 3, d->caption, C_CAPTION_TEXT);
    for (int i = 0; i < d->nctl; i++) {
        Control *c = &d->ctl[i];
        int fx = i == d->focus;
        switch (c->type) {
        case CT_BUTTON:
        case CT_DEFBUTTON: {
            int pressed = d->pressed == i;
            bevel(c->x, c->y, c->w, c->h, pressed);
            if (c->type == CT_DEFBUTTON || fx)
                frame(c->x - 1, c->y - 1, c->w + 2, c->h + 2, C_BLACK);
            int tw = text_width(c->text);
            text(c->x + (c->w - tw) / 2 + pressed, c->y + (c->h - 16) / 2 + pressed, c->text, C_BLACK);
            if (fx)
                frame(c->x + 4, c->y + 3, c->w - 8, c->h - 6, C_SHADOW);
            break;
        }
        case CT_CHECK:
        case CT_RADIO: {
            int by = c->y + (c->h - 12) / 2;
            if (c->type == CT_RADIO) {
                disc(c->x + 6, by + 6, 6, C_BLACK);
                disc(c->x + 6, by + 6, 5, C_WHITE);
                if (c->checked)
                    disc(c->x + 6, by + 6, 3, C_BLACK);
            } else {
                fill(c->x, by, 12, 12, C_WHITE);
                frame(c->x, by, 12, 12, C_BLACK);
                if (c->checked) {
                    /* a cross, as Windows 3.1 drew it */
                    for (int k = 2; k < 10; k++) {
                        fill(c->x + k, by + k, 1, 1, C_BLACK);
                        fill(c->x + 11 - k, by + k, 1, 1, C_BLACK);
                    }
                }
            }
            text(c->x + 18, c->y + (c->h - 16) / 2, c->text, C_BLACK);
            if (fx)
                frame(c->x + 16, c->y + (c->h - 16) / 2 - 1, text_width(c->text) + 4, 18, C_SHADOW);
            break;
        }
        case CT_GROUP:
            frame(c->x, c->y + 7, c->w, c->h - 7, C_BLACK);
            if (c->text[0]) {
                fill(c->x + 6, c->y, text_width(c->text) + 4, 16, C_WHITE);
                text(c->x + 8, c->y, c->text, C_BLACK);
            }
            break;
        case CT_EDIT:
            fill(c->x, c->y, c->w, c->h, C_WHITE);
            frame(c->x, c->y, c->w, c->h, fx ? C_HILITE : C_BLACK);
            text_n(c->x + 3, c->y + (c->h - 16) / 2, c->text, fit_chars(c->text, c->w - 6), C_BLACK);
            if (fx && !c->readonly) {
                int cx = c->x + 3 + text_width(c->text);
                if (cx < c->x + c->w - 2 && (plat_ticks() / 400) % 2)
                    fill(cx, c->y + 2, 1, c->h - 4, C_BLACK);
            }
            break;
        case CT_STATIC:
            text_box(c->x, c->y, c->w, c->h, c->text, c->align, C_BLACK);
            break;
        case CT_FRAME:
            if (c->w > 1 && c->h > 1)
                frame(c->x, c->y, c->w, c->h, C_BLACK);
            else
                fill(c->x, c->y, c->w > 0 ? c->w : 1, c->h > 0 ? c->h : 1, C_BLACK);
            break;
        case CT_ICON:
            break;
        }
    }
}

/* --- message boxes ---------------------------------------------------------------------------- */

typedef struct {
    char text[512];
    char caption[128];
    int buttons[3];
    int nbuttons;
    int focus;
    int result;
} MsgBox;

static MsgBox *mbox;

static const char *button_name(int id)
{
    switch (id) {
    case IDOK: return "OK";
    case IDCANCEL: return "Cancel";
    case IDYES: return "&Yes";
    case IDNO: return "&No";
    }
    return "?";
}

static void mbox_rect(int *x, int *y, int *w, int *h)
{
    int tw = text_width(mbox->text), lines = 1;
    if (tw > 440) {
        lines = (tw + 439) / 440 + 1;
        tw = 440;
    }
    int bw = mbox->nbuttons * 90;
    *w = (tw > bw ? tw : bw) + 48;
    if (*w < 240)
        *w = 240;
    *h = 22 + 16 + lines * 16 + 16 + 30 + 12;
    *x = (UI_W - *w) / 2;
    *y = (UI_H - *h) / 2;
}

static void mbox_button_rect(int i, int *bx, int *by)
{
    int x, y, w, h;
    mbox_rect(&x, &y, &w, &h);
    int total = mbox->nbuttons * 90 - 10;
    *bx = x + (w - total) / 2 + i * 90;
    *by = y + h - 40;
}

int ui_message_box(LPCSTR txt, LPCSTR caption, UINT type)
{
    MsgBox m;
    memset(&m, 0, sizeof m);
    snprintf(m.text, sizeof m.text, "%s", txt ? txt : "");
    snprintf(m.caption, sizeof m.caption, "%s", caption ? caption : "");
    switch (type & 0xf) {
    case MB_OKCANCEL: m.buttons[0] = IDOK; m.buttons[1] = IDCANCEL; m.nbuttons = 2; break;
    case MB_YESNOCANCEL: m.buttons[0] = IDYES; m.buttons[1] = IDNO; m.buttons[2] = IDCANCEL; m.nbuttons = 3; break;
    case MB_YESNO: m.buttons[0] = IDYES; m.buttons[1] = IDNO; m.nbuttons = 2; break;
    default: m.buttons[0] = IDOK; m.nbuttons = 1;
    }
    m.focus = (type & MB_DEFBUTTON2) && m.nbuttons > 1 ? 1 : 0;
    MsgBox *prev = mbox;
    mbox = &m;
    if (menu_open)
        menu_close(1);
    w16_keys_release_all();
    plat_log("message box: %s: %s", m.caption, m.text);
    while (!m.result && !w16_close_wanted())
        w16_pump_once();
    if (!m.result)                      /* the window was closed: the last button (Cancel, No, OK) */
        m.result = m.buttons[m.nbuttons - 1];
    mbox = prev;
    return m.result;
}

static int mbox_key(int vk)
{
    switch (vk) {
    case VK_LEFT:
    case VK_UP: mbox->focus = (mbox->focus + mbox->nbuttons - 1) % mbox->nbuttons; break;
    case VK_RIGHT:
    case VK_DOWN:
    case VK_TAB: mbox->focus = (mbox->focus + 1) % mbox->nbuttons; break;
    case VK_RETURN:
    case VK_SPACE: mbox->result = mbox->buttons[mbox->focus]; break;
    case VK_ESCAPE:
        for (int i = 0; i < mbox->nbuttons; i++)
            if (mbox->buttons[i] == IDCANCEL || mbox->buttons[i] == IDNO || mbox->nbuttons == 1)
                mbox->result = mbox->buttons[i];
        break;
    case 'Y':
    case 'N':
        for (int i = 0; i < mbox->nbuttons; i++)
            if (mbox->buttons[i] == (vk == 'Y' ? IDYES : IDNO))
                mbox->result = mbox->buttons[i];
        break;
    }
    return 1;
}

static int mbox_mouse(int x, int y, int down)
{
    if (down)
        return 1;
    for (int i = 0; i < mbox->nbuttons; i++) {
        int bx, by;
        mbox_button_rect(i, &bx, &by);
        if (x >= bx && x < bx + 80 && y >= by && y < by + 26)
            mbox->result = mbox->buttons[i];
    }
    return 1;
}

static void mbox_draw(void)
{
    int x, y, w, h;
    mbox_rect(&x, &y, &w, &h);
    blend(0, 0, UI_W, UI_H, C_DIM);
    fill(x + 4, y + 4, w, h, 0x80000000u);
    fill(x, y, w, h, C_WHITE);
    frame(x, y, w, h, C_BLACK);
    fill(x + 1, y + 1, w - 2, 19, C_CAPTION);
    fill(x + 1, y + 20, w - 2, 1, C_BLACK);
    text(x + (w - text_width(mbox->caption)) / 2, y + 3, mbox->caption, C_CAPTION_TEXT);
    text_box(x + 24, y + 22 + 16, w - 48, h - 90, mbox->text, 1, C_BLACK);
    for (int i = 0; i < mbox->nbuttons; i++) {
        int bx, by;
        mbox_button_rect(i, &bx, &by);
        bevel(bx, by, 80, 26, 0);
        if (i == mbox->focus) {
            frame(bx - 1, by - 1, 82, 28, C_BLACK);
            frame(bx + 4, by + 3, 72, 20, C_SHADOW);
        }
        const char *n = button_name(mbox->buttons[i]);
        text(bx + (80 - text_width(n)) / 2, by + 5, n, C_BLACK);
    }
}

/* --- the status line DrawText leaves (the speed test) ------------------------------------------- */

static char status[128];
static uint32_t status_until;

void ui_status_text(LPCSTR s)
{
    snprintf(status, sizeof status, "%s", s ? s : "");
    status_until = plat_ticks() + 1500;
}

/* --- the port's settings panel ------------------------------------------------------------------ */

/* Pages of settings (Tab, or RB and LB, or a click on a page's name to change page); up and down pick
 * a row (the last is Done), left and right change it. A key or button row has two: left and right
 * pick one, Enter (or A) waits for the key or button to put there, Backspace clears it. Changes apply
 * at once and are saved when the panel closes. The game is paused meanwhile, as it is while its menu
 * is open. */
static int settings_up, settings_page, settings_sel, settings_slot, settings_pressed = -1;

/* the pages: the platform's, then About (drawn here: who made the port, the link) */
#define ABOUT_PAGE plat_page_count()
#define PAGE_COUNT_ALL (plat_page_count() + 1)
#define ABOUT_URL "https://github.com/wootbeer"
static const char *const about_lines[] = {
    "",
    "Decompiled and ported by wootbeer",
    "",
    "The Adventures of MicroMan, Adventure 1:",
    "Crazy Computers (1993) by Brian L. Goble",
    "",
    "Also: SDL2, ymfm, ymfmidi, DMXOPL, TinySoundFont,",
    "the Spleen font (see the licenses folder)",
};
#define ABOUT_LINES ((int)(sizeof about_lines / sizeof about_lines[0]))

#define SET_ROW 22
#define SET_W 460
#define SET_TOP 57              /* the first row, below the caption and the page names */
#define SET_VX 200              /* where the values start */

/* the rows of the page: their numbers in rows[], how many */
static int page_rows(int page, int *rows, int max)
{
    int n = 0;
    if (page == ABOUT_PAGE) {           /* one row: the link */
        if (max > 0)
            rows[n++] = -1;
        return n;
    }
    for (int i = 0; i < plat_setting_count() && n < max; i++)
        if (plat_setting_page(i) == page)
            rows[n++] = i;
    return n;
}

static int max_page_rows(void)
{
    int rows[64], most = (ABOUT_LINES + 3) * 18 / SET_ROW + 1;    /* About's text and link */
    for (int p = 0; p < plat_page_count(); p++) {
        int n = page_rows(p, rows, 64);
        if (n > most)
            most = n;
    }
    return most;
}

static void settings_rect(int *x, int *y, int *w, int *h)
{
    *w = SET_W;
    *h = SET_TOP + max_page_rows() * SET_ROW + 8 + 18 + 30 + 10;
    *x = (UI_W - *w) / 2;
    *y = (UI_H - *h) / 2;
}

static void settings_show(void)
{
    settings_up = 1;
    settings_sel = 0;
    settings_slot = 0;
    settings_pressed = -1;
    w16_keys_release_all();
}

static void settings_about(void)
{
    settings_page = ABOUT_PAGE;
    settings_sel = 0;
}

void ui_open_settings(void)
{
    if (ui_active())
        return;
    HWND w = (HWND)w16_main_window();
    if (w)
        SendMessage(w, WM_MENUSELECT, 0, MAKELONG(0x10, 0));    /* pauses the game */
    settings_show();
}

static void settings_close(void)
{
    settings_up = 0;
    plat_settings_save();
    HWND w = (HWND)w16_main_window();
    if (w)
        SendMessage(w, WM_MENUSELECT, 0, MAKELONG(0xFFFF, 0));
}

static void settings_done_rect(int *bx, int *by, int *bw, int *bh)
{
    int x, y, w, h;
    settings_rect(&x, &y, &w, &h);
    *bw = 90;
    *bh = 30;
    *bx = x + (w - *bw) / 2;
    *by = y + h - 10 - *bh;
}

static void about_link_rect(int *lx, int *ly, int *lw, int *lh)
{
    int x, y, w, h;
    settings_rect(&x, &y, &w, &h);
    *lw = text_width(ABOUT_URL) + 24;
    *lh = 26;
    *lx = x + (w - *lw) / 2;
    *ly = y + SET_TOP + 4 + (ABOUT_LINES + 1) * 18;
}

static void settings_go_page(int dir)
{
    int n = PAGE_COUNT_ALL;
    settings_page = (settings_page + n + dir) % n;
    settings_sel = 0;
    settings_slot = 0;
}

static int settings_key(int vk)
{
    int rows[64], n = page_rows(settings_page, rows, 64);
    int row = settings_sel < n ? rows[settings_sel] : -1;
    int slots = row >= 0 ? plat_setting_slots(row) : 0;
    if (settings_page == ABOUT_PAGE && (vk == VK_RETURN || vk == VK_SPACE) && settings_sel == 0) {
        plat_open_url(ABOUT_URL);
        return 1;
    }
    switch (vk) {
    case VK_UP:
        settings_sel = (settings_sel + n) % (n + 1);
        break;
    case VK_DOWN:
        settings_sel = (settings_sel + 1) % (n + 1);
        break;
    case VK_TAB:
        settings_go_page(w16_key_is_down(VK_SHIFT) ? -1 : 1);
        break;
    case VK_NEXT:
        settings_go_page(1);
        break;
    case VK_PRIOR:
        settings_go_page(-1);
        break;
    case VK_LEFT:
    case VK_RIGHT:
        if (slots)
            settings_slot = vk == VK_LEFT ? 0 : slots - 1;
        else if (row >= 0 && plat_setting_editable(row))
            plat_setting_change(row, vk == VK_LEFT ? -1 : 1);
        break;
    case VK_RETURN:
    case VK_SPACE:
        if (row < 0)
            settings_close();
        else if (slots)
            plat_setting_bind(row, settings_slot);
        else if (plat_setting_editable(row))
            plat_setting_change(row, 1);
        break;
    case VK_BACK:
    case VK_DELETE:
        if (slots)
            plat_setting_clear(row, settings_slot);
        break;
    case VK_ESCAPE:
    case VK_F9:
    case VK_F10:
        settings_close();
        break;
    }
    return 1;
}

/* the page names along the top */
static void tab_rect(int i, int *tx, int *ty, int *tw, int *th)
{
    int x, y, w, h, n = PAGE_COUNT_ALL;
    settings_rect(&x, &y, &w, &h);
    *tw = (w - 16) / n;
    *th = 22;
    *tx = x + 8 + i * *tw;
    *ty = y + 21 + 6;
}

/* a key or button row's two boxes */
static void slot_rect(int x, int w, int ry, int slot, int *sx, int *sw)
{
    int vx = x + SET_VX, vw = x + w - 12 - vx;
    *sw = (vw - 6) / 2;
    *sx = vx + slot * (*sw + 6);
    (void)ry;
}

static int settings_mouse(int mx, int my, int down)
{
    int x, y, w, h, bx, by, bw, bh;
    settings_rect(&x, &y, &w, &h);
    settings_done_rect(&bx, &by, &bw, &bh);
    int rows[64], n = page_rows(settings_page, rows, 64);
    if (mx >= bx && mx < bx + bw && my >= by && my < by + bh) {
        settings_sel = n;
        if (down)
            settings_pressed = n;
        else if (settings_pressed == n)
            settings_close();
        return 1;
    }
    if (!down) {
        settings_pressed = -1;
        return 1;
    }
    if (mx < x || mx >= x + w || my < y || my >= y + h) {
        settings_close();               /* a click outside, as with the menu */
        return 1;
    }
    if (settings_page == ABOUT_PAGE) {
        int lx, ly, lw, lh;
        about_link_rect(&lx, &ly, &lw, &lh);
        if (mx >= lx && mx < lx + lw && my >= ly && my < ly + lh) {
            settings_sel = 0;
            plat_open_url(ABOUT_URL);
            return 1;
        }
    }
    for (int i = 0; i < PAGE_COUNT_ALL; i++) {
        int tx, ty, tw, th;
        tab_rect(i, &tx, &ty, &tw, &th);
        if (mx >= tx && mx < tx + tw && my >= ty && my < ty + th) {
            settings_page = i;
            settings_sel = 0;
            return 1;
        }
    }
    int r = (my - (y + SET_TOP)) / SET_ROW;
    if (settings_page != ABOUT_PAGE && my >= y + SET_TOP && r < n) {
        settings_sel = r;
        int row = rows[r], vx = x + SET_VX;
        if (plat_setting_slots(row)) {
            for (int k = 0; k < plat_setting_slots(row); k++) {
                int sx, sw;
                slot_rect(x, w, 0, k, &sx, &sw);
                if (mx >= sx && mx < sx + sw) {
                    settings_slot = k;
                    plat_setting_bind(row, k);
                }
            }
        } else if (plat_setting_editable(row) && mx >= vx) {
            plat_setting_change(row, mx < vx + (x + w - 16 - vx) / 2 ? -1 : 1);
        }
    }
    return 1;
}

static void settings_draw(void)
{
    int x, y, w, h;
    settings_rect(&x, &y, &w, &h);
    blend(0, 0, UI_W, UI_H, C_DIM);
    fill(x + 4, y + 4, w, h, 0x80000000u);
    fill(x, y, w, h, C_WHITE);
    frame(x, y, w, h, C_BLACK);
    fill(x + 1, y + 1, w - 2, 19, C_CAPTION);
    fill(x + 1, y + 20, w - 2, 1, C_BLACK);
    const char *cap = "Port Settings";
    text(x + (w - text_width(cap)) / 2, y + 3, cap, C_CAPTION_TEXT);

    /* the pages */
    for (int i = 0; i < PAGE_COUNT_ALL; i++) {
        int tx, ty, tw, th;
        tab_rect(i, &tx, &ty, &tw, &th);
        const char *name = i == ABOUT_PAGE ? "About" : plat_page_name(i);
        if (i == settings_page) {
            fill(tx, ty, tw - 2, th, C_FACE);
            frame(tx, ty, tw - 2, th, C_BLACK);
        } else {
            fill(tx, ty + th - 1, tw - 2, 1, C_SHADOW);
        }
        text(tx + (tw - 2 - text_width(name)) / 2, ty + (th - 16) / 2, name,
             i == settings_page ? C_BLACK : C_GRAY_TEXT);
    }

    int rows[64], n = page_rows(settings_page, rows, 64);
    int vx = x + SET_VX, vw = x + w - 12 - vx;
    if (settings_page == ABOUT_PAGE) {
        char head[64];
        snprintf(head, sizeof head, "MicroMan port %s", plat_version());
        text(x + (w - text_width(head)) / 2, y + SET_TOP + 4, head, C_BLACK);
        for (int i = 0; i < ABOUT_LINES; i++)
            text(x + (w - text_width(about_lines[i])) / 2, y + SET_TOP + 4 + i * 18, about_lines[i],
                 C_BLACK);
        int lx, ly, lw, lh;
        about_link_rect(&lx, &ly, &lw, &lh);
        int sel = settings_sel == 0;
        fill(lx, ly, lw, lh, sel ? C_HILITE : C_WHITE);
        frame(lx, ly, lw, lh, sel ? C_BLACK : C_SHADOW);
        text(lx + 12, ly + (lh - 16) / 2, ABOUT_URL, sel ? C_WHITE : C_HILITE);
        n = 1;
    }
    for (int r = 0; r < n && settings_page != ABOUT_PAGE; r++) {
        int i = rows[r];
        int ry = y + SET_TOP + r * SET_ROW;
        int sel = r == settings_sel, ed = plat_setting_editable(i);
        int slots = plat_setting_slots(i);
        if (sel)
            fill(x + 8, ry, w - 16, SET_ROW - 2, slots ? C_FACE : C_HILITE);
        uint32_t c = sel && !slots ? C_WHITE : C_BLACK;
        text_n(x + 16, ry + (SET_ROW - 18) / 2, plat_setting_name(i),
               fit_chars(plat_setting_name(i), SET_VX - 20), c);
        char v[128];
        if (slots) {
            for (int k = 0; k < slots; k++) {
                int sx, sw;
                slot_rect(x, w, ry, k, &sx, &sw);
                int here = sel && k == settings_slot, waiting = plat_setting_capturing(i) == k;
                fill(sx, ry + 1, sw, SET_ROW - 4, waiting ? C_CAPTION : here ? C_HILITE : C_WHITE);
                frame(sx, ry + 1, sw, SET_ROW - 4, here ? C_BLACK : C_SHADOW);
                plat_setting_slot_value(i, k, v, sizeof v);
                int tw = text_width(v);
                if (tw > sw - 6)
                    tw = sw - 6;
                text_n(sx + (sw - tw) / 2, ry + (SET_ROW - 18) / 2, v, fit_chars(v, sw - 6),
                       here && !waiting ? C_WHITE : C_BLACK);
            }
            continue;
        }
        plat_setting_value(i, v, sizeof v);
        uint32_t vc = ed ? c : sel ? C_FACE : C_GRAY_TEXT;
        int tw = text_width(v);
        if (tw > vw - 40)
            tw = vw - 40;
        text_n(vx + (vw - tw) / 2, ry + (SET_ROW - 18) / 2, v, fit_chars(v, vw - 40), vc);
        if (ed) {
            /* arrows: left lowers, right raises */
            int ay = ry + SET_ROW / 2 - 1;
            for (int k = 0; k < 5; k++) {
                fill(vx + 4 + k, ay - k, 1, 2 * k + 1, c);
                fill(vx + vw - 5 - k, ay - k, 1, 2 * k + 1, c);
            }
        }
    }

    /* what the keys do here */
    int bx, by, bw, bh;
    settings_done_rect(&bx, &by, &bw, &bh);
    int row = settings_sel < n ? rows[settings_sel] : -1;
    const char *hint = settings_page == ABOUT_PAGE
        ? "Enter or A: open the page in the browser   Tab, LB, RB: pages"
        : row >= 0 && plat_setting_capturing(row) >= 0
        ? "Press the key or button to use (Esc leaves it as it was)"
        : row >= 0 && plat_setting_slots(row)
        ? "Enter or A: change   Backspace: clear   Tab, LB, RB: pages"
        : "Left and right change it   Tab, LB, RB: other pages";
    text(x + (w - text_width(hint)) / 2, by - 22, hint, C_GRAY_TEXT);

    int pressed = settings_pressed == n;
    bevel(bx, by, bw, bh, pressed);
    frame(bx - 1, by - 1, bw + 2, bh + 2, C_BLACK);
    text(bx + (bw - text_width("Done")) / 2 + pressed, by + (bh - 16) / 2 + pressed, "Done", C_BLACK);
    if (settings_sel == n)
        frame(bx + 4, by + 3, bw - 8, bh - 6, C_SHADOW);
}

/* --- from the platform ------------------------------------------------------------------------ */

int ui_modal(void) { return dlg != NULL || mbox != NULL; }
int ui_active(void) { return menu_open || dlg != NULL || mbox != NULL || settings_up; }

int ui_key_char(int vk)
{
    if (vk >= 'A' && vk <= 'Z') {
        if (w16_key_is_down(VK_CONTROL))
            return vk - 'A' + 1;
        return w16_key_is_down(VK_SHIFT) ? vk : vk + 32;
    }
    if (vk >= '0' && vk <= '9')
        return vk;
    if (vk == VK_SPACE || vk == VK_RETURN || vk == VK_BACK || vk == VK_ESCAPE || vk == VK_TAB)
        return vk;
    return 0;
}

int ui_key(int vk, int down)
{
    if (!down)
        return ui_active();
    if (mbox)
        return mbox_key(vk);
    if (settings_up)
        return settings_key(vk);
    if (dlg)
        return dialog_key(dlg, vk);
    if (menu_open)
        return menu_key(vk);
    return 0;
}

void ui_text(const char *s)
{
    if (!mbox && dlg)
        dialog_text(dlg, s);
}

int ui_mouse(int x, int y, int button, int down)
{
    (void)button;
    if (mbox)
        return mbox_mouse(x, y, down);
    if (settings_up)
        return settings_mouse(x, y, down);
    if (dlg)
        return dialog_mouse(dlg, x, y, down);
    if (menu_open)
        return menu_mouse(x, y, down);
    return 0;
}

int ui_render(uint32_t *argb)
{
    /* the on-screen keyboard follows the focused edit box */
    plat_text_input(!mbox && !settings_up && dlg && dlg->focus >= 0 && dlg->focus < dlg->nctl
                    && dlg->ctl[dlg->focus].type == CT_EDIT && !dlg->ctl[dlg->focus].readonly);
    int any = ui_active() || (status[0] && (int32_t)(status_until - plat_ticks()) > 0);
    if (!any)
        return 0;
    cv = argb;
    memset(cv, 0, sizeof(uint32_t) * UI_W * UI_H);
    if (dlg) {
        /* the dialogs under the top one too */
        Dialog *stack[8];
        int n = 0;
        for (Dialog *d = dlg; d && n < 8; d = d->prev)
            stack[n++] = d;
        for (int i = n - 1; i >= 0; i--)
            dialog_draw(stack[i], i == 0);
    }
    if (menu_open && the_menu)
        menu_draw();
    if (settings_up)
        settings_draw();
    if (mbox)
        mbox_draw();
    if (!ui_active() && status[0]) {
        int w = text_width(status) + 16;
        fill((UI_W - w) / 2, UI_H - 40, w, 22, 0xc0000000u);
        text((UI_W - w) / 2 + 8, UI_H - 37, status, C_WHITE);
    }
    return 1;
}
