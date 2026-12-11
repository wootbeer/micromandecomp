/* platform.c: the program around the game: finding the game files, the SDL window and what is shown
 * in it, keyboard, mouse and gamepads, the port's settings and the log. main() is here; it starts
 * the game's own WinMain. */
#include "w16_int.h"
#include "sound.h"
#include "ui.h"

#include <SDL.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#ifdef _WIN32
#define PATH_SEP '\\'
#else
#define PATH_SEP '/'
#endif

#define PORT_VERSION "0.1.0"

int WinMain(HINSTANCE inst, HINSTANCE prev, LPSTR cmdline, int show);

static SDL_Window *window;
static SDL_Renderer *renderer;
static SDL_Texture *game_tex, *ui_tex;
static int tex_w, tex_h;
static uint32_t *pixels;
static uint32_t ui_pixels[UI_W * UI_H];
static FILE *log_file;
static char port_ini[1100];
static int quit_requested;

static struct {
    int fullscreen;
    int scale;                  /* 0 keep aspect, 1 whole multiples, 2 stretch */
    int smooth;
    SoundSettings sound;
} cfg = {0, 0, 0, {100, 100, 100, ""}};

/* --- log -------------------------------------------------------------------------------------- */

void plat_log(const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    if (log_file) {
        vfprintf(log_file, fmt, ap);
        fputc('\n', log_file);
        fflush(log_file);
    }
    va_end(ap);
#ifndef NDEBUG
    va_start(ap, fmt);
    vfprintf(stderr, fmt, ap);
    fputc('\n', stderr);
    va_end(ap);
#endif
}

void plat_fatal(const char *fmt, ...)
{
    char buf[1024];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    plat_log("error: %s", buf);
    fprintf(stderr, "MicroMan: %s\n", buf);
    SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "MicroMan", buf, window);
    exit(1);
}

uint32_t plat_ticks(void) { return SDL_GetTicks(); }
void plat_wait(uint32_t ms) { if (ms) SDL_Delay(ms); }

/* --- settings --------------------------------------------------------------------------------- */

static int ini_int(const char *key, int def)
{
    char buf[64];
    return w16_ini_get(port_ini, "Port", key, buf, sizeof buf) ? atoi(buf) : def;
}

static void ini_put_int(const char *key, int v)
{
    char buf[32];
    snprintf(buf, sizeof buf, "%d", v);
    w16_ini_set(port_ini, "Port", key, buf);
}

static void load_settings(void)
{
    cfg.fullscreen = ini_int("Fullscreen", cfg.fullscreen);
    cfg.scale = ini_int("Scale", cfg.scale);
    cfg.smooth = ini_int("Smooth", cfg.smooth);
    cfg.sound.master = ini_int("Volume", 100);
    cfg.sound.music = ini_int("MusicVolume", 100);
    cfg.sound.effects = ini_int("EffectsVolume", 100);
    w16_ini_get(port_ini, "Port", "SoundFont", cfg.sound.soundfont, sizeof cfg.sound.soundfont);
}

static void save_settings(void)
{
    ini_put_int("Fullscreen", cfg.fullscreen);
    ini_put_int("Scale", cfg.scale);
    ini_put_int("Smooth", cfg.smooth);
    ini_put_int("Volume", cfg.sound.master);
    ini_put_int("MusicVolume", cfg.sound.music);
    ini_put_int("EffectsVolume", cfg.sound.effects);
}

/* --- the settings panel's rows (ui.c draws it) ----------------------------------------------- */

static void apply_display(void);

enum { SET_DISPLAY, SET_PICTURE, SET_FILTER, SET_VOLUME, SET_MUSIC_VOL, SET_EFFECTS_VOL, SET_MUSIC,
       SET_COUNT };

int plat_setting_count(void) { return SET_COUNT; }

const char *plat_setting_name(int i)
{
    static const char *names[SET_COUNT] = {"Display", "Picture size", "Picture filter", "Volume",
                                           "Music volume", "Effects volume", "Music played by"};
    return i >= 0 && i < SET_COUNT ? names[i] : "";
}

void plat_setting_value(int i, char *buf, size_t size)
{
    static const char *picture[] = {"Fit the window", "Whole multiples", "Fill the window"};
    switch (i) {
    case SET_DISPLAY: snprintf(buf, size, "%s", cfg.fullscreen ? "Full screen" : "Window"); break;
    case SET_PICTURE: snprintf(buf, size, "%s", picture[cfg.scale >= 0 && cfg.scale < 3 ? cfg.scale : 0]); break;
    case SET_FILTER: snprintf(buf, size, "%s", cfg.smooth ? "Smooth" : "Sharp pixels"); break;
    case SET_VOLUME: snprintf(buf, size, "%d%%", cfg.sound.master); break;
    case SET_MUSIC_VOL: snprintf(buf, size, "%d%%", cfg.sound.music); break;
    case SET_EFFECTS_VOL: snprintf(buf, size, "%d%%", cfg.sound.effects); break;
    case SET_MUSIC: snprintf(buf, size, "%s", sound_music_name()); break;
    default: buf[0] = 0;
    }
}

