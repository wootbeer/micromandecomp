/* w16_sound.c: MMSYSTEM and WAVEMIX.DLL for the port: sndPlaySound, WaveMix's channels, and MIDI
 * music through MCI ("open micro1.m01 type sequencer alias CurMusic", "play CurMusic notify").
 *
 * Everything is mixed here into one SDL audio stream. Music plays on an emulated OPL3 FM chip with
 * a General MIDI instrument bank, both built into the program (opl_music.cpp), so it sounds like a
 * Sound Blaster of the time with nothing to install. A SoundFont (.sf2) put next to the game, or
 * named in the settings, is played by TinySoundFont instead. */
#include "w16_int.h"
#include "sound.h"
#include "opl_music.h"
#include "hostfs.h"
#include "state.h"

#include <SDL.h>
#include <ctype.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

#define TSF_IMPLEMENTATION
#define TSF_STATIC
#include "vendor/tsf.h"
#define TML_IMPLEMENTATION
#define TML_STATIC
#include "vendor/tml.h"

#define RATE 44100

static SDL_AudioDeviceID dev;
static SoundSettings settings = {100, 100, 100, ""};

/* --- decoded sounds --------------------------------------------------------------------------- */

typedef struct Wave {
    const void *key;            /* where it came from: a resource's data, or a file name copy */
    int16_t *pcm;               /* mono */
    int len;                    /* samples */
    int rate;
    struct Wave *next;
} Wave;

static Wave *waves;

static unsigned rd16(const uint8_t *p) { return p[0] | p[1] << 8; }
static uint32_t rd32(const uint8_t *p) { return rd16(p) | (uint32_t)rd16(p + 2) << 16; }

/* a RIFF WAVE image to 16-bit mono */
static Wave *wave_decode(const void *key, const uint8_t *b, size_t size)
{
    for (Wave *w = waves; w; w = w->next)
        if (w->key == key)
            return w;
    if (size < 12 || memcmp(b, "RIFF", 4) || memcmp(b + 8, "WAVE", 4))
        return NULL;
    int fmt = 0, ch = 1, rate = 11025, bits = 8;
    const uint8_t *data = NULL;
    size_t dlen = 0;
    for (size_t p = 12; p + 8 <= size;) {
        uint32_t n = rd32(b + p + 4);
        if (!memcmp(b + p, "fmt ", 4) && p + 24 <= size) {
            fmt = (int)rd16(b + p + 8);
            ch = (int)rd16(b + p + 10);
            rate = (int)rd32(b + p + 12);
            bits = (int)rd16(b + p + 22);
        } else if (!memcmp(b + p, "data", 4)) {
            data = b + p + 8;
            dlen = n;
            if (p + 8 + dlen > size)
                dlen = size - p - 8;
        }
        p += 8 + n + (n & 1);
    }
    if (fmt != 1 || !data || (bits != 8 && bits != 16) || ch < 1)
        return NULL;
    int frame = ch * bits / 8;
    Wave *w = calloc(1, sizeof *w);
    w->key = key;
    w->rate = rate > 0 ? rate : 11025;
    w->len = (int)(dlen / frame);
    w->pcm = malloc(sizeof(int16_t) * (w->len ? w->len : 1));
    for (int i = 0; i < w->len; i++) {
        int sum = 0;
        for (int c = 0; c < ch; c++) {
            const uint8_t *s = data + (size_t)i * frame + c * bits / 8;
            sum += bits == 8 ? (s[0] - 128) << 8 : (int16_t)rd16(s);
        }
        w->pcm[i] = (int16_t)(sum / ch);
    }
    w->next = waves;
    waves = w;
    return w;
}

