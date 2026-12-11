/* sound.h: the port's sound settings */
#ifndef SOUND_H
#define SOUND_H

typedef struct {
    int master, effects, music;     /* 0 to 100 */
    char soundfont[512];            /* a .sf2 file, or "" to look next to the game */
} SoundSettings;

void sound_configure(const SoundSettings *s);
const char *sound_music_name(void);    /* what plays the music, for the settings panel */

#endif
