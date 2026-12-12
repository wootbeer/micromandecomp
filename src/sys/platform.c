/* platform.c: the program around the game: finding the game files, the SDL window and what is shown
 * in it, keyboard, mouse and gamepads, the port's settings and the log. main() is here; it starts
 * the game's own WinMain. */
#include "w16_int.h"
#include "sound.h"
#include "ui.h"
#include "hostfs.h"
#include "input.h"
#include "state.h"

#include <SDL.h>
#include <errno.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>

#define PATH_SEP HOST_SEP

#ifndef PORT_VERSION                /* set from VERSION by CMakeLists.txt */
#define PORT_VERSION "unknown"
#endif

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
    int effect;                 /* screen effect: FX_NONE ... */
    int widescreen;
    int border;                 /* show the game's white window around the play area */
    int ff_speed;               /* fast-forward: times the normal speed */
    int rewind;                 /* keep the last seconds for rewinding */
    int cheats;                 /* the original's cheat keys 1 to 6 */
    SoundSettings sound;
} cfg = {0, 0, 0, 0, 0, 0, 3, 1, 0, {100, 100, 100, ""}};

enum { FX_NONE, FX_SCANLINES, FX_CRT, FX_LCD, FX_COUNT };

/* --- log -------------------------------------------------------------------------------------- */

