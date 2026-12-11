/* input.h: what the keys and gamepad buttons do: the player's bindings (the Keyboard and Gamepad
 * pages of the Port Settings panel), kept in the port's ini file. */
#ifndef PORT_INPUT_H
#define PORT_INPUT_H

#include <stddef.h>

/* what a key or button can do while playing */
enum {
    ACT_LEFT, ACT_RIGHT, ACT_UP, ACT_DOWN,
    ACT_JUMP, ACT_FIRE, ACT_FIRE2,
    ACT_PAUSE, ACT_MENU,
    ACT_FAST, ACT_REWIND, ACT_QSAVE, ACT_QLOAD,
    ACT_COUNT
};

enum { DEV_KEYBOARD, DEV_PAD };
#define BIND_SLOTS 2            /* two keys (or buttons) for each action */
#define BIND_NONE (-1)

/* a gamepad's inputs: SDL_GameControllerButton values, then the two triggers */
#define PAD_LT 21
#define PAD_RT 22
#define PAD_INPUTS 23

const char *input_action_name(int act);
/* the key the game reads for an action that is held (VK_LEFT, VK_SPACE...), or 0 */
int input_action_vk(int act);
/* the action of a key (SDL scancode) or a gamepad input, or -1 */
int input_action_of(int dev, int code);
int input_binding(int dev, int act, int slot);
/* binds code to act's slot; the code leaves any other action it was on */
void input_bind(int dev, int act, int slot, int code);
void input_reset(int dev);
/* "Space", "Left Shift", "A", "LB", "-" */
void input_code_name(int dev, int code, char *buf, size_t size);

void input_load(const char *ini);
void input_save(const char *ini);

#endif
