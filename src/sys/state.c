/* state.c: save states and rewinding.
 *
 * A state is everything the game is: the arena (all it allocated: rooms, sprites, pages, images,
 * its DCs and palettes; see w16_kernel.c), its global variables (state_vars.c), and the parts of the
 * Windows layer it changes: the screen and palette, the timers and queued messages, the random
 * generator, the music playing. One is taken or put back only between the game's messages at the
 * top of its message loop, where nothing of the game is on the stack.
 *
 * Quick save keeps the state in memory and writes it to micro1.st<slot> in the save folder. A state
 * holds pointers (into the arena, the program, the windows, the EXE's resources), and those are at
 * other addresses the next time the program runs: written to a file, every aligned word that points
 * into one of those ranges is noted as (range, offset), and moved to the same place in the range
 * when the file is read. Only a 64-bit build does this (there a word that is not a pointer can't be
 * mistaken for one); a 32-bit build keeps its states for the session only. A file from another
 * build of the program is refused.
 *
 * Rewinding: after every tick the state is taken and only what changed is kept (the bytes XORed with
 * the state before, runs of zeros left out), for the last 30 seconds. Holding Rewind stops the
 * game's clock and puts them back one after another. */
#include "state.h"
#include "w16_int.h"
#include "ui.h"
#include "hostfs.h"

#include <stdlib.h>
#include <string.h>

#define STATE_MAGIC "MicroMan state\n"
#define STATE_VERSION 1

/* --- reading and writing ---------------------------------------------------------------------- */

static void out_reserve(StateOut *o, size_t n)
{
    if (o->len + n <= o->cap)
        return;
    size_t cap = o->cap ? o->cap : 1 << 20;
    while (cap < o->len + n)
        cap *= 2;
    uint8_t *p = realloc(o->p, cap);
    if (!p)
        plat_fatal("out of memory for a save state");
    o->p = p;
    o->cap = cap;
}

void state_put(StateOut *o, const void *data, size_t n)
{
    size_t pad = (8 - (o->len & 7)) & 7;
    out_reserve(o, pad + n);
    memset(o->p + o->len, 0, pad);
    o->len += pad;
    memcpy(o->p + o->len, data, n);
    o->len += n;
}

const void *state_peek(StateIn *in, size_t n)
{
    size_t at = (in->at + 7) & ~(size_t)7;
    if (in->bad || at > in->len || in->len - at < n) {
        in->bad = 1;
        return NULL;
    }
    in->at = at + n;
    return in->p + at;
}

void state_get(StateIn *in, void *data, size_t n)
{
    const void *p = state_peek(in, n);
    if (p)
        memcpy(data, p, n);
    else
        memset(data, 0, n);
}

/* --- taking and putting back ------------------------------------------------------------------ */

static void take(StateOut *o)
{
    o->len = 0;
    uint32_t version = STATE_VERSION;
    state_put(o, &version, sizeof version);
    w16_kernel_state_save(o);
    uint32_t n = (uint32_t)game_state_var_count;
    state_put(o, &n, sizeof n);
    for (int i = 0; i < game_state_var_count; i++)
        state_put(o, game_state_vars[i].addr, game_state_vars[i].size);
    w16_user_state_save(o);
    w16_music_state_save(o);
}

static int load_pass(const uint8_t *p, size_t len, int dry)
{
    StateIn in = {p, len, 0, 0, dry};
    uint32_t version = 0, n = 0;
    state_get(&in, &version, sizeof version);
    if (version != STATE_VERSION)
        return 0;
    w16_kernel_state_load(&in);
    state_get(&in, &n, sizeof n);
    if (n != (uint32_t)game_state_var_count)
        return 0;
    for (int i = 0; i < game_state_var_count; i++) {
        const void *v = state_peek(&in, game_state_vars[i].size);
        if (v && !dry)
            memcpy(game_state_vars[i].addr, v, game_state_vars[i].size);
    }
    w16_user_state_load(&in);
    w16_music_state_load(&in);
    return !in.bad && in.at <= in.len;
}

