/* input.c: the player's key and gamepad bindings, two per action. Defaults are the original's keys
 * (arrows, Space, Insert, Z). Saved in the [Controls] section of the port's ini by SDL's names. */
#include "input.h"
#include "w16_int.h"

#include <SDL.h>

static int binds[2][ACT_COUNT][BIND_SLOTS];

static const char *const act_names[ACT_COUNT] = {
    "Left", "Right", "Up / climb", "Down / climb", "Jump", "Fire", "Fire (2nd key)",
    "Pause", "Menu", "Fast-forward (hold)", "Rewind (hold)", "Quick save", "Quick load"
};

/* ini key names: don't change, saved settings use them */
static const char *const act_ids[ACT_COUNT] = {
    "Left", "Right", "Up", "Down", "Jump", "Fire", "Fire2",
    "Pause", "Menu", "FastForward", "Rewind", "QuickSave", "QuickLoad"
};

static const int key_defaults[ACT_COUNT][BIND_SLOTS] = {
    {SDL_SCANCODE_LEFT, SDL_SCANCODE_KP_4},
    {SDL_SCANCODE_RIGHT, SDL_SCANCODE_KP_6},
    {SDL_SCANCODE_UP, SDL_SCANCODE_KP_8},
    {SDL_SCANCODE_DOWN, SDL_SCANCODE_KP_2},
    {SDL_SCANCODE_SPACE, BIND_NONE},
    {SDL_SCANCODE_INSERT, SDL_SCANCODE_KP_0},
    {SDL_SCANCODE_Z, BIND_NONE},
    {SDL_SCANCODE_P, SDL_SCANCODE_PAUSE},
    {BIND_NONE, BIND_NONE},         /* Esc and F10 always open the menu */
    {SDL_SCANCODE_F, BIND_NONE},
    {SDL_SCANCODE_R, BIND_NONE},
    {SDL_SCANCODE_F5, BIND_NONE},
    {SDL_SCANCODE_F7, BIND_NONE},
};

static const int pad_defaults[ACT_COUNT][BIND_SLOTS] = {
    {SDL_CONTROLLER_BUTTON_DPAD_LEFT, BIND_NONE},
    {SDL_CONTROLLER_BUTTON_DPAD_RIGHT, BIND_NONE},
    {SDL_CONTROLLER_BUTTON_DPAD_UP, BIND_NONE},
    {SDL_CONTROLLER_BUTTON_DPAD_DOWN, BIND_NONE},
    {SDL_CONTROLLER_BUTTON_A, SDL_CONTROLLER_BUTTON_LEFTSHOULDER},
    {SDL_CONTROLLER_BUTTON_B, SDL_CONTROLLER_BUTTON_RIGHTSHOULDER},
    {SDL_CONTROLLER_BUTTON_X, BIND_NONE},
    {SDL_CONTROLLER_BUTTON_START, BIND_NONE},
    {SDL_CONTROLLER_BUTTON_BACK, BIND_NONE},
    {PAD_RT, BIND_NONE},
    {PAD_LT, BIND_NONE},
    {SDL_CONTROLLER_BUTTON_RIGHTSTICK, BIND_NONE},
    {SDL_CONTROLLER_BUTTON_LEFTSTICK, BIND_NONE},
};

/* gamepad input names shown to the player, indexed by SDL_GameControllerButton, then LT and RT */
static const char *const pad_names[PAD_INPUTS] = {
    "A", "B", "X", "Y", "Back", "Guide", "Start", "L3", "R3", "LB", "RB",
    "D-pad up", "D-pad down", "D-pad left", "D-pad right", "Share", "Paddle 1", "Paddle 2",
    "Paddle 3", "Paddle 4", "Touchpad", "LT", "RT"
};

const char *input_action_name(int act)
{
    return act >= 0 && act < ACT_COUNT ? act_names[act] : "";
}

int input_action_vk(int act)
{
    switch (act) {
    case ACT_LEFT: return VK_LEFT;
    case ACT_RIGHT: return VK_RIGHT;
    case ACT_UP: return VK_UP;
    case ACT_DOWN: return VK_DOWN;
    case ACT_JUMP: return VK_SPACE;
    case ACT_FIRE: return VK_INSERT;
    case ACT_FIRE2: return 'Z';
    }
    return 0;
}

