// opl_music.cpp: MIDI music on an emulated OPL3 (Yamaha YMF262), the FM chip of the Sound Blaster
// 16 and the cards most players heard MicroMan's music on. The chip is ymfm (BSD), the MIDI player
// ymfmidi (BSD), the instruments DMXOPL (MIT), built into the program. A C interface for
// w16_sound.c.
#include "opl_music.h"

#include "vendor/dmxopl_bank.h"
#include "vendor/ymfmidi/player.h"

struct OplMusic {
    OPLPlayer player;
    bool song = false;
};

extern "C" {

OplMusic *opl_new(unsigned rate)
{
    OplMusic *m = new OplMusic();
    m->player.setSampleRate(rate);
    m->player.setLoop(false);
    m->player.setStereo(true);
    if (!m->player.loadPatches(dmxopl_bank, sizeof dmxopl_bank)) {
        delete m;
        return nullptr;
    }
    return m;
}

void opl_free(OplMusic *m) { delete m; }

int opl_load(OplMusic *m, const unsigned char *data, size_t size)
{
    m->song = m->player.loadSequence(data, size);
    m->player.reset();
    return m->song;
}

void opl_rewind(OplMusic *m) { m->player.reset(); }

void opl_render(OplMusic *m, short *out, unsigned frames)
{
    m->player.generate(reinterpret_cast<int16_t *>(out), frames);
}

int opl_at_end(const OplMusic *m) { return !m->song || m->player.atEnd(); }

void opl_set_gain(OplMusic *m, double gain) { m->player.setGain(gain); }

}