static Wave *wave_file(const char *name)
{
    char path[1100];
    if (!w16_find_file(name, path, sizeof path))
        return NULL;
    /* files are keyed by their name, kept */
    for (Wave *w = waves; w; w = w->next)
        if (w->key && strcmp((const char *)w->key, path) == 0)
            return w;
    FILE *f = hostfs_fopen(path, "rb");
    if (!f)
        return NULL;
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    uint8_t *b = malloc(n > 0 ? n : 1);
    size_t got = fread(b, 1, n, f);
    fclose(f);
    Wave *w = wave_decode(strdup(path), b, got);
    free(b);
    return w;
}

/* --- voices ----------------------------------------------------------------------------------- */

#define NVOICES 9               /* 8 WaveMix channels and sndPlaySound */
#define VOICE_SND 8
#define QLEN 8

typedef struct {
    Wave *wave;
    uint64_t pos;               /* 16.16; 64 bits, as some effects are longer than 65536 samples */
    uint32_t step;
    int loops;                  /* -1 forever */
    Wave *queue[QLEN];
    int qloops[QLEN];
    int nq;
} Voice;

static Voice voices[NVOICES];
static uint32_t lru[NVOICES];
static uint32_t lru_clock;

static void voice_start(Voice *v, Wave *w, int loops)
{
    v->wave = w;
    v->pos = 0;
    v->step = (uint32_t)(((uint64_t)w->rate << 16) / RATE);
    v->loops = loops;
}

static int voice_mix(Voice *v, float *out, int frames, float gain)
{
    int done = 0;
    while (v->wave && done < frames) {
        Wave *w = v->wave;
        uint64_t idx = v->pos >> 16;
        if (idx >= (uint64_t)w->len) {
            if (v->loops != 0) {
                if (v->loops > 0)
                    v->loops--;
                v->pos = 0;
                continue;
            }
            if (v->nq) {
                Wave *n = v->queue[0];
                int l = v->qloops[0];
                memmove(v->queue, v->queue + 1, (v->nq - 1) * sizeof v->queue[0]);
                memmove(v->qloops, v->qloops + 1, (v->nq - 1) * sizeof v->qloops[0]);
                v->nq--;
                voice_start(v, n, l);
                continue;
            }
            v->wave = NULL;
            break;
        }
        uint32_t frac = v->pos & 0xffff;
        int s0 = w->pcm[idx], s1 = idx + 1 < (uint64_t)w->len ? w->pcm[idx + 1] : s0;
        float s = (s0 + (s1 - s0) * (frac / 65536.0f)) / 32768.0f * gain;
        out[done * 2] += s;
        out[done * 2 + 1] += s;
        v->pos += v->step;
        done++;
    }
    return v->wave != NULL;
}

/* --- music ------------------------------------------------------------------------------------ */

static tsf *sf;                 /* the SoundFont synthesizer, if there is a SoundFont */

static OplMusic *opl;          /* the OPL3 player, used when there is no SoundFont */

/* the song being played */
typedef struct {
    char alias[32];
    char file[64];
    int id;
    tml_message *song;          /* for TinySoundFont */
    tml_message *at;
    unsigned char *mid;         /* the file, for the OPL3 player */
    size_t midsize;
    double ms;                  /* position */
    int playing;
    HWND notify;
    int ended;                  /* reached the end: notify from the game thread */
    int open;
} Song;

#define NSONGS 4
static Song songs[NSONGS];
static int next_id = 1;
static Song *opl_song;          /* the song loaded into the OPL3 player */

static void synth_event(const tml_message *m)
{
    int ch = m->channel & 15;
    switch (m->type) {
    case TML_PROGRAM_CHANGE: tsf_channel_set_presetnumber(sf, ch, m->program, ch == 9); break;
    case TML_NOTE_ON: tsf_channel_note_on(sf, ch, m->key, m->velocity / 127.0f); break;
    case TML_NOTE_OFF: tsf_channel_note_off(sf, ch, m->key); break;
    case TML_PITCH_BEND: tsf_channel_set_pitchwheel(sf, ch, m->pitch_bend); break;
    case TML_CONTROL_CHANGE: tsf_channel_midi_control(sf, ch, m->control, m->control_value); break;
    }
}