int input_action_of(int dev, int code)
{
    if (code == BIND_NONE)
        return -1;
    for (int a = 0; a < ACT_COUNT; a++)
        for (int s = 0; s < BIND_SLOTS; s++)
            if (binds[dev][a][s] == code)
                return a;
    return -1;
}

int input_binding(int dev, int act, int slot)
{
    return binds[dev][act][slot];
}

void input_bind(int dev, int act, int slot, int code)
{
    if (code != BIND_NONE)
        for (int a = 0; a < ACT_COUNT; a++)
            for (int s = 0; s < BIND_SLOTS; s++)
                if (binds[dev][a][s] == code)
                    binds[dev][a][s] = BIND_NONE;
    binds[dev][act][slot] = code;
}

void input_reset(int dev)
{
    memcpy(binds[dev], dev == DEV_KEYBOARD ? key_defaults : pad_defaults, sizeof binds[dev]);
}

void input_code_name(int dev, int code, char *buf, size_t size)
{
    if (code == BIND_NONE)
        snprintf(buf, size, "-");
    else if (dev == DEV_PAD)
        snprintf(buf, size, "%s", code >= 0 && code < PAD_INPUTS ? pad_names[code] : "?");
    else {
        const char *n = SDL_GetScancodeName((SDL_Scancode)code);
        snprintf(buf, size, "%s", n && *n ? n : "?");
    }
}

/* ini values: SDL's names for keys and buttons, plus "lefttrigger" and "righttrigger" */
static void code_id(int dev, int code, char *buf, size_t size)
{
    if (code == BIND_NONE)
        buf[0] = 0;
    else if (dev == DEV_KEYBOARD)
        snprintf(buf, size, "%s", SDL_GetScancodeName((SDL_Scancode)code));
    else if (code == PAD_LT)
        snprintf(buf, size, "lefttrigger");
    else if (code == PAD_RT)
        snprintf(buf, size, "righttrigger");
    else {
        const char *n = SDL_GameControllerGetStringForButton((SDL_GameControllerButton)code);
        snprintf(buf, size, "%s", n ? n : "");
    }
}

/* -2 for a name that isn't known (BIND_NONE is a valid result) */
static int code_from_id(int dev, const char *id)
{
    if (!id[0])
        return BIND_NONE;
    if (dev == DEV_KEYBOARD) {
        SDL_Scancode sc = SDL_GetScancodeFromName(id);
        return sc == SDL_SCANCODE_UNKNOWN ? -2 : (int)sc;
    }
    if (!strcmp(id, "lefttrigger"))
        return PAD_LT;
    if (!strcmp(id, "righttrigger"))
        return PAD_RT;
    SDL_GameControllerButton b = SDL_GameControllerGetButtonFromString(id);
    return b == SDL_CONTROLLER_BUTTON_INVALID ? -2 : (int)b;
}

static void ini_key(int dev, int act, int slot, char *buf, size_t size)
{
    snprintf(buf, size, "%s%s%s", dev == DEV_KEYBOARD ? "Key" : "Pad", act_ids[act],
             slot ? "2" : "");
}

void input_load(const char *ini)
{
    input_reset(DEV_KEYBOARD);
    input_reset(DEV_PAD);
    for (int dev = 0; dev < 2; dev++)
        for (int a = 0; a < ACT_COUNT; a++)
            for (int s = 0; s < BIND_SLOTS; s++) {
                char key[48], val[64];
                ini_key(dev, a, s, key, sizeof key);
                if (!w16_ini_get(ini, "Controls", key, val, sizeof val))
                    continue;   /* not set: keep the default */
                int code = code_from_id(dev, val);
                if (code != -2)
                    binds[dev][a][s] = code;
            }
}

void input_save(const char *ini)
{
    for (int dev = 0; dev < 2; dev++)
        for (int a = 0; a < ACT_COUNT; a++)
            for (int s = 0; s < BIND_SLOTS; s++) {
                char key[48], val[64];
                ini_key(dev, a, s, key, sizeof key);
                code_id(dev, binds[dev][a][s], val, sizeof val);
                w16_ini_set(ini, "Controls", key, val);
            }
}