int plat_setting_editable(int i)
{
#ifdef __ANDROID__
    if (i == SET_DISPLAY)
        return 0;               /* always full screen */
#endif
    return i >= 0 && i < SET_MUSIC;
}

static int step_volume(int v, int dir)
{
    v += dir * 10;
    return v < 0 ? 0 : v > 100 ? 100 : v;
}

void plat_setting_change(int i, int dir)
{
    switch (i) {
    case SET_DISPLAY:
        cfg.fullscreen = !cfg.fullscreen;
        apply_display();
        break;
    case SET_PICTURE: cfg.scale = (cfg.scale + 3 + dir) % 3; break;
    case SET_FILTER: cfg.smooth = !cfg.smooth; break;
    case SET_VOLUME: cfg.sound.master = step_volume(cfg.sound.master, dir); break;
    case SET_MUSIC_VOL: cfg.sound.music = step_volume(cfg.sound.music, dir); break;
    case SET_EFFECTS_VOL: cfg.sound.effects = step_volume(cfg.sound.effects, dir); break;
    }
    sound_configure(&cfg.sound);
    w16_screen_dirty();
}

void plat_settings_save(void) { save_settings(); }

/* --- finding the game ------------------------------------------------------------------------- */

static int has_game(const char *dir)
{
    char path[1100];
    snprintf(path, sizeof path, "%s%cMICRO1.EXE", dir, PATH_SEP);
    struct stat st;
    if (stat(path, &st) == 0)
        return 1;
    snprintf(path, sizeof path, "%s%cmicro1.exe", dir, PATH_SEP);
    return stat(path, &st) == 0;
}

static int find_game(const char *arg, char *out, size_t size)
{
    char *base = SDL_GetBasePath();
    const char *env = getenv("MICROMAN_DIR");
    char cand[8][1100];
    int n = 0;
    if (arg)
        snprintf(cand[n++], sizeof cand[0], "%s", arg);
    if (env)
        snprintf(cand[n++], sizeof cand[0], "%s", env);
    snprintf(cand[n++], sizeof cand[0], ".");
    snprintf(cand[n++], sizeof cand[0], "gamefiles");
#ifdef __ANDROID__
    /* where the app's setup screen copies the player's files */
    if (SDL_AndroidGetInternalStoragePath())
        snprintf(cand[n++], sizeof cand[0], "%s/gamefiles", SDL_AndroidGetInternalStoragePath());
#endif
    if (base) {
        snprintf(cand[n++], sizeof cand[0], "%s", base);
        snprintf(cand[n++], sizeof cand[0], "%sgamefiles", base);
        snprintf(cand[n++], sizeof cand[0], "%s..%cgamefiles", base, PATH_SEP);
        SDL_free(base);
    }
    for (int i = 0; i < n; i++) {
        size_t l = strlen(cand[i]);
        while (l > 1 && (cand[i][l - 1] == '/' || cand[i][l - 1] == '\\'))
            cand[i][--l] = 0;
        if (has_game(cand[i])) {
            snprintf(out, size, "%s", cand[i]);
            return 1;
        }
    }
    return 0;
}

/* --- the window ------------------------------------------------------------------------------- */

/* the window icon, from the EXE's first ICON resource (32x32, 16 colours, with its mask) */
static void set_icon(void)
{
    const W16Res *r = w16_resource("ICON", "#1");
    if (!r || r->size < 40 + 64 + 512 + 128)
        return;
    const uint8_t *b = r->data;
    if (b[0] != 40 || b[4] != 32 || b[14] != 4)
        return;
    const uint8_t *pal = b + 40, *xorb = pal + 64, *andb = xorb + 512;
    SDL_Surface *s = SDL_CreateRGBSurfaceWithFormat(0, 32, 32, 32, SDL_PIXELFORMAT_ARGB8888);
    if (!s)
        return;
    for (int y = 0; y < 32; y++)
        for (int x = 0; x < 32; x++) {
            int row = 31 - y;
            int idx = (xorb[row * 16 + x / 2] >> (x & 1 ? 0 : 4)) & 15;
            int transparent = (andb[row * 4 + x / 8] >> (7 - (x & 7))) & 1;
            const uint8_t *q = pal + idx * 4;
            ((uint32_t *)s->pixels)[y * 32 + x] =
                transparent ? 0 : 0xff000000u | q[2] << 16 | q[1] << 8 | q[0];
        }
    SDL_SetWindowIcon(window, s);
    SDL_FreeSurface(s);
}

static void make_window(void)
{
    int cw, ch;
    w16_client_size(&cw, &ch);
    if (cw <= 0 || ch <= 0) {
        cw = 632;
        ch = 434;
    }
    window = SDL_CreateWindow("MicroMan - Adventure 1", SDL_WINDOWPOS_CENTERED,
                              SDL_WINDOWPOS_CENTERED, cw * 2, ch * 2,
                              SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI |
                                  (cfg.fullscreen ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0));
    if (!window)
        plat_fatal("cannot open a window: %s", SDL_GetError());
    renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!renderer)
        renderer = SDL_CreateRenderer(window, -1, 0);
    if (!renderer)
        plat_fatal("cannot draw in the window: %s", SDL_GetError());
    SDL_RendererInfo ri;
    SDL_GetRendererInfo(renderer, &ri);
    plat_log("renderer: %s", ri.name);
    ui_tex = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, UI_W,
                               UI_H);
    SDL_SetTextureBlendMode(ui_tex, SDL_BLENDMODE_BLEND);
    set_icon();
}

