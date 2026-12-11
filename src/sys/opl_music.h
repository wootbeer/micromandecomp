/* opl_music.h: MIDI music on an emulated OPL3 chip (opl_music.cpp) */
#ifndef OPL_MUSIC_H
#define OPL_MUSIC_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct OplMusic OplMusic;

OplMusic *opl_new(unsigned rate);   /* with the built-in instruments; NULL if they fail to load */
void opl_free(OplMusic *m);
int opl_load(OplMusic *m, const unsigned char *data, size_t size);    /* a MIDI file; 0 if bad */
void opl_rewind(OplMusic *m);       /* back to the start, all notes off */
void opl_render(OplMusic *m, short *out, unsigned frames);           /* stereo, interleaved */
int opl_at_end(const OplMusic *m);
void opl_set_gain(OplMusic *m, double gain);

#ifdef __cplusplus
}
#endif

#endif