/* checked first, so a state that doesn't fit changes nothing */
static int put_back(const uint8_t *p, size_t len)
{
    return load_pass(p, len, 1) && load_pass(p, len, 0);
}

/* --- pointers, for files ---------------------------------------------------------------------- */

/* the ranges: 0 the arena, then the windows and the EXE's parts, last the program itself (code and
 * data, within 64 MB of one of its variables) */
#define MAX_RANGES 24
typedef struct {
    uintptr_t base;
    size_t size;
} Range;

static int ranges(Range *r)
{
    int n = 0;
    r[n++] = (Range){(uintptr_t)w16_arena_bytes(), (size_t)96 << 20};
    const void *b;
    size_t s;
    for (int i = 0; n < MAX_RANGES - 1 && w16_user_object_range(i, &b, &s); i++)
        r[n++] = (Range){(uintptr_t)b, s};
    for (int i = 0; n < MAX_RANGES - 1 && w16_kernel_object_range(i, &b, &s); i++)
        r[n++] = (Range){(uintptr_t)b, s};
    uintptr_t anchor = (uintptr_t)&game_state_var_count;
    r[n++] = (Range){anchor - ((uintptr_t)64 << 20), (size_t)128 << 20};
    return n;
}

/* the build: where some of the program's functions and variables are, from one of its variables;
 * any other build has them elsewhere */
static void build_id(int64_t id[4])
{
    uintptr_t anchor = (uintptr_t)&game_state_var_count;
    id[0] = (int64_t)((uintptr_t)&state_put - anchor);
    id[1] = (int64_t)((uintptr_t)&w16_alloc - anchor);
    id[2] = (int64_t)((uintptr_t)game_state_vars[0].addr - anchor);
    id[3] = (int64_t)((uintptr_t)game_state_vars[game_state_var_count - 1].addr - anchor);
}

#define FILE_STATES (sizeof(void *) == 8)

typedef struct {
    uint32_t at;                /* offset in the state */
    uint32_t range;
} Reloc;

/* --- compression: runs of zeros left out -------------------------------------------------------- */

static void put_varint(StateOut *o, size_t v)
{
    uint8_t b[10];
    int n = 0;
    do {
        b[n] = v & 0x7f;
        v >>= 7;
        if (v)
            b[n] |= 0x80;
        n++;
    } while (v);
    out_reserve(o, (size_t)n);
    memcpy(o->p + o->len, b, (size_t)n);
    o->len += (size_t)n;
}

static size_t get_varint(const uint8_t **p, const uint8_t *end)
{
    size_t v = 0;
    int shift = 0;
    while (*p < end) {
        uint8_t b = *(*p)++;
        v |= (size_t)(b & 0x7f) << shift;
        if (!(b & 0x80))
            break;
        shift += 7;
    }
    return v;
}

/* a XOR b (b shorter or longer: zeros past its end), as runs: zeros, then bytes */
static void xor_encode(StateOut *o, const uint8_t *a, size_t alen, const uint8_t *b, size_t blen)
{
    size_t len = alen > blen ? alen : blen, i = 0;
#define X(k) ((uint8_t)(((k) < alen ? a[k] : 0) ^ ((k) < blen ? b[k] : 0)))
    while (i < len) {
        size_t z = i;
        /* zero runs, a word at a time where both are there */
        while (z + 8 <= alen && z + 8 <= blen && !memcmp(a + z, b + z, 8))
            z += 8;
        while (z < len && X(z) == 0)
            z++;
        size_t d = z;
        /* bytes up to the next run of at least 8 zeros */
        size_t zeros = 0;
        while (d < len) {
            if (X(d) == 0) {
                if (++zeros >= 8)
                    break;
            } else {
                zeros = 0;
            }
            d++;
        }
        size_t lit_end = d < len ? d + 1 - zeros : len;
        if (lit_end < z)
            lit_end = z;
        put_varint(o, z - i);
        put_varint(o, lit_end - z);
        out_reserve(o, lit_end - z);
        for (size_t k = z; k < lit_end; k++)
            o->p[o->len++] = X(k);
        i = lit_end;
    }
#undef X
}