static void synth_all_off(void)
{
    if (sf) {
        tsf_note_off_all(sf);
        for (int c = 0; c < 16; c++)
            tsf_channel_midi_control(sf, c, 121, 0);
    }
}

/* SoundFont: send the song's events up to its new position */
static void song_advance(Song *s, double ms)
{
    s->ms += ms;
    while (s->at && s->at->time <= s->ms) {
        synth_event(s->at);
        s->at = s->at->next;
    }
    if (!s->at) {
        s->playing = 0;
        s->ended = 1;
    }
}

/* --- the audio callback ----------------------------------------------------------------------- */

static float mixbuf[4096 * 2];
static int16_t oplbuf[4096 * 2];

static void audio_cb(void *ud, Uint8 *stream, int bytes)
{
    (void)ud;
    int16_t *out = (int16_t *)stream;
    int frames = bytes / 4;
    while (frames > 0) {
        int n = frames > 4096 ? 4096 : frames;
        memset(mixbuf, 0, sizeof(float) * n * 2);
        float fx = settings.master / 100.0f * settings.effects / 100.0f;
        float mu = settings.master / 100.0f * settings.music / 100.0f;
        for (int i = 0; i < NVOICES; i++)
            voice_mix(&voices[i], mixbuf, n, fx * 0.9f);
        if (sf) {
            /* in steps of up to 64 frames so events land close to their time */
            tsf_set_volume(sf, mu);
            for (int done = 0; done < n;) {
                int step = n - done > 64 ? 64 : n - done;
                for (int i = 0; i < NSONGS; i++)
                    if (songs[i].playing)
                        song_advance(&songs[i], step * 1000.0 / RATE);
                tsf_render_float(sf, mixbuf + done * 2, step, 1);
                done += step;
            }
        } else if (opl && opl_song && opl_song->playing) {
            opl_render(opl, oplbuf, (unsigned)n);
            float g = mu * 0.55f / 32768.0f;   /* the chip alone reaches full scale: room for effects */
            for (int i = 0; i < n * 2; i++)
                mixbuf[i] += oplbuf[i] * g;
            if (opl_at_end(opl)) {
                opl_song->playing = 0;
                opl_song->ended = 1;
            }
        }
        for (int i = 0; i < n * 2; i++) {
            float s = mixbuf[i];
            int v = (int)(s * 32767.0f);
            out[i] = (int16_t)(v > 32767 ? 32767 : v < -32768 ? -32768 : v);
        }
        out += n * 2;
        frames -= n;
    }
}

static void lock(void) { if (dev) SDL_LockAudioDevice(dev); }
static void unlock(void) { if (dev) SDL_UnlockAudioDevice(dev); }

/* --- sndPlaySound ----------------------------------------------------------------------------- */

BOOL sndPlaySound(LPCSTR sound, UINT flags)
{
    Voice *v = &voices[VOICE_SND];
    if (!sound) {
        lock();
        v->wave = NULL;
        v->nq = 0;
        unlock();
        return TRUE;
    }
    Wave *w;
    if (flags & SND_MEMORY) {
        const uint8_t *b = (const uint8_t *)sound;
        w = memcmp(b, "RIFF", 4) == 0 ? wave_decode(b, b, rd32(b + 4) + 8) : NULL;
    } else {
        w = wave_file(sound);
    }
    if (!w)
        return FALSE;
    lock();
    if ((flags & SND_NOSTOP) && v->wave) {
        unlock();
        return FALSE;
    }
    v->nq = 0;
    voice_start(v, w, (flags & SND_LOOP) ? -1 : 0);
    unlock();
    if (!(flags & SND_ASYNC) && dev) {
        /* synchronous: wait for it to finish */
        for (;;) {
            lock();
            int busy = v->wave != NULL;
            unlock();
            if (!busy)
                break;
            plat_pump();
            plat_wait(5);
        }
    }
    return TRUE;
}