void plat_log(const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    if (log_file) {
        vfprintf(log_file, fmt, ap);
        fputc('\n', log_file);
        fflush(log_file);
    } else {
        vfprintf(stderr, fmt, ap);          /* no log file: it goes to the error output */
        fputc('\n', stderr);
        fflush(stderr);
    }
    va_end(ap);
#ifndef NDEBUG
    if (log_file)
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

static void save_settings(void);

void plat_exit_now(void)
{
    save_settings();
    w16_sound_quit();
    plat_log("exit: closed while the game was starting");
    SDL_Quit();
    exit(0);
}

const char *plat_version(void) { return PORT_VERSION; }

void plat_open_url(const char *url)
{
    if (SDL_OpenURL(url) != 0)
        plat_log("cannot open %s: %s", url, SDL_GetError());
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

static int clampi(int v, int lo, int hi)
{
    return v < lo ? lo : v > hi ? hi : v;
}

static void load_settings(void)
{
    cfg.fullscreen = ini_int("Fullscreen", cfg.fullscreen);
    cfg.scale = clampi(ini_int("Scale", cfg.scale), 0, 2);
    cfg.smooth = ini_int("Smooth", cfg.smooth);
    cfg.effect = clampi(ini_int("ScreenEffect", cfg.effect), 0, FX_COUNT - 1);
    cfg.widescreen = ini_int("Widescreen", cfg.widescreen);
    cfg.border = clampi(ini_int("Border", cfg.border), 0, 1);
    cfg.ff_speed = clampi(ini_int("FastForward", cfg.ff_speed), 2, 8);
    cfg.rewind = ini_int("Rewind", cfg.rewind);
    cfg.cheats = ini_int("CheatKeys", cfg.cheats);
    cfg.sound.master = clampi(ini_int("Volume", 100), 0, 100);
    cfg.sound.music = clampi(ini_int("MusicVolume", 100), 0, 100);
    cfg.sound.effects = clampi(ini_int("EffectsVolume", 100), 0, 100);
    w16_ini_get(port_ini, "Port", "SoundFont", cfg.sound.soundfont, sizeof cfg.sound.soundfont);
    input_load(port_ini);
}

static void save_settings(void)
{
    ini_put_int("Fullscreen", cfg.fullscreen);
    ini_put_int("Scale", cfg.scale);
    ini_put_int("Smooth", cfg.smooth);
    ini_put_int("ScreenEffect", cfg.effect);
    ini_put_int("Widescreen", cfg.widescreen);
    ini_put_int("Border", cfg.border);
    ini_put_int("FastForward", cfg.ff_speed);
    ini_put_int("Rewind", cfg.rewind);
    ini_put_int("CheatKeys", cfg.cheats);
    ini_put_int("Volume", cfg.sound.master);
    ini_put_int("MusicVolume", cfg.sound.music);
    ini_put_int("EffectsVolume", cfg.sound.effects);
    input_save(port_ini);
}

/* --- the settings panel's rows (ui.c draws it) ----------------------------------------------- */

static void apply_display(void);
static void apply_game_settings(void);
static void apply_speed(void);

/* the rows: a setting, an action's keys or gamepad buttons, or a reset */
enum { SET_DISPLAY, SET_PICTURE, SET_FILTER, SET_EFFECT, SET_WIDESCREEN, SET_BORDER,
       SET_VOLUME, SET_MUSIC_VOL, SET_EFFECTS_VOL, SET_MUSIC,
       SET_FF, SET_REWIND, SET_CHEATS,
       SET_KEYS, SET_KEYS_RESET = SET_KEYS + ACT_COUNT,
       SET_PAD, SET_PAD_RESET = SET_PAD + ACT_COUNT,
       SET_COUNT };

enum { PAGE_DISPLAY, PAGE_SOUND, PAGE_GAME, PAGE_KEYBOARD, PAGE_GAMEPAD, PAGE_COUNT };

static int row_page(int i)
{
    if (i <= SET_BORDER)
        return PAGE_DISPLAY;
    if (i <= SET_MUSIC)
        return PAGE_SOUND;
    if (i <= SET_CHEATS)
        return PAGE_GAME;
    if (i <= SET_KEYS_RESET)
        return PAGE_KEYBOARD;
    return PAGE_GAMEPAD;
}

int plat_page_count(void) { return PAGE_COUNT; }

const char *plat_page_name(int p)
{
    static const char *names[PAGE_COUNT] = {"Display", "Sound", "Game", "Keyboard", "Gamepad"};
    return p >= 0 && p < PAGE_COUNT ? names[p] : "";
}

int plat_setting_count(void) { return SET_COUNT; }
int plat_setting_page(int i) { return row_page(i); }

/* the action and device of a binding row, or -1 */
static int row_binding(int i, int *dev)
{
    if (i >= SET_KEYS && i < SET_KEYS + ACT_COUNT) {
        *dev = DEV_KEYBOARD;
        return i - SET_KEYS;
    }
    if (i >= SET_PAD && i < SET_PAD + ACT_COUNT) {
        *dev = DEV_PAD;
        return i - SET_PAD;
    }
    return -1;
}

const char *plat_setting_name(int i)
{
    static const char *names[] = {"Display", "Picture size", "Picture filter", "Screen effect",
                                  "Sides of a wide screen", "Game window border", "Volume", "Music volume", "Effects volume",
                                  "Music played by", "Fast-forward speed", "Rewind",
                                  "Cheat keys (1 to 6)"};
    int dev, act = row_binding(i, &dev);
    if (act >= 0)
        return input_action_name(act);
    if (i == SET_KEYS_RESET || i == SET_PAD_RESET)
        return "Reset to the defaults";
    return i >= 0 && i <= SET_CHEATS ? names[i] : "";
}

/* the binding being set: the next key or button goes there */
static struct {
    int row, slot;
    uint32_t since;
} capture = {-1, 0, 0};

int plat_setting_slots(int i)
{
    int dev;
    return row_binding(i, &dev) >= 0 ? BIND_SLOTS : 0;
}

int plat_setting_capturing(int i)
{
    return capture.row == i ? capture.slot : -1;
}

void plat_setting_slot_value(int i, int slot, char *buf, size_t size)
{
    int dev, act = row_binding(i, &dev);
    if (act < 0) {
        buf[0] = 0;
        return;
    }
    if (capture.row == i && capture.slot == slot) {
        snprintf(buf, size, dev == DEV_KEYBOARD ? "press a key" : "press a button");
        return;
    }
    input_code_name(dev, input_binding(dev, act, slot), buf, size);
}

void plat_setting_bind(int i, int slot)
{
    int dev;
    if (row_binding(i, &dev) < 0)
        return;
    capture.row = i;
    capture.slot = slot;
    capture.since = SDL_GetTicks();
}

void plat_setting_clear(int i, int slot)
{
    int dev, act = row_binding(i, &dev);
    if (act >= 0)
        input_bind(dev, act, slot, BIND_NONE);
}

void plat_setting_value(int i, char *buf, size_t size)
{
    static const char *picture[] = {"Fit the window", "Whole multiples", "Fill the window"};
    static const char *effects[FX_COUNT] = {"None", "Scanlines", "CRT", "LCD grid"};
    switch (i) {
    case SET_DISPLAY: snprintf(buf, size, "%s", cfg.fullscreen ? "Full screen" : "Window"); break;
    case SET_PICTURE: snprintf(buf, size, "%s", picture[cfg.scale >= 0 && cfg.scale < 3 ? cfg.scale : 0]); break;
    case SET_FILTER: snprintf(buf, size, "%s", cfg.smooth ? "Smooth" : "Sharp pixels"); break;
    case SET_EFFECT: snprintf(buf, size, "%s", effects[cfg.effect]); break;
    case SET_WIDESCREEN: snprintf(buf, size, "%s", cfg.widescreen ? "Blurred picture" : "Black"); break;
    case SET_BORDER: snprintf(buf, size, "%s", cfg.border ? "White, as the original" : "None"); break;
    case SET_VOLUME: snprintf(buf, size, "%d%%", cfg.sound.master); break;
    case SET_MUSIC_VOL: snprintf(buf, size, "%d%%", cfg.sound.music); break;
    case SET_EFFECTS_VOL: snprintf(buf, size, "%d%%", cfg.sound.effects); break;
    case SET_MUSIC: snprintf(buf, size, "%s", sound_music_name()); break;
    case SET_FF: snprintf(buf, size, "%dx", cfg.ff_speed); break;
    case SET_REWIND: snprintf(buf, size, "%s", cfg.rewind ? "On (the last 30 s)" : "Off"); break;
    case SET_CHEATS: snprintf(buf, size, "%s", cfg.cheats ? "On" : "Off"); break;
    case SET_KEYS_RESET: case SET_PAD_RESET: snprintf(buf, size, "Enter"); break;
    default: buf[0] = 0;
    }
}

int plat_setting_editable(int i)
{
#ifdef __ANDROID__
    if (i == SET_DISPLAY)
        return 0;               /* always full screen */
#endif
    return i >= 0 && i < SET_COUNT && i != SET_MUSIC;
}

static int step_volume(int v, int dir)
{
    v += dir * 10;
    return v < 0 ? 0 : v > 100 ? 100 : v;
}

void plat_setting_change(int i, int dir)
{
    int dev;
    if (row_binding(i, &dev) >= 0)
        return;                 /* a binding: plat_setting_bind */
    switch (i) {
    case SET_DISPLAY:
        cfg.fullscreen = !cfg.fullscreen;
        apply_display();
        break;
    case SET_PICTURE: cfg.scale = (cfg.scale + 3 + dir) % 3; break;
    case SET_FILTER: cfg.smooth = !cfg.smooth; break;
    case SET_EFFECT: cfg.effect = (cfg.effect + FX_COUNT + dir) % FX_COUNT; break;
    case SET_WIDESCREEN: cfg.widescreen = !cfg.widescreen; break;
    case SET_BORDER: cfg.border = !cfg.border; break;
    case SET_VOLUME: cfg.sound.master = step_volume(cfg.sound.master, dir); break;
    case SET_MUSIC_VOL: cfg.sound.music = step_volume(cfg.sound.music, dir); break;
    case SET_EFFECTS_VOL: cfg.sound.effects = step_volume(cfg.sound.effects, dir); break;
    case SET_FF: cfg.ff_speed = clampi(cfg.ff_speed + dir, 2, 8); break;
    case SET_REWIND: cfg.rewind = !cfg.rewind; break;
    case SET_CHEATS: cfg.cheats = !cfg.cheats; break;
    case SET_KEYS_RESET: input_reset(DEV_KEYBOARD); break;
    case SET_PAD_RESET: input_reset(DEV_PAD); break;
    }
    sound_configure(&cfg.sound);
    apply_game_settings();
    w16_screen_dirty();
}

void plat_settings_save(void)
{
    capture.row = -1;
    save_settings();
}

/* the settings the game and the states use */
extern int16_t g_cheatMode;
extern RECT g_viewRect;             /* the game's view in its window (the play area) */

static void apply_game_settings(void)
{
    g_cheatMode = (int16_t)(cfg.cheats != 0);
    state_set_rewind(cfg.rewind);
    apply_speed();
}

/* SteamOS's game mode, or Steam on a Steam Deck */
static int steam_deck(void)
{
    const char *d = hostfs_getenv("SteamDeck");
    if (d && strcmp(d, "1") == 0)
        return 1;
    d = hostfs_getenv("XDG_CURRENT_DESKTOP");
    return d && strcmp(d, "gamescope") == 0;
}

/* --- finding the game ------------------------------------------------------------------------- */

/* MICRO1.EXE in dir, in any letter case */
static int has_game(const char *dir)
{
    char path[1100];
    return hostfs_find(dir, "MICRO1.EXE", path, sizeof path) && hostfs_is_file(path);
}

/* the gamefiles folder in dir, in any letter case ("GameFiles", "GAMEFILES") */
static void gamefiles_in(const char *dir, char *out, size_t size)
{
    hostfs_find(dir, "gamefiles", out, size);
}

static int find_game(const char *arg, char *out, size_t size)
{
    char *base = SDL_GetBasePath();
    const char *env = hostfs_getenv("MICROMAN_DIR");
    char cand[8][1100];
    int n = 0;
    if (arg)
        snprintf(cand[n++], sizeof cand[0], "%s", arg);
    if (env)
        snprintf(cand[n++], sizeof cand[0], "%s", env);
    snprintf(cand[n++], sizeof cand[0], ".");
    gamefiles_in(".", cand[n++], sizeof cand[0]);
#ifdef __ANDROID__
    /* where the app's setup screen copies the player's files */
    if (SDL_AndroidGetInternalStoragePath())
        snprintf(cand[n++], sizeof cand[0], "%s/gamefiles", SDL_AndroidGetInternalStoragePath());
#endif
    if (base) {
        snprintf(cand[n++], sizeof cand[0], "%s", base);
        size_t bl = strlen(base);
        if (bl > 1 && (base[bl - 1] == '/' || base[bl - 1] == '\\'))
            base[bl - 1] = 0;
        gamefiles_in(base, cand[n++], sizeof cand[0]);
        char up[1100];
        snprintf(up, sizeof up, "%s%c..", base, PATH_SEP);
        gamefiles_in(up, cand[n++], sizeof cand[0]);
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

/* --- screen effects and the sides of a wide screen -------------------------------------------- */

/* A pattern over the picture, multiplied in (SDL_BLENDMODE_MOD): for each of the game's pixels a
 * few of the pattern's, stretched with it. Scanlines darken the lower half of each row; CRT adds a
 * red, green and blue stripe for each pixel and a dark edge; LCD a thin grid between the pixels. */
static SDL_Texture *fx_tex;
static int fx_kind, fx_w, fx_h;

static void make_effect(int kind, int cw, int ch)
{
    if (fx_tex)
        SDL_DestroyTexture(fx_tex);
    fx_tex = NULL;
    int sx = kind == FX_SCANLINES ? 1 : 3, sy = kind == FX_SCANLINES ? 2 : 3;
    int w = kind == FX_SCANLINES ? 1 : cw * sx, h = ch * sy;
    uint32_t *px = malloc(sizeof *px * (size_t)w * h);
    if (!px)
        return;
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++) {
            int r = 255, g = 255, b = 255, ry = y % sy, rx = x % sx;
            if (kind == FX_SCANLINES) {
                if (ry == 1)
                    r = g = b = 150;
            } else if (kind == FX_CRT) {
                int k = ry == 2 ? 170 : 255;            /* the gap between lines */
                r = rx == 0 ? 255 : 205;
                g = rx == 1 ? 255 : 205;
                b = rx == 2 ? 255 : 205;
                r = r * k / 255, g = g * k / 255, b = b * k / 255;
                /* darker towards the corners */
                float nx = (float)x / w * 2 - 1, ny = (float)y / h * 2 - 1;
                float v = 1.0f - 0.18f * (nx * nx * nx * nx + ny * ny * ny * ny);
                r = (int)(r * v), g = (int)(g * v), b = (int)(b * v);
            } else {                                    /* LCD */
                if (rx == 2 || ry == 2)
                    r = g = b = 185;
            }
            px[(size_t)y * w + x] = 0xff000000u | (uint32_t)r << 16 | (uint32_t)g << 8 | (uint32_t)b;
        }
    fx_tex = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STATIC, w, h);
    if (fx_tex) {
        SDL_UpdateTexture(fx_tex, NULL, px, w * 4);
        SDL_SetTextureBlendMode(fx_tex, SDL_BLENDMODE_MOD);
        SDL_SetTextureScaleMode(fx_tex, SDL_ScaleModeLinear);
    }
    free(px);
    fx_kind = kind;
    fx_w = cw;
    fx_h = ch;
}

static void draw_effect(const SDL_Rect *r, int cw, int ch)
{
    if (!fx_tex || fx_kind != cfg.effect || fx_w != cw || fx_h != ch)
        make_effect(cfg.effect, cw, ch);
    if (fx_tex)
        SDL_RenderCopy(renderer, fx_tex, NULL, r);
}

/* The sides of a screen wider than the picture: the picture itself, blurred (drawn into a small
 * texture, then stretched) and darkened, instead of black. */
static SDL_Texture *blur_tex;

static void draw_sides(const SDL_Rect *src, const SDL_Rect *r)
{
    int ww, wh;
    SDL_GetRendererOutputSize(renderer, &ww, &wh);
    if (r->w >= ww && r->h >= wh)
        return;
    if (!blur_tex) {
        blur_tex = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_TARGET, 24, 16);
        if (blur_tex)
            SDL_SetTextureScaleMode(blur_tex, SDL_ScaleModeLinear);
    }
    SDL_SetTextureScaleMode(game_tex, SDL_ScaleModeLinear);
    if (blur_tex && SDL_SetRenderTarget(renderer, blur_tex) == 0) {
        SDL_RenderCopy(renderer, game_tex, src, NULL);
        SDL_SetRenderTarget(renderer, NULL);
        SDL_RenderCopy(renderer, blur_tex, NULL, NULL);
    } else {
        SDL_RenderCopy(renderer, game_tex, src, NULL);      /* no render targets: just stretched */
    }
    SDL_SetTextureScaleMode(game_tex, cfg.smooth ? SDL_ScaleModeLinear : SDL_ScaleModeNearest);
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 150);
    SDL_RenderFillRect(renderer, NULL);
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
}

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
    /* the play area only (the game's view, 512x320), unless the white window around it is wanted */
    SDL_Rect src = {0, 0, cw, ch}, r;
    if (!cfg.border && g_viewRect.right > g_viewRect.left && g_viewRect.left >= 0 &&
        g_viewRect.top >= 0 && g_viewRect.right < cw && g_viewRect.bottom < ch)
        src = (SDL_Rect){g_viewRect.left, g_viewRect.top, g_viewRect.right - g_viewRect.left + 1,
                         g_viewRect.bottom - g_viewRect.top + 1};
    picture_rect(&r, src.w, src.h);
    if (cfg.widescreen)
        draw_sides(&src, &r);
    SDL_RenderCopy(renderer, game_tex, &src, &r);
    if (cfg.effect)
        draw_effect(&r, src.w, src.h);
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
 * from 0 to 1), "press NAME" / "release NAME" (a key by SDL's name, as the keyboard sends it),
 * "pad ..." (a virtual gamepad, below), "size W H" (the window's), "background" (as a phone
 * putting the app in the background), "quit". For checking the port against the original. */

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
    const char *path = hostfs_getenv("MICROMAN_SCRIPT");
    FILE *f;
    char line[300];
    if (!path || !(f = hostfs_fopen(path, "r")))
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

/* "pad gamepad|joystick" plugs in a virtual one (SDL's), "pad button N 0|1", "pad axis N VALUE",
 * "pad hat VALUE" work it, "pad unplug" takes it away */
static SDL_Joystick *script_joy;

static void script_pad(const char *arg)
{
    char what[16] = "";
    int n = 0, v = 0;
    int got = sscanf(arg, "%15s %d %d", what, &n, &v);
    if (!strcmp(what, "gamepad") || !strcmp(what, "joystick")) {
        int gp = what[0] == 'g';
        int index = SDL_JoystickAttachVirtual(gp ? SDL_JOYSTICK_TYPE_GAMECONTROLLER : SDL_JOYSTICK_TYPE_UNKNOWN,
                                              gp ? SDL_CONTROLLER_AXIS_MAX : 2,
                                              gp ? SDL_CONTROLLER_BUTTON_MAX : 10, gp ? 0 : 1);
        script_joy = index >= 0 ? SDL_JoystickOpen(index) : NULL;
        plat_log("script: virtual %s %s", what, script_joy ? "plugged in" : SDL_GetError());
    } else if (!script_joy) {
        return;
    } else if (!strcmp(what, "button") && got == 3) {
        SDL_JoystickSetVirtualButton(script_joy, n, (Uint8)v);
    } else if (!strcmp(what, "axis") && got == 3) {
        SDL_JoystickSetVirtualAxis(script_joy, n, (Sint16)v);
    } else if (!strcmp(what, "hat") && got >= 2) {
        SDL_JoystickSetVirtualHat(script_joy, 0, (Uint8)n);
    } else if (!strcmp(what, "unplug")) {
        int index = -1;
        SDL_JoystickID id = SDL_JoystickInstanceID(script_joy);
        for (int i = 0; i < SDL_NumJoysticks(); i++)
            if (SDL_JoystickGetDeviceInstanceID(i) == id)
                index = i;
        SDL_JoystickClose(script_joy);
        script_joy = NULL;
        if (index >= 0)
            SDL_JoystickDetachVirtual(index);
    }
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
        else if (!strcmp(st->action, "pad"))
            script_pad(st->arg);
        else if (!strcmp(st->action, "size")) {
            int w = 0, h = 0;
            if (sscanf(st->arg, "%d %d", &w, &h) == 2 && w > 0 && h > 0) {
                SDL_SetWindowSize(window, w, h);
                w16_screen_dirty();
            }
        }
        else if (!strcmp(st->action, "press") || !strcmp(st->action, "release")) {
            /* a key as the keyboard sends it (SDL's name: "Space", "F5", "Left"), bindings and all */
            SDL_Event k;
            SDL_zero(k);
            k.type = st->action[0] == 'p' ? SDL_KEYDOWN : SDL_KEYUP;
            k.key.state = st->action[0] == 'p' ? SDL_PRESSED : SDL_RELEASED;
            k.key.keysym.scancode = SDL_GetScancodeFromName(st->arg);
            k.key.keysym.sym = SDL_GetKeyFromScancode(k.key.keysym.scancode);
            SDL_PushEvent(&k);
        }
        else if (!strcmp(st->action, "background")) {
            SDL_Event e = {.type = SDL_APP_WILLENTERBACKGROUND};
            SDL_PushEvent(&e);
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
    case SDL_SCANCODE_SELECT: return VK_RETURN;     /* Android: a d-pad's centre (TV remotes) */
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

/* --- actions: what a bound key or button does while playing --------------------------------- */

static int ff_holds, rewind_holds;
static uint8_t vk_count[256];   /* how many keys and buttons hold each key down (d-pad and stick) */

/* a key the game reads, held by any number of keys and buttons at once */
static void hold_vk(int vk, int down)
{
    if (vk <= 0 || vk >= 256)
        return;
    if (down) {
        if (vk_count[vk]++ == 0)
            key_event(vk, 1, 0);
    } else if (vk_count[vk] && --vk_count[vk] == 0) {
        key_event(vk, 0, 0);
    }
}

/* the menu (the Menu action, Back, Guide): opens it in the game, leaves it in a menu */
static void open_or_leave_menu(void)
{
    if (!ui_active())
        ui_open_menu();
    else
        key_event(VK_ESCAPE, 1, 0), key_event(VK_ESCAPE, 0, 0);
}

static void apply_speed(void)
{
    state_set_speed(ff_holds > 0 ? cfg.ff_speed * 100 : 100);
}

static void action(int act, int down)
{
    int vk = input_action_vk(act);
    if (vk) {
        hold_vk(vk, down);
        return;
    }
    switch (act) {
    case ACT_PAUSE:
        if (down && w16_main_window() && w16_game_ready() && !ui_modal())
            w16_post((HWND)w16_main_window(), WM_COMMAND, 806, 0);   /* Game, Pause */
        break;
    case ACT_MENU:
        if (down)
            open_or_leave_menu();
        break;
    case ACT_FAST:
        ff_holds = down ? ff_holds + 1 : ff_holds > 0 ? ff_holds - 1 : 0;
        apply_speed();
        break;
    case ACT_REWIND:
        rewind_holds = down ? rewind_holds + 1 : rewind_holds > 0 ? rewind_holds - 1 : 0;
        state_rewinding(rewind_holds > 0);
        break;
    case ACT_QSAVE:
        if (down)
            state_request_save(0);
        break;
    case ACT_QLOAD:
        if (down)
            state_request_load(0);
        break;
    }
}

/* what a key or button pressed: a key (1 to 255) or an action (HELD_ACT + action) */
#define HELD_ACT 0x100

static void held_press(int what)
{
    if (what >= HELD_ACT)
        action(what - HELD_ACT, 1);
    else
        hold_vk(what, 1);
}

static void held_release(int what)
{
    if (what >= HELD_ACT)
        action(what - HELD_ACT, 0);
    else
        hold_vk(what, 0);
}

/* --- the keyboard ----------------------------------------------------------------------------- */

static uint16_t key_held[SDL_NUM_SCANCODES];   /* what each key pressed (HELD_ACT + action, or a key) */

/* the keys the original reads while playing: moved to other keys, they do nothing here */
static int game_vk(int vk)
{
    return vk == VK_LEFT || vk == VK_RIGHT || vk == VK_UP || vk == VK_DOWN || vk == VK_SPACE ||
           vk == VK_INSERT || vk == 'Z';
}

static int modifier_held(SDL_Keymod mod, SDL_Keymod which, SDL_Scancode l, SDL_Scancode r)
{
    /* Ctrl or Alt bound to an action (Ctrl to fire, say) is not a modifier */
    return (mod & which) && input_action_of(DEV_KEYBOARD, l) < 0 && input_action_of(DEV_KEYBOARD, r) < 0;
}

static void keyboard_event(const SDL_KeyboardEvent *k)
{
    SDL_Scancode sc = k->keysym.scancode;
    if ((unsigned)sc >= SDL_NUM_SCANCODES)
        return;
    if (k->type == SDL_KEYUP) {
        uint16_t h = key_held[sc];
        key_held[sc] = 0;
        if (h >= HELD_ACT)
            action(h - HELD_ACT, 0);
        else if (h)
            key_event(h, 0, 0);
        return;
    }
    if (k->repeat) {
        if (key_held[sc] && key_held[sc] < HELD_ACT)
            key_event(key_held[sc], 1, 1);
        return;
    }
    if (key_held[sc])
        return;
    int vk = vk_of(sc);
    if (!ui_active() && !modifier_held(k->keysym.mod, KMOD_CTRL, SDL_SCANCODE_LCTRL, SDL_SCANCODE_RCTRL) &&
        !modifier_held(k->keysym.mod, KMOD_ALT, SDL_SCANCODE_LALT, SDL_SCANCODE_RALT)) {
        int act = input_action_of(DEV_KEYBOARD, sc);
        if (act >= 0) {
            key_held[sc] = (uint16_t)(HELD_ACT + act);
            action(act, 1);
            return;
        }
        if (game_vk(vk))
            return;
    }
    if (!vk)
        return;
    key_held[sc] = (uint16_t)vk;
    key_event(vk, 1, 0);
}

/* --- gamepads --------------------------------------------------------------------------------
 * A gamepad SDL knows the layout of (Xbox, PlayStation, Switch, Steam Deck, the built-in controls of
 * Android handhelds such as the Retroid Pocket, AYN Odin and Anbernic): its buttons do what the
 * Gamepad page of Port Settings says (d-pad to move, A or LB to jump, B or RB to fire, X fires too,
 * Start pauses, Back is the menu, RT fast-forwards, LT rewinds, R3 and L3 quick save and load); the
 * left stick always moves and Guide always opens the menu. In the menus the d-pad and stick move,
 * A is Enter, B is Esc, RB and LB change pages. Any other joystick: hat or first stick to move,
 * buttons 0 and 3 to jump, 1 and 2 to fire, 4 and 5 like the shoulder buttons, the rest open the
 * menu. Each input lets go of what it pressed (even if a menu opened meanwhile), and a gamepad that
 * goes away lets go of all of it. Layouts SDL doesn't know can be added in gamecontrollerdb.txt (in
 * the game folder or the save folder) or $SDL_GAMECONTROLLERCONFIG. */

enum {
    IN_TRIGGER_L = SDL_CONTROLLER_BUTTON_MAX, IN_TRIGGER_R,
    IN_STICK_L, IN_STICK_R, IN_STICK_U, IN_STICK_D,
    IN_HAT_L, IN_HAT_R, IN_HAT_U, IN_HAT_D,
    IN_RAW,                     /* a plain joystick's buttons from here */
    IN_RAW_MAX = 32,
    IN_COUNT = IN_RAW + IN_RAW_MAX
};

typedef struct {
    SDL_GameController *gc;     /* a gamepad */
    SDL_Joystick *joy;          /* or a plain joystick */
    SDL_JoystickID id;
    uint16_t held[IN_COUNT];    /* what each input pressed (a key or HELD_ACT + action), 0 for none */
} Pad;

#define MAX_PADS 8
static Pad pads[MAX_PADS];

static Pad *pad_find(SDL_JoystickID id)
{
    for (int i = 0; i < MAX_PADS; i++)
        if ((pads[i].gc || pads[i].joy) && pads[i].id == id)
            return &pads[i];
    return NULL;
}

/* an input of a pad is pressed or let go: it presses what (a key, or HELD_ACT + an action), and
 * lets go of what it pressed */
static void pad_input(Pad *p, int in, int pressed, int what)
{
    if (pressed && !p->held[in] && what > 0) {
        p->held[in] = (uint16_t)what;
        held_press(what);
        touch_shown = 0;
    } else if (!pressed && p->held[in]) {
        int w = p->held[in];
        p->held[in] = 0;
        held_release(w);
    }
}

static void pad_release_all(Pad *p)
{
    for (int in = 0; in < IN_COUNT; in++)
        pad_input(p, in, 0, 0);
}

static void pad_add(int index)
{
    SDL_JoystickID id = SDL_JoystickGetDeviceInstanceID(index);
    if (pad_find(id))
        return;
    for (int i = 0; i < MAX_PADS; i++) {
        Pad *p = &pads[i];
        if (p->gc || p->joy)
            continue;
        memset(p, 0, sizeof *p);
        if (SDL_IsGameController(index)) {
            p->gc = SDL_GameControllerOpen(index);
            if (p->gc)
                plat_log("gamepad: %s", SDL_GameControllerName(p->gc));
        } else {
            const char *name = SDL_JoystickNameForIndex(index);
            if (name && strstr(name, "Accelerometer"))
                return;             /* a tilt sensor, not a pad (with SDL's hint not taken) */
            p->joy = SDL_JoystickOpen(index);
            if (p->joy)
                plat_log("joystick (no known layout; hat, stick and buttons 0-3 used): %s",
                         SDL_JoystickName(p->joy));
        }
        p->id = id;
        return;
    }
}

static void pad_remove(SDL_JoystickID id)
{
    Pad *p = pad_find(id);
    if (!p)
        return;
    pad_release_all(p);
    plat_log("gamepad gone: %s", p->gc ? SDL_GameControllerName(p->gc) : SDL_JoystickName(p->joy));
    if (p->gc)
        SDL_GameControllerClose(p->gc);
    if (p->joy)
        SDL_JoystickClose(p->joy);
    memset(p, 0, sizeof *p);
}

/* what a gamepad input does: in the menus the usual (fixed), while playing the player's bindings */
static int pad_what(int in)
{
    if (ui_active()) {
        switch (in) {
        case SDL_CONTROLLER_BUTTON_DPAD_LEFT: return VK_LEFT;
        case SDL_CONTROLLER_BUTTON_DPAD_RIGHT: return VK_RIGHT;
        case SDL_CONTROLLER_BUTTON_DPAD_UP: return VK_UP;
        case SDL_CONTROLLER_BUTTON_DPAD_DOWN: return VK_DOWN;
        case SDL_CONTROLLER_BUTTON_A: return VK_RETURN;
        case SDL_CONTROLLER_BUTTON_B: return VK_ESCAPE;
        case SDL_CONTROLLER_BUTTON_X: return VK_SPACE;
        case SDL_CONTROLLER_BUTTON_Y: return VK_ESCAPE;
        case SDL_CONTROLLER_BUTTON_RIGHTSHOULDER: return VK_TAB;
        case SDL_CONTROLLER_BUTTON_LEFTSHOULDER: return VK_PRIOR;
        case SDL_CONTROLLER_BUTTON_BACK:
        case SDL_CONTROLLER_BUTTON_START: return HELD_ACT + ACT_MENU;
        }
        return 0;
    }
    int code = in == IN_TRIGGER_L ? PAD_LT : in == IN_TRIGGER_R ? PAD_RT : in;
    int act = input_action_of(DEV_PAD, code);
    return act >= 0 ? HELD_ACT + act : 0;
}

static void pad_button(Pad *p, int button, int down)
{
    if (button == SDL_CONTROLLER_BUTTON_GUIDE) {
        if (down)
            open_or_leave_menu();
        return;
    }
    if (button >= 0 && button < SDL_CONTROLLER_BUTTON_MAX)
        pad_input(p, button, down, down ? pad_what(button) : 0);
}

/* a stick (or hat) axis as two inputs: neg..pos */
static void pad_dir(Pad *p, int in_neg, int vk_neg, int vk_pos, int d)
{
    pad_input(p, in_neg, d < 0, vk_neg);
    pad_input(p, in_neg + 1, d > 0, vk_pos);
}

static int axis_dir(int value)
{
    return value < -16000 ? -1 : value > 16000 ? 1 : 0;
}

static void pad_axis(Pad *p, int axis, int value)
{
    switch (axis) {
    case SDL_CONTROLLER_AXIS_LEFTX:
        pad_dir(p, IN_STICK_L, VK_LEFT, VK_RIGHT, axis_dir(value));
        break;
    case SDL_CONTROLLER_AXIS_LEFTY:
        pad_dir(p, IN_STICK_U, VK_UP, VK_DOWN, axis_dir(value));
        break;
    case SDL_CONTROLLER_AXIS_TRIGGERLEFT:
        pad_input(p, IN_TRIGGER_L, value > 12000, value > 12000 ? pad_what(IN_TRIGGER_L) : 0);
        break;
    case SDL_CONTROLLER_AXIS_TRIGGERRIGHT:
        pad_input(p, IN_TRIGGER_R, value > 12000, value > 12000 ? pad_what(IN_TRIGGER_R) : 0);
        break;
    }
}

static void joy_button(Pad *p, int button, int down)
{
    int in_ui = ui_active(), what;
    switch (button) {
    case 0: case 3: what = in_ui ? VK_RETURN : VK_SPACE; break;
    case 1: case 2: what = in_ui ? VK_ESCAPE : VK_INSERT; break;
    case 4: what = in_ui ? VK_PRIOR : VK_SPACE; break;
    case 5: what = in_ui ? VK_TAB : VK_INSERT; break;
    default: what = HELD_ACT + ACT_MENU; break;
    }
    if (button < IN_RAW_MAX)
        pad_input(p, IN_RAW + button, down, what);
}

static void joy_hat(Pad *p, int value)
{
    pad_dir(p, IN_HAT_L, VK_LEFT, VK_RIGHT,
            value & SDL_HAT_LEFT ? -1 : value & SDL_HAT_RIGHT ? 1 : 0);
    pad_dir(p, IN_HAT_U, VK_UP, VK_DOWN, value & SDL_HAT_UP ? -1 : value & SDL_HAT_DOWN ? 1 : 0);
}

/* layouts for gamepads SDL doesn't know: gamecontrollerdb.txt in the game or save folder */
static void pad_load_mappings(void)
{
    const char *dirs[2] = {w16_game_dir(), w16_save_dir()};
    for (int i = 0; i < 2; i++) {
        char found[1024];
        if (dirs[i][0] && hostfs_find(dirs[i], "gamecontrollerdb.txt", found, sizeof found)) {
            SDL_RWops *rw = SDL_RWFromFile(found, "rb");
            int n = rw ? SDL_GameControllerAddMappingsFromRW(rw, 1) : -1;
            plat_log("%s: %d gamepad layouts", found, n);
        }
    }
}

static void pad_event(const SDL_Event *e)
{
    Pad *p;
    switch (e->type) {
    case SDL_JOYDEVICEADDED:        /* every pad comes as a joystick too: pad_add sorts them */
    case SDL_CONTROLLERDEVICEADDED:
        pad_add(e->jdevice.which);
        break;
    case SDL_JOYDEVICEREMOVED:
    case SDL_CONTROLLERDEVICEREMOVED:
        pad_remove(e->jdevice.which);
        break;
    case SDL_CONTROLLERBUTTONDOWN:
    case SDL_CONTROLLERBUTTONUP:
        if ((p = pad_find(e->cbutton.which)) && p->gc)
            pad_button(p, e->cbutton.button, e->type == SDL_CONTROLLERBUTTONDOWN);
        break;
    case SDL_CONTROLLERAXISMOTION:
        if ((p = pad_find(e->caxis.which)) && p->gc)
            pad_axis(p, e->caxis.axis, e->caxis.value);
        break;
    /* a plain joystick's events (a gamepad's come as controller events above) */
    case SDL_JOYBUTTONDOWN:
    case SDL_JOYBUTTONUP:
        if ((p = pad_find(e->jbutton.which)) && p->joy)
            joy_button(p, e->jbutton.button, e->type == SDL_JOYBUTTONDOWN);
        break;
    case SDL_JOYHATMOTION:
        if ((p = pad_find(e->jhat.which)) && p->joy && e->jhat.hat == 0)
            joy_hat(p, e->jhat.value);
        break;
    case SDL_JOYAXISMOTION:
        if ((p = pad_find(e->jaxis.which)) && p->joy && e->jaxis.axis < 2)
            pad_dir(p, e->jaxis.axis == 0 ? IN_STICK_L : IN_STICK_U,
                    e->jaxis.axis == 0 ? VK_LEFT : VK_UP, e->jaxis.axis == 0 ? VK_RIGHT : VK_DOWN,
                    axis_dir(e->jaxis.value));
        break;
    }
}

/* --- setting a binding: the next key or button pressed ---------------------------------------- */

/* returns 1 if the event went to the binding being set */
static int capture_event(const SDL_Event *e)
{
    if (capture.row < 0)
        return 0;
    int dev, act = row_binding(capture.row, &dev);
    if (act < 0 || SDL_GetTicks() - capture.since > 10000) {
        capture.row = -1;           /* nothing pressed for 10 s */
        return 0;
    }
    switch (e->type) {
    case SDL_KEYDOWN:
        if (e->key.repeat)
            return 1;
        if (e->key.keysym.scancode == SDL_SCANCODE_ESCAPE || e->key.keysym.scancode == SDL_SCANCODE_AC_BACK)
            capture.row = -1;       /* Esc: leave it as it was */
        else if (dev == DEV_KEYBOARD) {
            input_bind(dev, act, capture.slot, e->key.keysym.scancode);
            capture.row = -1;
        }
        return 1;
    case SDL_KEYUP:
        return key_held[e->key.keysym.scancode < SDL_NUM_SCANCODES ? e->key.keysym.scancode : 0] == 0;
    case SDL_CONTROLLERBUTTONDOWN:
        if (dev == DEV_PAD && e->cbutton.button != SDL_CONTROLLER_BUTTON_GUIDE) {
            input_bind(dev, act, capture.slot, e->cbutton.button);
            capture.row = -1;
        } else if (e->cbutton.button == SDL_CONTROLLER_BUTTON_B) {
            capture.row = -1;
        }
        return 1;
    case SDL_CONTROLLERAXISMOTION:
        if (dev == DEV_PAD && e->caxis.value > 20000 &&
            (e->caxis.axis == SDL_CONTROLLER_AXIS_TRIGGERLEFT || e->caxis.axis == SDL_CONTROLLER_AXIS_TRIGGERRIGHT)) {
            input_bind(dev, act, capture.slot,
                       e->caxis.axis == SDL_CONTROLLER_AXIS_TRIGGERLEFT ? PAD_LT : PAD_RT);
            capture.row = -1;
        }
        return 1;
    case SDL_MOUSEBUTTONDOWN:
    case SDL_FINGERDOWN:
        capture.row = -1;           /* a click or a touch elsewhere */
        return 0;
    }
    return 0;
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
    g_cheatMode = (int16_t)(cfg.cheats != 0);   /* the game clears it when it starts */
    if (script)
        script_run();
    SDL_Event e;
    while (SDL_PollEvent(&e)) {
        if (capture_event(&e))
            continue;
        switch (e.type) {
        case SDL_QUIT:
            quit_requested = 1;
            break;
        case SDL_APP_WILLENTERBACKGROUND:
            /* Android pauses the app now and may close it later without a word: save the game
             * at the next point between its messages (before the app stops at its next pump) */
            state_request_autosave();
            break;
        case SDL_KEYDOWN:
        case SDL_KEYUP: {
            SDL_Keycode k = e.key.keysym.sym;
            if (e.type == SDL_KEYDOWN &&
                (k == SDLK_F11 || (k == SDLK_RETURN && (e.key.keysym.mod & KMOD_ALT)))) {
                if (!e.key.repeat)
                    toggle_fullscreen();
                break;
            }
            if (e.key.keysym.scancode != SDL_SCANCODE_AC_BACK)
                touch_shown = 0;
            keyboard_event(&e.key);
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
        case SDL_JOYDEVICEADDED: case SDL_JOYDEVICEREMOVED: case SDL_CONTROLLERDEVICEADDED:
        case SDL_CONTROLLERDEVICEREMOVED: case SDL_CONTROLLERBUTTONDOWN: case SDL_CONTROLLERBUTTONUP:
        case SDL_CONTROLLERAXISMOTION: case SDL_JOYBUTTONDOWN: case SDL_JOYBUTTONUP:
        case SDL_JOYHATMOTION: case SDL_JOYAXISMOTION:
            pad_event(&e);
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
    /* SDL makes Android's tilt sensor a joystick, which would steer the player as the device is held */
    SDL_SetHint(SDL_HINT_ACCELEROMETER_AS_JOYSTICK, "0");
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER | SDL_INIT_TIMER) != 0) {
        fprintf(stderr, "SDL: %s\n", SDL_GetError());
        return 1;
    }
    char gdir[1100];
    if (!find_game(dir_arg, gdir, sizeof gdir))
        plat_fatal("The MicroMan game files were not found.\n\nPut MICRO1.EXE and the other "
                   "MICRO1 files in a folder named gamefiles next to this program, or give their "
                   "folder on the command line.");
    /* saves and settings: the --saves folder (made if need be), else the game folder if a file can
     * be written there, else the user's own folder for programs' data (~/.local/share/MicroMan,
     * %APPDATA%\\MicroMan, ...). Saves left next to the game files are still read from there. */
    char sdir[1100];
    snprintf(sdir, sizeof sdir, "%s", gdir);
    if (saves_arg) {
        snprintf(sdir, sizeof sdir, "%s", saves_arg);
        if (!hostfs_mkdirs(sdir))
            plat_fatal("Cannot make the saves folder %s.", sdir);
    } else if (!hostfs_writable(gdir)) {
        char *pref = SDL_GetPrefPath("", "MicroMan");
        if (pref) {
            snprintf(sdir, sizeof sdir, "%s", pref);
            size_t l = strlen(sdir);
            if (l > 1 && (sdir[l - 1] == '/' || sdir[l - 1] == '\\'))
                sdir[l - 1] = 0;
            SDL_free(pref);
        }
    }
    char logpath[1100];
    snprintf(logpath, sizeof logpath, "%s%cmicroman.log", sdir, PATH_SEP);
    log_file = hostfs_fopen(logpath, "w");
    if (!log_file)
        plat_log("cannot write the log %s: %s", logpath, strerror(errno));
    plat_log("MicroMan port %s, SDL %d.%d.%d, %s", PORT_VERSION, SDL_MAJOR_VERSION,
             SDL_MINOR_VERSION, SDL_PATCHLEVEL, SDL_GetPlatform());
    plat_log("game files: %s; saves: %s", gdir, sdir);
    w16_kernel_init(gdir, sdir);
    snprintf(port_ini, sizeof port_ini, "%s%cmicroman.ini", sdir, PATH_SEP);
    if (steam_deck()) {
        cfg.fullscreen = 1;     /* the default there; the setting or --window still win */
        plat_log("Steam Deck");
    }
    load_settings();
    if (fs >= 0)
        cfg.fullscreen = fs;
#ifdef __ANDROID__
    cfg.fullscreen = 1;         /* a phone or tablet: always the whole screen */
#endif
    if (sf_arg)
        snprintf(cfg.sound.soundfont, sizeof cfg.sound.soundfont, "%s", sf_arg);
    sound_configure(&cfg.sound);
    apply_game_settings();
    w16_user_init();
    w16_sound_init();
    if (!SDL_HasScreenKeyboardSupport())
        SDL_StartTextInput();   /* typed characters for the dialogs' edit boxes */
    script_load();
    pad_load_mappings();
    for (int i = 0; i < SDL_NumJoysticks(); i++)
        pad_add(i);
    int r = WinMain((HINSTANCE)(uintptr_t)1, NULL, "", SW_SHOWNORMAL);
    save_settings();
    w16_sound_quit();
    plat_log("game memory: %u KB at most", (unsigned)(w16_arena_peak() >> 10));
    plat_log("exit %d", r);
    SDL_Quit();
    return r;
}