/* XORs the runs into buf (len bytes) */
static void xor_decode(uint8_t *buf, size_t len, const uint8_t *code, size_t code_len)
{
    const uint8_t *p = code, *end = code + code_len;
    size_t i = 0;
    while (p < end && i <= len) {
        i += get_varint(&p, end);
        size_t n = get_varint(&p, end);
        if (n > (size_t)(end - p) || i + n > len)
            return;
        for (size_t k = 0; k < n; k++)
            buf[i + k] ^= p[k];
        p += n;
        i += n;
    }
}

/* --- quick save ------------------------------------------------------------------------------- */

#define SLOTS 10
static StateOut slots[SLOTS];
static int slot_full[SLOTS];
static int want_save = -1, want_load = -1;

static void slot_path(int slot, char *buf, size_t size)
{
    char name[16];
    snprintf(name, sizeof name, "micro1.st%d", slot);
    snprintf(buf, size, "%s%c%s", w16_save_dir(), HOST_SEP, name);
}

static int write_file(int slot, const StateOut *st)
{
    if (!FILE_STATES)
        return 0;
    Range r[MAX_RANGES];
    int nr = ranges(r);
    /* the pointers: noted, and written as offsets in their range */
    uint8_t *copy = malloc(st->len ? st->len : 1);
    Reloc *rel = NULL;
    size_t nrel = 0, caprel = 0;
    if (!copy)
        return 0;
    memcpy(copy, st->p, st->len);
    for (size_t at = 0; at + 8 <= st->len; at += 8) {
        uint64_t w;
        memcpy(&w, copy + at, 8);
        for (int k = 0; k < nr; k++) {
            if (w >= r[k].base && w - r[k].base < r[k].size) {
                if (nrel == caprel) {
                    caprel = caprel ? caprel * 2 : 4096;
                    Reloc *nre = realloc(rel, caprel * sizeof *rel);
                    if (!nre) {
                        free(rel);
                        free(copy);
                        return 0;
                    }
                    rel = nre;
                }
                rel[nrel++] = (Reloc){(uint32_t)at, (uint32_t)k};
                w -= r[k].base;
                memcpy(copy + at, &w, 8);
                break;
            }
        }
    }
    /* the file: magic, the build, counts, the relocations, then the state with its zero runs
     * left out (XOR with nothing) */
    StateOut code = {0};
    xor_encode(&code, copy, st->len, NULL, 0);
    StateOut file = {0};
    out_reserve(&file, 64);
    memcpy(file.p, STATE_MAGIC, sizeof STATE_MAGIC - 1);
    file.len = sizeof STATE_MAGIC - 1;
    int64_t id[4];
    build_id(id);
    uint64_t counts[4] = {(uint64_t)nr, (uint64_t)nrel, (uint64_t)st->len, (uint64_t)code.len};
    state_put(&file, id, sizeof id);
    state_put(&file, counts, sizeof counts);
    state_put(&file, rel, nrel * sizeof *rel);
    state_put(&file, code.p, code.len);
    free(code.p);
    free(rel);
    free(copy);

    char path[1200], tmp[1210];
    slot_path(slot, path, sizeof path);
    snprintf(tmp, sizeof tmp, "%s.new", path);
    FILE *f = hostfs_fopen(tmp, "wb");
    int ok = f && fwrite(file.p, 1, file.len, f) == file.len;
    if (f && fclose(f) != 0)
        ok = 0;
    if (ok) {
        hostfs_remove(path);
        ok = hostfs_rename(tmp, path);
    }
    free(file.p);
    plat_log("state %d: %s %s", slot, ok ? "written to" : "cannot write", path);
    return ok;
}