UINT waveOutGetNumDevs(void) { return dev ? 1 : 0; }
UINT midiOutGetNumDevs(void) { return 1; }

/* --- WaveMix ---------------------------------------------------------------------------------- */

struct MIXWAVE {
    Wave *wave;
};

static struct w16_object mixer_session = {K_MIXER};
static int channel_open[8];

HWAVEMIX WaveMixInit(void) { return dev ? (HWAVEMIX)&mixer_session : NULL; }
HWAVEMIX WaveMixConfigureInit(void *config) { (void)config; return WaveMixInit(); }
UINT WaveMixActivate(HWAVEMIX mix, BOOL activate) { (void)mix; (void)activate; return 0; }
void WaveMixPump(void) {}

LPMIXWAVE WaveMixOpenWave(HWAVEMIX mix, LPCSTR name, HINSTANCE inst, DWORD flags)
{
    (void)mix;
    (void)inst;
    Wave *w = NULL;
    if (flags & WMIX_RESOURCE) {
        char key[64];
        if ((uintptr_t)name < 0x10000)
            snprintf(key, sizeof key, "#%u", (unsigned)(uintptr_t)name);
        else
            snprintf(key, sizeof key, "%s", name);
        const W16Res *r = w16_resource("WAVE", key);
        if (r)
            w = wave_decode(r->data, r->data, r->size);
    } else if (flags & WMIX_MEMORY) {
        const uint8_t *b = (const uint8_t *)name;
        w = wave_decode(b, b, rd32(b + 4) + 8);
    } else {
        w = wave_file(name);
    }
    if (!w)
        return NULL;
    LPMIXWAVE m = calloc(1, sizeof *m);
    m->wave = w;
    return m;
}

UINT WaveMixOpenChannel(HWAVEMIX mix, int channel, DWORD flags)
{
    (void)mix;
    if (flags == WMIX_OPENALL)
        channel = 8;
    if (flags == WMIX_OPENCOUNT || flags == WMIX_OPENALL) {
        for (int i = 0; i < channel && i < 8; i++)
            channel_open[i] = 1;
    } else if (channel >= 0 && channel < 8) {
        channel_open[channel] = 1;
    }
    return 0;
}

UINT WaveMixPlay(MIXPLAYPARAMS *p)
{
    if (!p || !p->lpMixWave)
        return 1;
    int ch = p->iChannel;
    lock();
    if (p->dwFlags & WMIX_USELRUCHANNEL) {
        int best = -1;
        for (int i = 0; i < 8; i++)
            if (channel_open[i] && !voices[i].wave) {
                best = i;
                break;
            }
        if (best < 0)
            for (int i = 0; i < 8; i++)
                if (channel_open[i] && (best < 0 || lru[i] < lru[best]))
                    best = i;
        ch = best < 0 ? ch : best;
    }
    if (ch < 0 || ch >= 8) {
        unlock();
        return 1;
    }
    Voice *v = &voices[ch];
    int loops = p->wLoops == 0xffff ? -1 : p->wLoops;
    if ((p->dwFlags & WMIX_CLEARQUEUE) || !v->wave) {
        v->nq = 0;
        voice_start(v, p->lpMixWave->wave, loops);
    } else if (v->nq < QLEN) {
        v->queue[v->nq] = p->lpMixWave->wave;
        v->qloops[v->nq++] = loops;
    }
    lru[ch] = ++lru_clock;
    unlock();
    return 0;
}

UINT WaveMixFlushChannel(HWAVEMIX mix, int channel, DWORD flags)
{
    (void)mix;
    lock();
    for (int i = 0; i < 8; i++)
        if ((flags & WMIX_ALL) || i == channel) {
            voices[i].wave = NULL;
            voices[i].nq = 0;
        }
    unlock();
    return 0;
}

UINT WaveMixCloseChannel(HWAVEMIX mix, int channel, DWORD flags)
{
    WaveMixFlushChannel(mix, channel, flags);
    for (int i = 0; i < 8; i++)
        if ((flags & WMIX_ALL) || i == channel)
            channel_open[i] = 0;
    return 0;
}

