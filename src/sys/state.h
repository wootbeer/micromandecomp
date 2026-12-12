/* state.h: save states and rewinding (state.c), and what each part of the port puts in a state. */
#ifndef PORT_STATE_H
#define PORT_STATE_H

#include <stddef.h>
#include <stdint.h>

/* A state being written, and one being read. Each piece starts 8-byte aligned so the pointers in it
 * can be found and rebased (see state.c). */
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
/* the memory ranges a state's pointers can point into, rebased when a state is read from a file */
int w16_user_object_range(int i, const void **base, size_t *size);
int w16_kernel_object_range(int i, const void **base, size_t *size);

/* the game's clock (w16_user.c), used by timers and GetTickCount; speed in percent */
uint32_t w16_clock(void);
void w16_set_speed(int percent);
uint32_t w16_ticks_done(void);

/* from the platform */
void state_request_save(int slot);
void state_request_load(int slot);
/* the autosave slot, written when the app goes to the background (Android may then kill it) */
#define STATE_AUTO_SLOT 9
void state_request_autosave(void);
/* 1 if states are written to files (64-bit builds only); 32-bit builds keep them in memory */
int state_files(void);
void state_rewinding(int on);
void state_set_rewind(int enabled);
void state_set_speed(int percent);  /* the speed when not rewinding (fast-forward) */
/* called from the message loop between the game's messages: does the requested save/load/rewind */
void state_safe_point(void);

#endif
