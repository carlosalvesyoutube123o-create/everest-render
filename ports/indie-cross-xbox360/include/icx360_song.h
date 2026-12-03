#ifndef ICX360_SONG_H
#define ICX360_SONG_H

#include "icx360_audio.h"
#include "icx360_chart.h"
#include "icx360_ogg.h"

#define ICX360_SONG_STREAM_CAPACITY_FRAMES 8192u

typedef struct {
    ICX360_Note *notes;
    size_t note_count;
    ICX360_ChartInfo chart_info;
    ICX360_Timeline timeline;
    size_t next_event; /* first chart event not yet dispatched */
    ICX360_Rhythm rhythm;
    ICX360_OggStream instrumental_stream;
    ICX360_OggStream vocals_stream;
    ICX360_PcmRing instrumental_ring;
    ICX360_PcmRing vocals_ring;
    float instrumental_pcm[ICX360_SONG_STREAM_CAPACITY_FRAMES * 2u];
    float vocals_pcm[ICX360_SONG_STREAM_CAPACITY_FRAMES * 2u];
    uint8_t has_vocals;
    uint8_t instrumental_eof;
    uint8_t vocals_eof;
    uint64_t last_audio_time_ms;
    uint8_t loaded;
    uint8_t started;
    uint8_t paused;
} ICX360_Song;

int icx360_song_load(
    ICX360_Song *song,
    const char *chart_library, const char *chart_path,
    const char *audio_library, const char *instrumental_path,
    const char *voices_path
);
int icx360_song_start(ICX360_Song *song, ICX360_AudioMixer *mixer);
/* Decode bounded OGG chunks into PCM rings. Call on the game thread. */
void icx360_song_pump_audio(ICX360_Song *song);
void icx360_song_update_input(
    ICX360_Song *song, ICX360_AudioMixer *mixer,
    const uint8_t lane_pressed[4], const uint8_t lane_held[4]
);
/* Compatibility helper for callers without hold-state input. */
void icx360_song_update(
    ICX360_Song *song, ICX360_AudioMixer *mixer,
    const uint8_t lane_pressed[4]
);
void icx360_song_pause(ICX360_Song *song, ICX360_AudioMixer *mixer, int paused);
void icx360_song_unload(ICX360_Song *song, ICX360_AudioMixer *mixer);

#endif