static int read_file(int slot, StateOut *st)
{
    if (!FILE_STATES)
        return 0;
    char path[1200];
    slot_path(slot, path, sizeof path);
    FILE *f = hostfs_fopen(path, "rb");
    if (!f)
        return 0;
    fseek(f, 0, SEEK_END);
    long size = ftell(f);
    fseek(f, 0, SEEK_SET);
    uint8_t *data = size > 0 ? malloc((size_t)size) : NULL;
    int ok = data && fread(data, 1, (size_t)size, f) == (size_t)size;
    fclose(f);
    if (!ok || (size_t)size < sizeof STATE_MAGIC || memcmp(data, STATE_MAGIC, sizeof STATE_MAGIC - 1)) {
        free(data);
        return 0;
    }
    /* the header after the magic, in the aligned layout state_put wrote */
    StateIn in = {data, (size_t)size, sizeof STATE_MAGIC - 1, 0, 0};
    int64_t id[4], now[4];
    uint64_t counts[4];
    state_get(&in, id, sizeof id);
    state_get(&in, counts, sizeof counts);
    build_id(now);
    Range r[MAX_RANGES];
    int nr = ranges(r);
    if (in.bad || memcmp(id, now, sizeof id) || counts[0] != (uint64_t)nr) {
        plat_log("state %d: %s is from another build of the program, or another set-up", slot, path);
        free(data);
        return 0;
    }
    const Reloc *rel = state_peek(&in, (size_t)counts[1] * sizeof(Reloc));
    const uint8_t *code = state_peek(&in, (size_t)counts[3]);
    if (!rel || !code || counts[2] > ((uint64_t)256 << 20)) {
        free(data);
        return 0;
    }
    size_t code_len = (size_t)counts[3];
    st->len = 0;
    out_reserve(st, (size_t)counts[2]);
    memset(st->p, 0, (size_t)counts[2]);
    st->len = (size_t)counts[2];
    xor_decode(st->p, st->len, code, code_len);
    for (uint64_t i = 0; i < counts[1]; i++) {
        if (rel[i].at + 8 > st->len || rel[i].range >= (uint32_t)nr)
            continue;
        uint64_t w;
        memcpy(&w, st->p + rel[i].at, 8);
        w += r[rel[i].range].base;
        memcpy(st->p + rel[i].at, &w, 8);
    }
    free(data);
    return 1;
}

void state_request_save(int slot)
{
    if (slot >= 0 && slot < SLOTS)
        want_save = slot;
}

int state_files(void)
{
    return FILE_STATES;
}

void state_request_autosave(void)
{
    if (FILE_STATES)                    /* one kept in memory would go with the app */
        want_save = STATE_AUTO_SLOT;
}

void state_request_load(int slot)
{
    if (slot >= 0 && slot < SLOTS)
        want_load = slot;
}

/* --- rewinding -------------------------------------------------------------------------------- */

#define REWIND_MAX 600                  /* ticks: 30 s at the usual speed */
#define REWIND_BYTES ((size_t)64 << 20)
#define REWIND_STEP_MS 40               /* a tick back every 40 ms while rewinding */

typedef struct {
    uint8_t *code;              /* this state XOR the one before it */
    size_t code_len;
    size_t prev_len;            /* the length of the one before */
} Step;

static int rewind_on = 1, rewinding;
static StateOut last;           /* the latest state */
static Step steps[REWIND_MAX];
static int step_first, step_count;
static size_t step_bytes;
static uint32_t last_tick_seen, last_step_time;
static int speed = 100;

static void drop_oldest(void);

static void clear_history(void)
{
    while (step_count)
        drop_oldest();
    last.len = 0;
}

void state_set_rewind(int enabled)
{
    rewind_on = enabled;
    if (!enabled)
        clear_history();
}

void state_set_speed(int percent)
{
    speed = percent;
    if (!rewinding)
        w16_set_speed(speed);
}

