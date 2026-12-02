#ifndef ICX360_AUDIO_H
#define ICX360_AUDIO_H

#include <stddef.h>
#include <stdint.h>

#define ICX360_AUDIO_RATE 48000u
#define ICX360_AUDIO_CHANNELS 6u
#define ICX360_AUDIO_FRAME_SAMPLES 256u
#define ICX360_AUDIO_FRAME_FLOATS (ICX360_AUDIO_CHANNELS * ICX360_AUDIO_FRAME_SAMPLES)
/* XSDK frame layout is planar: 256 samples for channel 0, then channel 1, etc. */
#define ICX360_AUDIO_MAX_VOICES 8u

/* Caller-owned stereo PCM ring. One frame is reserved to distinguish full
   from empty. Producer and consumer calls must currently be serialized. */
typedef struct {
    float *storage;
    size_t capacity_frames;
    size_t read_index;
    size_t write_index;
    uint64_t underrun_frames;
    uint8_t eof;
} ICX360_PcmRing;

int icx360_pcm_ring_init(ICX360_PcmRing *ring, float *stereo_storage,
                         size_t capacity_frames);
void icx360_pcm_ring_clear(ICX360_PcmRing *ring);
size_t icx360_pcm_ring_available(const ICX360_PcmRing *ring);
size_t icx360_pcm_ring_free(const ICX360_PcmRing *ring);
size_t icx360_pcm_ring_write(ICX360_PcmRing *ring,
                             const float *stereo_samples, size_t frames);
size_t icx360_pcm_ring_read(ICX360_PcmRing *ring,
                            float *stereo_out, size_t frames);
void icx360_pcm_ring_mark_eof(ICX360_PcmRing *ring);
int icx360_pcm_ring_drained(const ICX360_PcmRing *ring);

typedef struct {
    const float *stereo_samples;
    size_t frame_count;
    size_t cursor_whole;
    double cursor_fraction;
    uint32_t sample_rate;
    float volume;
    uint8_t loop;
    uint8_t playing;
    uint8_t paused;
    ICX360_PcmRing *stream_ring;
    uint8_t streaming;
} ICX360_AudioVoice;

typedef struct {
    ICX360_AudioVoice voices[ICX360_AUDIO_MAX_VOICES];
    uint64_t mixed_frames;
    uint32_t active_voices;
} ICX360_AudioMixer;

void icx360_audio_mixer_init(ICX360_AudioMixer *mixer);
int icx360_audio_voice_set(
    ICX360_AudioMixer *mixer, uint32_t slot,
    const float *stereo_samples, size_t frame_count,
    uint32_t sample_rate, float volume, int loop
);
int icx360_audio_stream_voice_set(
    ICX360_AudioMixer *mixer, uint32_t slot, ICX360_PcmRing *ring,
    uint32_t sample_rate, float volume
);
void icx360_audio_voice_play(ICX360_AudioMixer *mixer, uint32_t slot, int restart);
void icx360_audio_voice_pause(ICX360_AudioMixer *mixer, uint32_t slot, int paused);
void icx360_audio_voice_stop(ICX360_AudioMixer *mixer, uint32_t slot);
void icx360_audio_mix_frame(ICX360_AudioMixer *mixer, float output[ICX360_AUDIO_FRAME_FLOATS]);
uint64_t icx360_audio_time_ms(const ICX360_AudioMixer *mixer);

#endif
