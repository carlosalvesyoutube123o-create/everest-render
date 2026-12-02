#ifndef ICX360_OGG_H
#define ICX360_OGG_H

#include "icx360_audio.h"

#define ICX360_OGG_STREAM_MAX_FRAMES 1024u

typedef struct {
    float *samples;
    size_t frame_count;
    uint32_t sample_rate;
    int channels;
} ICX360_OggTrack;

/* Incremental decoder. Each read writes interleaved stereo float PCM into
   caller-owned memory and decodes at most ICX360_OGG_STREAM_MAX_FRAMES.
   Decoder memory is bounded independently of the complete song duration. */
typedef struct {
    void *decoder;
    uint32_t sample_rate;
    int channels;
    uint8_t eof;
} ICX360_OggStream;

int icx360_ogg_stream_open(ICX360_OggStream *stream, const char *path);
size_t icx360_ogg_stream_read(
    ICX360_OggStream *stream, float *stereo_out, size_t max_frames
);
void icx360_ogg_stream_rewind(ICX360_OggStream *stream);
void icx360_ogg_stream_close(ICX360_OggStream *stream);

/* Legacy full-track decoder retained until song/mixer streaming integration. */
int icx360_ogg_load(const char *path, ICX360_OggTrack *track);
int icx360_ogg_play(ICX360_AudioMixer *mixer, uint32_t slot,
                    const ICX360_OggTrack *track, float volume, int loop);
void icx360_ogg_unload(ICX360_OggTrack *track);

#endif