UINT WaveMixFreeWave(HWAVEMIX mix, LPMIXWAVE wave)
{
    (void)mix;
    lock();
    for (int i = 0; i < 8; i++)
        if (wave && voices[i].wave == wave->wave)
            voices[i].wave = NULL;
    unlock();
    free(wave);
    return 0;
}

UINT WaveMixCloseSession(HWAVEMIX mix)
{
    WaveMixCloseChannel(mix, 0, WMIX_ALL);
    return 0;
}

/* --- MCI -------------------------------------------------------------------------------------- */

#define MCIERR_INVALID_DEVICE_NAME 263
#define MCIERR_FILE_NOT_FOUND 275
#define MCIERR_UNRECOGNIZED_COMMAND 261
#define MCI_NOTIFY_SUPERSEDED 2
#define MCI_NOTIFY_ABORTED 4

static Song *song_by_alias(const char *a)
{
    for (int i = 0; i < NSONGS; i++)
        if (songs[i].open && strcasecmp(songs[i].alias, a) == 0)
            return &songs[i];
    return NULL;
}

static void song_close(Song *s)
{
    if (s->playing && s->notify)
        w16_post(s->notify, MM_MCINOTIFY, MCI_NOTIFY_ABORTED, s->id);
    s->playing = 0;
    tml_free(s->song);
    SDL_free(s->mid);
    if (opl_song == s)
        opl_song = NULL;
    memset(s, 0, sizeof *s);
}

static int word(const char **p, char *out, size_t size)
{
    while (**p == ' ' || **p == '\t')
        (*p)++;
    size_t n = 0;
    while (**p && **p != ' ' && **p != '\t') {
        if (n + 1 < size)
            out[n++] = **p;
        (*p)++;
    }
    out[n] = 0;
    return n > 0;
}

