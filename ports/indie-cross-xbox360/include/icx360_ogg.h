#ifndef ICX360_OGG_H
#define ICX360_OGG_H

#include "icx360_audio.h"

typedef struct {
    float *samples;
    size_t frame_count;
    uint32_t sample_rate;
    int channels;
} ICX360_OggTrack;

/* Decodes an Ogg Vorbis file into interleaved stereo float PCM.
   Mono sources are duplicated; multichannel sources are downmixed to stereo. */
int icx360_ogg_load(const char *path, ICX360_OggTrack *track);
int icx360_ogg_play(ICX360_AudioMixer *mixer, uint32_t slot,
                    const ICX360_OggTrack *track, float volume, int loop);
void icx360_ogg_unload(ICX360_OggTrack *track);

#endif