static void apply_display(void)
{
    if (window)
        SDL_SetWindowFullscreen(window, cfg.fullscreen ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0);
}

static void toggle_fullscreen(void)
{
    cfg.fullscreen = !cfg.fullscreen;
    apply_display();
    save_settings();
}

/* where the game picture goes in the window */
static void picture_rect(SDL_Rect *r, int pw, int ph)
{
    int ww, wh;
    SDL_GetRendererOutputSize(renderer, &ww, &wh);
    if (cfg.scale == 2) {
        *r = (SDL_Rect){0, 0, ww, wh};
        return;
    }
    double s = (double)ww / pw < (double)wh / ph ? (double)ww / pw : (double)wh / ph;
    if (cfg.scale == 1 && s >= 1.0)
        s = (int)s;
    r->w = (int)(pw * s);
    r->h = (int)(ph * s);
    r->x = (ww - r->w) / 2;
    r->y = (wh - r->h) / 2;
}

static void touch_draw(void);
static void key_event(int vk, int down, int repeat);

/* what the window shows, as drawn (for test scripts: the next frame, before it is presented) */
static char pending_shot[512];

static void write_shot(const char *file)
{
    int ww, wh;
    SDL_GetRendererOutputSize(renderer, &ww, &wh);
    SDL_Surface *s = SDL_CreateRGBSurfaceWithFormat(0, ww, wh, 32, SDL_PIXELFORMAT_ARGB8888);
    if (!s)
        return;
    if (SDL_RenderReadPixels(renderer, NULL, SDL_PIXELFORMAT_ARGB8888, s->pixels, s->pitch) == 0) {
        SDL_SaveBMP(s, file);
        plat_log("screenshot %s", file);
    }
    SDL_FreeSurface(s);
}

void plat_present(void)
{
    if (!window)
        make_window();
    int cw, ch;
    w16_client_size(&cw, &ch);
    if (cw <= 0 || ch <= 0)
        return;
    if (!game_tex || tex_w != cw || tex_h != ch) {
        if (game_tex)
            SDL_DestroyTexture(game_tex);
        game_tex = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING,
                                     cw, ch);
        tex_w = cw;
        tex_h = ch;
        free(pixels);
        pixels = malloc(sizeof(uint32_t) * cw * ch);
    }
    SDL_SetTextureScaleMode(game_tex, cfg.smooth ? SDL_ScaleModeLinear : SDL_ScaleModeNearest);
    const uint8_t *scr = w16_screen();
    const PALETTEENTRY *pal = w16_system_palette();
    uint32_t lut[256];
    for (int i = 0; i < 256; i++)
        lut[i] = 0xff000000u | pal[i].peRed << 16 | pal[i].peGreen << 8 | pal[i].peBlue;
    for (int i = 0; i < cw * ch; i++)
        pixels[i] = lut[scr[i]];
    SDL_UpdateTexture(game_tex, NULL, pixels, cw * 4);
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderClear(renderer);
    SDL_Rect r;
    picture_rect(&r, cw, ch);
    SDL_RenderCopy(renderer, game_tex, NULL, &r);
    if (ui_render(ui_pixels)) {
        SDL_UpdateTexture(ui_tex, NULL, ui_pixels, UI_W * 4);
        SDL_Rect u;
        picture_rect(&u, UI_W, UI_H);
        SDL_RenderCopy(renderer, ui_tex, NULL, &u);
    }
    touch_draw();
    if (pending_shot[0]) {
        write_shot(pending_shot);
        pending_shot[0] = 0;
    }
    SDL_RenderPresent(renderer);
}

/* --- touch controls --------------------------------------------------------------------------- */

/* On a touch screen: a d-pad at the bottom left, jump and fire at the bottom right, the menu at the
 * top right, drawn over the edges of the screen once it has been touched (and hidden again by a key
 * or a gamepad). In menus and dialogs a finger is the mouse. */
enum { TC_NONE, TC_DPAD, TC_JUMP, TC_FIRE, TC_MENU, TC_UI };

static int touch_shown;
static struct {
    SDL_FingerID id;
    int used, ctl;
    int keys[2];                /* the d-pad's keys held by this finger */
} fingers[10];

typedef struct { float x, y, r; } Circle;

/* where the controls are, in renderer pixels */
static void touch_layout(Circle *dpad, Circle *jump, Circle *fire, Circle *menu)
{
    int ww, wh;
    SDL_GetRendererOutputSize(renderer, &ww, &wh);
    float u = (float)(ww < wh ? ww : wh) / 6.0f;
    *dpad = (Circle){1.25f * u, wh - 1.25f * u, 1.0f * u};
    *jump = (Circle){ww - 0.85f * u, wh - 1.75f * u, 0.55f * u};
    *fire = (Circle){ww - 1.95f * u, wh - 0.85f * u, 0.55f * u};
    *menu = (Circle){ww - 0.55f * u, 0.55f * u, 0.35f * u};
}