DWORD mciSendString(LPCSTR cmd, LPSTR ret, UINT retsize, HWND notify)
{
    char verb[32], arg[128], w[64];
    const char *p = cmd;
    if (ret && retsize)
        ret[0] = 0;
    if (!word(&p, verb, sizeof verb) || !word(&p, arg, sizeof arg))
        return MCIERR_UNRECOGNIZED_COMMAND;
    int want_notify = strstr(p, "notify") != NULL;
    DWORD result = 0;
    lock();
    if (!strcasecmp(verb, "open")) {
        char alias[32] = "";
        snprintf(alias, sizeof alias, "%s", arg);
        while (word(&p, w, sizeof w))
            if (!strcasecmp(w, "alias"))
                word(&p, alias, sizeof alias);
        Song *s = song_by_alias(alias);
        if (s)
            song_close(s);
        for (int i = 0; i < NSONGS && !s; i++)
            if (!songs[i].open)
                s = &songs[i];
        char path[1100];
        if (!s) {
            result = MCIERR_INVALID_DEVICE_NAME;
        } else if (!w16_find_file(arg, path, sizeof path) || !(s->mid = SDL_LoadFile(path, &s->midsize))
                   || !(s->song = tml_load_memory(s->mid, (int)s->midsize))) {
            SDL_free(s->mid);
            s->mid = NULL;
            result = MCIERR_FILE_NOT_FOUND;
            plat_log("music: cannot open %s", arg);
        } else {
            s->open = 1;
            s->id = next_id++;
            snprintf(s->alias, sizeof s->alias, "%s", alias);
            snprintf(s->file, sizeof s->file, "%s", arg);
            if (ret && retsize)
                snprintf(ret, retsize, "%d", s->id);
        }
    } else if (!strcasecmp(verb, "close")) {
        if (!strcasecmp(arg, "all")) {
            for (int i = 0; i < NSONGS; i++)
                if (songs[i].open)
                    song_close(&songs[i]);
            synth_all_off();
        } else {
            Song *s = song_by_alias(arg);
            if (s) {
                song_close(s);
                synth_all_off();
            } else {
                result = MCIERR_INVALID_DEVICE_NAME;
            }
        }
    } else if (!strcasecmp(verb, "play")) {
        Song *s = song_by_alias(arg);
        if (!s) {
            result = MCIERR_INVALID_DEVICE_NAME;
        } else {
            int from = -1;
            while (word(&p, w, sizeof w))
                if (!strcasecmp(w, "from") && word(&p, w, sizeof w))
                    from = atoi(w);
            if (s->playing && s->notify)
                w16_post(s->notify, MM_MCINOTIFY, MCI_NOTIFY_SUPERSEDED, s->id);
            int restart = from >= 0 || (sf ? !s->at : opl && (opl_song != s || opl_at_end(opl)));
            if (restart) {
                s->at = s->song;
                s->ms = from > 0 ? from : 0;
                synth_all_off();
                if (sf) {
                    tsf_reset(sf);
                    tsf_channel_set_bank_preset(sf, 9, 128, 0);
                } else if (opl) {
                    /* the player has no seek; "from" is always 0 in the game */
                    if (opl_song == s)
                        opl_rewind(opl);
                    else if (opl_load(opl, s->mid, s->midsize))
                        opl_song = s;
                }
            }
            s->playing = 1;
            s->ended = 0;
            s->notify = want_notify ? notify : NULL;
        }
    } else if (!strcasecmp(verb, "stop") || !strcasecmp(verb, "pause")) {
        Song *s = song_by_alias(arg);
        if (s) {
            if (s->playing && s->notify)
                w16_post(s->notify, MM_MCINOTIFY, MCI_NOTIFY_ABORTED, s->id);
            s->playing = 0;
            s->notify = NULL;
            synth_all_off();
        } else {
            result = MCIERR_INVALID_DEVICE_NAME;
        }
    } else if (!strcasecmp(verb, "resume")) {
        Song *s = song_by_alias(arg);
        if (s)
            s->playing = 1;
    } else {
        result = MCIERR_UNRECOGNIZED_COMMAND;
    }
    unlock();
    if (result)
        plat_log("mci: \"%s\" -> error %lu", cmd, (unsigned long)result);
    return result;
}

void w16_music_poll(void)
{
    lock();
    for (int i = 0; i < NSONGS; i++) {
        Song *s = &songs[i];
        if (s->ended) {
            s->ended = 0;
            if (s->notify)
                w16_post(s->notify, MM_MCINOTIFY, MCI_NOTIFY_SUCCESSFUL, s->id);
            s->notify = NULL;
        }
    }
    unlock();
}

/* --- set-up ----------------------------------------------------------------------------------- */

static char music_name[96] = "nothing";

static void load_soundfont(void)
{
    char path[1100] = "";
    if (settings.soundfont[0]) {
        snprintf(path, sizeof path, "%s", settings.soundfont);
    } else {
        /* any .sf2 next to the game files */
        static const char *names[] = {"soundfont.sf2", "GeneralUser GS.sf2", "GeneralUser-GS.sf2",
                                      "FluidR3_GM.sf2", "default.sf2"};
        for (size_t i = 0; i < sizeof names / sizeof names[0] && !path[0]; i++)
            if (!w16_find_file(names[i], path, sizeof path))
                path[0] = 0;
    }
    if (path[0]) {
        size_t sfsize = 0;
        void *sfdata = SDL_LoadFile(path, &sfsize);     /* UTF-8 paths on Windows too */
        sf = sfdata ? tsf_load_memory(sfdata, (int)sfsize) : NULL;
        SDL_free(sfdata);
        if (sf) {
            tsf_set_output(sf, TSF_STEREO_INTERLEAVED, RATE, -6.0f);
            tsf_set_max_voices(sf, 96);
            tsf_channel_set_bank_preset(sf, 9, 128, 0);
            plat_log("music: SoundFont %s", path);
            const char *base = path + strlen(path);
            while (base > path && base[-1] != '/' && base[-1] != '\\')
                base--;
            snprintf(music_name, sizeof music_name, "SoundFont %s", base);
            return;
        }
        plat_log("music: cannot load SoundFont %s", path);
    }
    opl = opl_new(RATE);
    if (opl)
        snprintf(music_name, sizeof music_name, "OPL3 FM chip (built in)");
    plat_log(opl ? "music: OPL3 FM synthesis with the DMXOPL instruments" : "music: cannot set up the OPL3 player");
}

