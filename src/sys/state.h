/* state.h: save states and rewinding (state.c), and what each part of the port puts in a state. */
#ifndef PORT_STATE_H
#define PORT_STATE_H

#include <stddef.h>
#include <stdint.h>

/* a state being written, and one being read; each piece starts 8-byte aligned, so pointers in it
 * stay aligned and can be found (see state.c) */
typedef struct {
    uint8_t *p;
    size_t len, cap;
} StateOut;

typedef struct {
    const uint8_t *p;
    size_t len, at;
    int bad;                    /* read past the end */
    int dry;                    /* only check it: nothing is put back */
} StateIn;

void state_put(StateOut *o, const void *data, size_t n);
void state_get(StateIn *in, void *data, size_t n);
const void *state_peek(StateIn *in, size_t n);  /* the next n bytes in place (aligned), or NULL */

/* the game's global variables a state keeps (src/game/state_vars.c) */
typedef struct {
    void *addr;
    size_t size;
} StateVar;
extern const StateVar game_state_vars[];
extern const int game_state_var_count;

/* each part of the port: what it puts in a state, and putting it back */
void w16_kernel_state_save(StateOut *o);
void w16_kernel_state_load(StateIn *in);
void w16_user_state_save(StateOut *o);
void w16_user_state_load(StateIn *in);
void w16_music_state_save(StateOut *o);
void w16_music_state_load(StateIn *in);
/* the ranges a state's pointers point into (state.c rebases them when a state is read from a
 * file): the windows, the EXE and its resource table */
int w16_user_object_range(int i, const void **base, size_t *size);
int w16_kernel_object_range(int i, const void **base, size_t *size);

/* the game's clock (w16_user.c): what timers and GetTickCount count, at a speed in percent */
uint32_t w16_clock(void);
void w16_set_speed(int percent);
int w16_speed(void);
uint32_t w16_ticks_done(void);

/* from the platform */
void state_request_save(int slot);
void state_request_load(int slot);
/* the autosave: its own slot, written when a phone or handheld puts the app in the background
 * (Android may then close it without warning) */
#define STATE_AUTO_SLOT 9
void state_request_autosave(void);
/* whether states are written to files (64-bit builds): a 32-bit build keeps them until it closes,
 * and has no autosave */
int state_files(void);
void state_rewinding(int on);
void state_set_rewind(int enabled);
void state_set_speed(int percent);  /* the speed when not rewinding (fast-forward) */
/* from the message loop, between the game's messages: does what was asked */
void state_safe_point(void);

#endif