static void draw_disc(float cx, float cy, float r, SDL_Color c)
{
    SDL_Vertex v[3 * 32];
    for (int i = 0; i < 32; i++) {
        float a0 = i * 6.2831853f / 32, a1 = (i + 1) * 6.2831853f / 32;
        v[i * 3] = (SDL_Vertex){{cx, cy}, c, {0, 0}};
        v[i * 3 + 1] = (SDL_Vertex){{cx + r * SDL_cosf(a0), cy + r * SDL_sinf(a0)}, c, {0, 0}};
        v[i * 3 + 2] = (SDL_Vertex){{cx + r * SDL_cosf(a1), cy + r * SDL_sinf(a1)}, c, {0, 0}};
    }
    SDL_RenderGeometry(renderer, NULL, v, 3 * 32, NULL, 0);
}

static void draw_tri(float x0, float y0, float x1, float y1, float x2, float y2, SDL_Color c)
{
    SDL_Vertex v[3] = {{{x0, y0}, c, {0, 0}}, {{x1, y1}, c, {0, 0}}, {{x2, y2}, c, {0, 0}}};
    SDL_RenderGeometry(renderer, NULL, v, 3, NULL, 0);
}

static int ctl_held(int ctl)
{
    for (int i = 0; i < 10; i++)
        if (fingers[i].used && fingers[i].ctl == ctl)
            return 1;
    return 0;
}

static int dpad_held(int vk)
{
    for (int i = 0; i < 10; i++)
        if (fingers[i].used && fingers[i].ctl == TC_DPAD && (fingers[i].keys[0] == vk || fingers[i].keys[1] == vk))
            return 1;
    return 0;
}

static void touch_draw(void)
{
    if (!touch_shown || ui_active())
        return;
    Circle dp, ju, fi, me;
    touch_layout(&dp, &ju, &fi, &me);
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    SDL_Color base = {0, 0, 0, 90}, mark = {255, 255, 255, 150}, lit = {255, 255, 255, 230};
    draw_disc(dp.x, dp.y, dp.r, base);
    float a = dp.r * 0.62f, b = dp.r * 0.2f, t = dp.r * 0.9f;
    draw_tri(dp.x - t, dp.y, dp.x - a, dp.y - b, dp.x - a, dp.y + b, dpad_held(VK_LEFT) ? lit : mark);
    draw_tri(dp.x + t, dp.y, dp.x + a, dp.y - b, dp.x + a, dp.y + b, dpad_held(VK_RIGHT) ? lit : mark);
    draw_tri(dp.x, dp.y - t, dp.x - b, dp.y - a, dp.x + b, dp.y - a, dpad_held(VK_UP) ? lit : mark);
    draw_tri(dp.x, dp.y + t, dp.x - b, dp.y + a, dp.x + b, dp.y + a, dpad_held(VK_DOWN) ? lit : mark);
    /* jump: an up arrow; fire: a dot */
    draw_disc(ju.x, ju.y, ju.r, ctl_held(TC_JUMP) ? (SDL_Color){255, 255, 255, 120} : base);
    draw_tri(ju.x, ju.y - ju.r * 0.5f, ju.x - ju.r * 0.45f, ju.y + ju.r * 0.3f, ju.x + ju.r * 0.45f,
             ju.y + ju.r * 0.3f, mark);
    draw_disc(fi.x, fi.y, fi.r, ctl_held(TC_FIRE) ? (SDL_Color){255, 255, 255, 120} : base);
    draw_disc(fi.x, fi.y, fi.r * 0.3f, mark);
    /* menu: three bars */
    draw_disc(me.x, me.y, me.r, base);
    SDL_SetRenderDrawColor(renderer, mark.r, mark.g, mark.b, mark.a);
    for (int i = -1; i <= 1; i++) {
        SDL_FRect bar = {me.x - me.r * 0.5f, me.y + i * me.r * 0.35f - me.r * 0.07f, me.r, me.r * 0.14f};
        SDL_RenderFillRectF(renderer, &bar);
    }
}

static void mouse_event(int x, int y, int button, int down);

static void dpad_keys(float dx, float dy, float r, int keys[2])
{
    float dz = r * 0.25f;
    keys[0] = dx < -dz ? VK_LEFT : dx > dz ? VK_RIGHT : 0;
    keys[1] = dy < -dz * 1.6f ? VK_UP : dy > dz * 1.6f ? VK_DOWN : 0;
}

/* a finger's position in window coordinates, for the mouse */
static void finger_window_pos(float nx, float ny, int *x, int *y)
{
    int lw, lh;
    SDL_GetWindowSize(window, &lw, &lh);
    *x = (int)(nx * lw);
    *y = (int)(ny * lh);
}