const char *sound_music_name(void) { return music_name; }

void sound_configure(const SoundSettings *s)
{
    lock();
    settings = *s;
    unlock();
}

void w16_sound_init(void)
{
    load_soundfont();
    if (SDL_InitSubSystem(SDL_INIT_AUDIO) != 0) {
        plat_log("sound: %s", SDL_GetError());
        return;
    }
    SDL_AudioSpec want, have;
    SDL_zero(want);
    want.freq = RATE;
    want.format = AUDIO_S16SYS;
    want.channels = 2;
    want.samples = 1024;
    want.callback = audio_cb;
    dev = SDL_OpenAudioDevice(NULL, 0, &want, &have, 0);
    if (!dev) {
        plat_log("sound: no device (%s); the game plays silent", SDL_GetError());
        return;
    }
    plat_log("sound: %d Hz", have.freq);
    SDL_PauseAudioDevice(dev, 0);
}

void w16_sound_quit(void)
{
    if (dev)
        SDL_CloseAudioDevice(dev);
    dev = 0;
    opl_free(opl);
    opl = NULL;
}

/* --- save states (state.c) --------------------------------------------------------------------
 * Which songs are open and playing. Put back only if that differs from now (so rewinding doesn't
 * restart the music every tick); the song then starts again from its beginning. */

typedef struct {
    int32_t open, playing, notify;
    char alias[32];
    char file[64];
} SavedSong;

static void saved_songs(SavedSong out[NSONGS])
{
    memset(out, 0, sizeof(SavedSong) * NSONGS);
    lock();
    for (int i = 0; i < NSONGS; i++) {
        const Song *s = &songs[i];
        if (!s->open)
            continue;
        out[i].open = 1;
        out[i].playing = s->playing || s->ended;
        out[i].notify = s->notify != NULL;
        memcpy(out[i].alias, s->alias, sizeof out[i].alias);
        memcpy(out[i].file, s->file, sizeof out[i].file);
    }
    unlock();
}

void w16_music_state_save(StateOut *o)
{
    SavedSong ss[NSONGS];
    saved_songs(ss);
    state_put(o, ss, sizeof ss);
}

void w16_music_state_load(StateIn *in)
{
    SavedSong want[NSONGS], now[NSONGS];
    state_get(in, want, sizeof want);
    if (in->bad || in->dry)
        return;
    saved_songs(now);
    if (!memcmp(want, now, sizeof want))
        return;
    /* closed quietly: no notification for the game, which didn't stop them */
    lock();
    for (int i = 0; i < NSONGS; i++) {
        songs[i].notify = NULL;
        if (songs[i].open)
            song_close(&songs[i]);
    }
    synth_all_off();
    unlock();
    for (int i = 0; i < NSONGS; i++) {
        if (!want[i].open)
            continue;
        want[i].alias[sizeof want[i].alias - 1] = 0;
        want[i].file[sizeof want[i].file - 1] = 0;
        char cmd[160];
        snprintf(cmd, sizeof cmd, "open %s type sequencer alias %s", want[i].file, want[i].alias);
        mciSendString(cmd, NULL, 0, NULL);
        if (want[i].playing) {
            snprintf(cmd, sizeof cmd, "play %s from 0%s", want[i].alias, want[i].notify ? " notify" : "");
            mciSendString(cmd, NULL, 0, want[i].notify ? (HWND)w16_main_window() : NULL);
        }
    }
}