void state_rewinding(int on)
{
    if (on == rewinding)
        return;
    rewinding = on;
    plat_log("rewind %s: %d steps kept (%u KB)", on ? "on" : "off", step_count, (unsigned)(step_bytes >> 10));
    w16_set_speed(on ? 0 : speed);      /* the game stands still meanwhile */
    last_step_time = 0;
}

static void drop_oldest(void)
{
    Step *s = &steps[step_first];
    step_bytes -= s->code_len;
    free(s->code);
    s->code = NULL;
    step_first = (step_first + 1) % REWIND_MAX;
    step_count--;
}

/* after a tick: the state, and what changed since the last */
static void remember(void)
{
    static StateOut now;
    take(&now);
    if (last.len) {
        StateOut code = {0};
        xor_encode(&code, now.p, now.len, last.p, last.len);
        while (step_count && (step_count == REWIND_MAX || step_bytes + code.len > REWIND_BYTES))
            drop_oldest();
        Step *s = &steps[(step_first + step_count) % REWIND_MAX];
        s->code = code.p;
        s->code_len = code.len;
        s->prev_len = last.len;
        step_bytes += code.len;
        step_count++;
    }
    /* now becomes last (swap the buffers) */
    StateOut t = last;
    last = now;
    now = t;
}

/* one tick back */
static int step_back(void)
{
    if (!step_count || !last.len)
        return 0;
    Step *s = &steps[(step_first + step_count - 1) % REWIND_MAX];
    size_t len = last.len > s->prev_len ? last.len : s->prev_len;
    out_reserve(&last, len - last.len);
    memset(last.p + last.len, 0, len - last.len);
    xor_decode(last.p, len, s->code, s->code_len);
    last.len = s->prev_len;
    step_bytes -= s->code_len;
    free(s->code);
    s->code = NULL;
    step_count--;
    return put_back(last.p, last.len);
}

/* --- between the game's messages -------------------------------------------------------------- */

void state_safe_point(void)
{
    /* the port's menu or settings being open does not stop the autosave: the app may not come
     * back from the background (the game is at the top of its loop either way) */
    if (ui_active() && want_save != STATE_AUTO_SLOT)
        return;
    if (want_save >= 0) {
        int slot = want_save;
        want_save = -1;
        take(&slots[slot]);
        slot_full[slot] = 1;
        int written = write_file(slot, &slots[slot]);
        char msg[64];
        if (slot == STATE_AUTO_SLOT)
            snprintf(msg, sizeof msg, written || !FILE_STATES ? "Autosaved" : "Autosaved for now: cannot write the file");
        else
            snprintf(msg, sizeof msg, !FILE_STATES ? "Saved until the app closes" : written ? "Saved (slot %d)" : "Saved for now (slot %d): cannot write the file", slot);
        ui_status_text(msg);
        plat_log("state %d saved: %u KB, arena %u KB", slot, (unsigned)(slots[slot].len >> 10),
                 (unsigned)(w16_arena_used() >> 10));
    }
    if (want_load >= 0) {
        int slot = want_load;
        want_load = -1;
        int ok = 0;
        if (!slot_full[slot] && read_file(slot, &slots[slot]))
            slot_full[slot] = 1;
        if (slot_full[slot])
            ok = put_back(slots[slot].p, slots[slot].len);
        ui_status_text(ok ? "Loaded" : slot_full[slot] ? "That state can't be loaded" : "Nothing saved yet");
        if (ok) {
            /* the rewind history was of another time line */
            clear_history();
            last_tick_seen = w16_ticks_done();
        }
    }
    if (rewinding) {
        uint32_t now = plat_ticks();
        if (now - last_step_time >= REWIND_STEP_MS) {
            last_step_time = now;
            if (step_back())
                last_tick_seen = w16_ticks_done();
        }
        return;
    }
    uint32_t ticks = w16_ticks_done();
    if (rewind_on && ticks != last_tick_seen) {
        last_tick_seen = ticks;
        remember();
    }
}