static void touch_event(const SDL_TouchFingerEvent *e)
{
    int ww, wh;
    SDL_GetRendererOutputSize(renderer, &ww, &wh);
    float px = e->x * ww, py = e->y * wh;
    int slot = -1;
    for (int i = 0; i < 10; i++)
        if (fingers[i].used && fingers[i].id == e->fingerId)
            slot = i;
    if (e->type == SDL_FINGERDOWN) {
        touch_shown = 1;
        if (slot < 0)
            for (int i = 0; i < 10 && slot < 0; i++)
                if (!fingers[i].used)
                    slot = i;
        if (slot < 0)
            return;
        memset(&fingers[slot], 0, sizeof fingers[slot]);
        fingers[slot].used = 1;
        fingers[slot].id = e->fingerId;
        if (ui_active()) {
            int x, y;
            finger_window_pos(e->x, e->y, &x, &y);
            fingers[slot].ctl = TC_UI;
            mouse_event(x, y, SDL_BUTTON_LEFT, 1);
            return;
        }
        Circle dp, ju, fi, me;
        touch_layout(&dp, &ju, &fi, &me);
#define NEAR(c, k) ((px - (c).x) * (px - (c).x) + (py - (c).y) * (py - (c).y) < (c).r * (c).r * (k) * (k))
        if (NEAR(me, 1.4f)) {
            fingers[slot].ctl = TC_MENU;
            ui_open_menu();
        } else if (NEAR(ju, 1.35f)) {
            fingers[slot].ctl = TC_JUMP;
            key_event(VK_SPACE, 1, 0);
        } else if (NEAR(fi, 1.35f)) {
            fingers[slot].ctl = TC_FIRE;
            key_event(VK_INSERT, 1, 0);
        } else if (NEAR(dp, 1.6f) || px < ww / 2) {
            /* the d-pad, or anywhere on the left half */
            fingers[slot].ctl = TC_DPAD;
            dpad_keys(px - dp.x, py - dp.y, dp.r, fingers[slot].keys);
            for (int k = 0; k < 2; k++)
                key_event(fingers[slot].keys[k], 1, 0);
        }
#undef NEAR
        return;
    }
    if (slot < 0)
        return;
    if (fingers[slot].ctl == TC_UI) {
        int x, y;
        finger_window_pos(e->x, e->y, &x, &y);
        if (e->type == SDL_FINGERUP) {
            mouse_event(x, y, SDL_BUTTON_LEFT, 0);
            fingers[slot].used = 0;
        }
        return;
    }
    if (fingers[slot].ctl == TC_DPAD) {
        int nk[2] = {0, 0};
        if (e->type == SDL_FINGERMOTION) {
            Circle dp, ju, fi, me;
            touch_layout(&dp, &ju, &fi, &me);
            dpad_keys(px - dp.x, py - dp.y, dp.r, nk);
        }
        for (int k = 0; k < 2; k++)
            if (fingers[slot].keys[k] != nk[k]) {
                key_event(fingers[slot].keys[k], 0, 0);
                key_event(nk[k], 1, 0);
                fingers[slot].keys[k] = nk[k];
            }
    } else if (e->type == SDL_FINGERUP) {
        if (fingers[slot].ctl == TC_JUMP)
            key_event(VK_SPACE, 0, 0);
        else if (fingers[slot].ctl == TC_FIRE)
            key_event(VK_INSERT, 0, 0);
    }
    if (e->type == SDL_FINGERUP)
        fingers[slot].used = 0;
}

/* the on-screen keyboard, only while a dialog's edit box has the focus */
void plat_text_input(int on)
{
    static int now = -1;
    if (!SDL_HasScreenKeyboardSupport() || on == now)
        return;
    now = on;
    if (on)
        SDL_StartTextInput();
    else
        SDL_StopTextInput();
}

/* --- test scripts ----------------------------------------------------------------------------
 * MICROMAN_SCRIPT names a file of lines "ms action": at ms milliseconds after the start, do the
 * action: "shot FILE.bmp" (the window's picture), "key VK" / "keydown VK" / "keyup VK" (a number or
 * a letter), "cmd ID" (a menu command), "finger down|move|up ID X Y" (a touch, X and Y
 * from 0 to 1), "quit". For checking the port against the original. */

typedef struct {
    uint32_t at;
    char action[16];
    char arg[256];
} ScriptStep;
static ScriptStep *script;
static int script_len, script_pos;
static uint32_t script_start;

static void script_load(void)
{
    const char *path = getenv("MICROMAN_SCRIPT");
    FILE *f;
    char line[300];
    if (!path || !(f = fopen(path, "r")))
        return;
    while (fgets(line, sizeof line, f)) {
        ScriptStep st = {0};
        if (sscanf(line, "%u %15s %255[^\n]", &st.at, st.action, st.arg) < 2)
            continue;
        script = realloc(script, sizeof *script * (script_len + 1));
        script[script_len++] = st;
    }
    fclose(f);
    script_start = SDL_GetTicks();
}

static void save_shot(const char *file)
{
    snprintf(pending_shot, sizeof pending_shot, "%s", file);
    plat_present();
}

static void key_event(int vk, int down, int repeat);

static int vk_from(const char *a)
{
    if (a[0] && !a[1])
        return a[0] >= 'a' && a[0] <= 'z' ? a[0] - 32 : a[0];
    return (int)strtol(a, NULL, 0);
}

static void script_run(void)
{
    uint32_t now = SDL_GetTicks() - script_start;
    while (script_pos < script_len && script[script_pos].at <= now) {
        ScriptStep *st = &script[script_pos++];
        if (!strcmp(st->action, "shot"))
            save_shot(st->arg);
        else if (!strcmp(st->action, "key"))
            key_event(vk_from(st->arg), 1, 0), key_event(vk_from(st->arg), 0, 0);
        else if (!strcmp(st->action, "keydown"))
            key_event(vk_from(st->arg), 1, 0);
        else if (!strcmp(st->action, "keyup"))
            key_event(vk_from(st->arg), 0, 0);
        else if (!strcmp(st->action, "cmd") && w16_main_window())
            w16_post((HWND)w16_main_window(), WM_COMMAND, (WPARAM)atoi(st->arg), 0);
        else if (!strcmp(st->action, "finger")) {
            /* "finger down|move|up ID X Y", X and Y from 0 to 1 across the window */
            char what[8] = "";
            int id = 0;
            float fx = 0, fy = 0;
            if (sscanf(st->arg, "%7s %d %f %f", what, &id, &fx, &fy) == 4) {
                SDL_Event f;
                SDL_zero(f);
                f.type = !strcmp(what, "down") ? SDL_FINGERDOWN : !strcmp(what, "up") ? SDL_FINGERUP
                                                                                       : SDL_FINGERMOTION;
                f.tfinger.touchId = 1;
                f.tfinger.fingerId = id;
                f.tfinger.x = fx;
                f.tfinger.y = fy;
                f.tfinger.pressure = 1;
                SDL_PushEvent(&f);
            }
        }
        else if (!strcmp(st->action, "quit"))
            quit_requested = 1;
    }
}

/* --- input ------------------------------------------------------------------------------------ */

static int vk_of(SDL_Scancode sc)
{
    if (sc >= SDL_SCANCODE_A && sc <= SDL_SCANCODE_Z)
        return 'A' + (sc - SDL_SCANCODE_A);
    if (sc >= SDL_SCANCODE_1 && sc <= SDL_SCANCODE_9)
        return '1' + (sc - SDL_SCANCODE_1);
    if (sc >= SDL_SCANCODE_F1 && sc <= SDL_SCANCODE_F12)
        return VK_F1 + (sc - SDL_SCANCODE_F1);
    switch (sc) {
    case SDL_SCANCODE_0: return '0';
    case SDL_SCANCODE_LEFT: case SDL_SCANCODE_KP_4: return VK_LEFT;
    case SDL_SCANCODE_RIGHT: case SDL_SCANCODE_KP_6: return VK_RIGHT;
    case SDL_SCANCODE_UP: case SDL_SCANCODE_KP_8: return VK_UP;
    case SDL_SCANCODE_DOWN: case SDL_SCANCODE_KP_2: return VK_DOWN;
    case SDL_SCANCODE_INSERT: case SDL_SCANCODE_KP_0: return VK_INSERT;
    case SDL_SCANCODE_DELETE: case SDL_SCANCODE_KP_PERIOD: return VK_DELETE;
    case SDL_SCANCODE_HOME: case SDL_SCANCODE_KP_7: return VK_HOME;
    case SDL_SCANCODE_END: case SDL_SCANCODE_KP_1: return VK_END;
    case SDL_SCANCODE_PAGEUP: case SDL_SCANCODE_KP_9: return VK_PRIOR;
    case SDL_SCANCODE_PAGEDOWN: case SDL_SCANCODE_KP_3: return VK_NEXT;
    case SDL_SCANCODE_KP_5: return VK_CLEAR;
    case SDL_SCANCODE_SPACE: return VK_SPACE;
    case SDL_SCANCODE_RETURN: case SDL_SCANCODE_KP_ENTER: return VK_RETURN;
    case SDL_SCANCODE_ESCAPE: case SDL_SCANCODE_AC_BACK: return VK_ESCAPE;
    case SDL_SCANCODE_TAB: return VK_TAB;
    case SDL_SCANCODE_BACKSPACE: return VK_BACK;
    case SDL_SCANCODE_LSHIFT: case SDL_SCANCODE_RSHIFT: return VK_SHIFT;
    case SDL_SCANCODE_LCTRL: case SDL_SCANCODE_RCTRL: return VK_CONTROL;
    case SDL_SCANCODE_LALT: case SDL_SCANCODE_RALT: return VK_MENU;
    case SDL_SCANCODE_PAUSE: return VK_PAUSE;
    default: return 0;
    }
}

/* a key (or a gamepad button standing for one) */
static void key_event(int vk, int down, int repeat)
{
    if (!vk)
        return;
    if (ui_active()) {
        w16_key(vk, down);      /* keeps the shift and control state; the game does not see it */
        ui_key(vk, down);
        return;
    }
    if (down && !repeat && vk == VK_F9) {
        ui_open_settings();
        return;
    }
    if (down && !repeat && (vk == VK_F10 || vk == VK_ESCAPE)) {
        /* the menu bar (Esc was the original's boss key, which minimised the game) */
        ui_open_menu();
        return;
    }
    if (repeat && down) {
        /* auto-repeat: the game gets WM_KEYDOWN again, the key stays down */
        w16_key(vk, 1);
        return;
    }
    w16_key(vk, down);
}

static SDL_GameController *pads[4];

static void pad_open(int index)
{
    for (int i = 0; i < 4; i++)
        if (!pads[i]) {
            pads[i] = SDL_GameControllerOpen(index);
            if (pads[i])
                plat_log("gamepad: %s", SDL_GameControllerName(pads[i]));
            return;
        }
}

static int pad_vk(int button)
{
    int in_ui = ui_active();
    switch (button) {
    case SDL_CONTROLLER_BUTTON_DPAD_LEFT: return VK_LEFT;
    case SDL_CONTROLLER_BUTTON_DPAD_RIGHT: return VK_RIGHT;
    case SDL_CONTROLLER_BUTTON_DPAD_UP: return VK_UP;
    case SDL_CONTROLLER_BUTTON_DPAD_DOWN: return VK_DOWN;
    case SDL_CONTROLLER_BUTTON_A: return in_ui ? VK_RETURN : VK_SPACE;
    case SDL_CONTROLLER_BUTTON_B: return in_ui ? VK_ESCAPE : VK_INSERT;
    case SDL_CONTROLLER_BUTTON_X: return in_ui ? VK_SPACE : VK_INSERT;
    case SDL_CONTROLLER_BUTTON_Y: return in_ui ? VK_ESCAPE : 0;
    case SDL_CONTROLLER_BUTTON_RIGHTSHOULDER: return in_ui ? VK_TAB : VK_INSERT;
    case SDL_CONTROLLER_BUTTON_LEFTSHOULDER: return in_ui ? 0 : VK_SPACE;
    }
    return 0;
}

static int stick_x, stick_y;    /* -1, 0, 1 */

static void stick(int axis, int value)
{
    int d = value < -16000 ? -1 : value > 16000 ? 1 : 0;
    int *cur = axis == SDL_CONTROLLER_AXIS_LEFTX ? &stick_x : &stick_y;
    if (d == *cur)
        return;
    int neg = axis == SDL_CONTROLLER_AXIS_LEFTX ? VK_LEFT : VK_UP;
    int pos = axis == SDL_CONTROLLER_AXIS_LEFTX ? VK_RIGHT : VK_DOWN;
    if (*cur < 0)
        key_event(neg, 0, 0);
    if (*cur > 0)
        key_event(pos, 0, 0);
    *cur = d;
    if (d < 0)
        key_event(neg, 1, 0);
    if (d > 0)
        key_event(pos, 1, 0);
}

static void mouse_event(int x, int y, int button, int down)
{
    if (!ui_active()) {
        if (down && button == SDL_BUTTON_RIGHT)
            ui_open_menu();
        return;
    }
    SDL_Rect u;
    picture_rect(&u, UI_W, UI_H);
    int ww, wh, lw, lh;
    SDL_GetRendererOutputSize(renderer, &ww, &wh);
    SDL_GetWindowSize(window, &lw, &lh);
    double sx = lw ? (double)ww / lw : 1, sy = lh ? (double)wh / lh : 1;
    int cx = (int)((x * sx - u.x) * UI_W / (u.w ? u.w : 1));
    int cy = (int)((y * sy - u.y) * UI_H / (u.h ? u.h : 1));
    ui_mouse(cx, cy, button, down);
}

int plat_pump(void)
{
    if (!window)
        make_window();
    if (script)
        script_run();
    SDL_Event e;
    while (SDL_PollEvent(&e)) {
        switch (e.type) {
        case SDL_QUIT:
            quit_requested = 1;
            break;
        case SDL_KEYDOWN:
        case SDL_KEYUP: {
            int down = e.type == SDL_KEYDOWN;
            SDL_Keycode k = e.key.keysym.sym;
            if (down && (k == SDLK_F11 || (k == SDLK_RETURN && (e.key.keysym.mod & KMOD_ALT)))) {
                if (!e.key.repeat)
                    toggle_fullscreen();
                break;
            }
            if (e.key.keysym.scancode != SDL_SCANCODE_AC_BACK)
                touch_shown = 0;
            key_event(vk_of(e.key.keysym.scancode), down, e.key.repeat);
            break;
        }
        case SDL_TEXTINPUT:
            if (ui_active())
                ui_text(e.text.text);
            break;
        case SDL_FINGERDOWN:
        case SDL_FINGERUP:
        case SDL_FINGERMOTION:
            touch_event(&e.tfinger);
            break;
        case SDL_MOUSEBUTTONDOWN:
        case SDL_MOUSEBUTTONUP:
            if (e.button.which == SDL_TOUCH_MOUSEID)
                break;          /* a finger: touch_event has it */
            mouse_event(e.button.x, e.button.y, e.button.button, e.type == SDL_MOUSEBUTTONDOWN);
            break;
        case SDL_CONTROLLERDEVICEADDED:
            pad_open(e.cdevice.which);
            break;
        case SDL_CONTROLLERBUTTONDOWN:
        case SDL_CONTROLLERBUTTONUP: {
            int down = e.type == SDL_CONTROLLERBUTTONDOWN;
            touch_shown = 0;
            if (e.cbutton.button == SDL_CONTROLLER_BUTTON_BACK ||
                (e.cbutton.button == SDL_CONTROLLER_BUTTON_START && ui_active())) {
                if (down && !ui_active())
                    ui_open_menu();
                else if (down)
                    key_event(VK_ESCAPE, 1, 0), key_event(VK_ESCAPE, 0, 0);
                break;
            }
            if (e.cbutton.button == SDL_CONTROLLER_BUTTON_START) {
                if (down && w16_main_window())
                    w16_post((HWND)w16_main_window(), WM_COMMAND, 806, 0);   /* Game, Pause */
                break;
            }
            key_event(pad_vk(e.cbutton.button), down, 0);
            break;
        }
        case SDL_CONTROLLERAXISMOTION:
            if (e.caxis.axis == SDL_CONTROLLER_AXIS_LEFTX || e.caxis.axis == SDL_CONTROLLER_AXIS_LEFTY)
                stick(e.caxis.axis, e.caxis.value);
            break;
        case SDL_WINDOWEVENT:
            if (e.window.event == SDL_WINDOWEVENT_EXPOSED || e.window.event == SDL_WINDOWEVENT_RESIZED)
                w16_screen_dirty();
            break;
        }
    }
    return !quit_requested;
}

/* --- main ------------------------------------------------------------------------------------- */

static void usage(void)
{
    printf("MicroMan %s\n"
           "usage: microman [options] [game folder]\n"
           "  --fullscreen, --window   start full screen or in a window\n"
           "  --saves FOLDER           keep micro1.ini and micro1.gsf there\n"
           "  --soundfont FILE.sf2     play the music with this SoundFont\n"
           "The game files are looked for in the folder given, $MICROMAN_DIR, the current folder,\n"
           "gamefiles/, and next to the program.\n",
           PORT_VERSION);
}

int main(int argc, char **argv)
{
    const char *dir_arg = NULL, *saves_arg = NULL, *sf_arg = NULL;
    int fs = -1;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--help") || !strcmp(argv[i], "-h")) {
            usage();
            return 0;
        } else if (!strcmp(argv[i], "--fullscreen")) {
            fs = 1;
        } else if (!strcmp(argv[i], "--window")) {
            fs = 0;
        } else if (!strcmp(argv[i], "--saves") && i + 1 < argc) {
            saves_arg = argv[++i];
        } else if (!strcmp(argv[i], "--soundfont") && i + 1 < argc) {
            sf_arg = argv[++i];
        } else if (argv[i][0] != '-') {
            dir_arg = argv[i];
        }
    }
    SDL_SetHint(SDL_HINT_ANDROID_TRAP_BACK_BUTTON, "1");    /* Back is Esc, not quit */
    SDL_SetHint(SDL_HINT_ORIENTATIONS, "LandscapeLeft LandscapeRight");
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER | SDL_INIT_TIMER) != 0) {
        fprintf(stderr, "SDL: %s\n", SDL_GetError());
        return 1;
    }
    char gdir[1100];
    if (!find_game(dir_arg, gdir, sizeof gdir))
        plat_fatal("The MicroMan game files were not found.\n\nPut MICRO1.EXE and the other "
                   "MICRO1 files in a folder named gamefiles next to this program, or give their "
                   "folder on the command line.");
    const char *sdir = saves_arg ? saves_arg : gdir;
    char logpath[1100];
    snprintf(logpath, sizeof logpath, "%s%cmicroman.log", sdir, PATH_SEP);
    log_file = fopen(logpath, "w");
    plat_log("MicroMan port %s, SDL %d.%d.%d, %s", PORT_VERSION, SDL_MAJOR_VERSION,
             SDL_MINOR_VERSION, SDL_PATCHLEVEL, SDL_GetPlatform());
    plat_log("game files: %s; saves: %s", gdir, sdir);
    w16_kernel_init(gdir, sdir);
    snprintf(port_ini, sizeof port_ini, "%s%cmicroman.ini", sdir, PATH_SEP);
    load_settings();
    if (fs >= 0)
        cfg.fullscreen = fs;
#ifdef __ANDROID__
    cfg.fullscreen = 1;         /* a phone or tablet: always the whole screen */
#endif
    if (sf_arg)
        snprintf(cfg.sound.soundfont, sizeof cfg.sound.soundfont, "%s", sf_arg);
    sound_configure(&cfg.sound);
    w16_user_init();
    w16_sound_init();
    if (!SDL_HasScreenKeyboardSupport())
        SDL_StartTextInput();   /* typed characters for the dialogs' edit boxes */
    script_load();
    for (int i = 0; i < SDL_NumJoysticks(); i++)
        if (SDL_IsGameController(i))
            pad_open(i);
    int r = WinMain((HINSTANCE)(uintptr_t)1, NULL, "", SW_SHOWNORMAL);
    save_settings();
    w16_sound_quit();
    plat_log("exit %d", r);
    SDL_Quit();
    return r;
}
