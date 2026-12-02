#include "icx360_audio.h"

#include <math.h>
#include <string.h>

void icx360_audio_mixer_init(ICX360_AudioMixer *mixer)
{
    if (mixer != NULL) memset(mixer, 0, sizeof(*mixer));
}

int icx360_audio_voice_set(
    ICX360_AudioMixer *mixer, uint32_t slot,
    const float *samples, size_t frame_count,
    uint32_t sample_rate, float volume, int loop
)
{
    if (mixer == NULL || slot >= ICX360_AUDIO_MAX_VOICES ||
        samples == NULL || frame_count == 0 ||
        sample_rate < 8000 || sample_rate > 192000 ||
        !isfinite(volume) || volume < 0.0f || volume > 4.0f)
        return 0;
    mixer->voices[slot] = (ICX360_AudioVoice){
        .stereo_samples = samples,
        .frame_count = frame_count,
        .sample_rate = sample_rate,
        .volume = volume,
        .loop = loop != 0
    };
    return 1;
}

void icx360_audio_voice_play(ICX360_AudioMixer *mixer, uint32_t slot, int restart)
{
    ICX360_AudioVoice *voice;
    if (mixer == NULL || slot >= ICX360_AUDIO_MAX_VOICES) return;
    voice = &mixer->voices[slot];
    if (voice->stereo_samples == NULL) return;
    if (restart) {
        voice->cursor_whole = 0;
        voice->cursor_fraction = 0.0;
    }
    voice->playing = 1;
    voice->paused = 0;
}

void icx360_audio_voice_pause(ICX360_AudioMixer *mixer, uint32_t slot, int paused)
{
    if (mixer != NULL && slot < ICX360_AUDIO_MAX_VOICES)
        mixer->voices[slot].paused = paused != 0;
}

void icx360_audio_voice_stop(ICX360_AudioMixer *mixer, uint32_t slot)
{
    if (mixer == NULL || slot >= ICX360_AUDIO_MAX_VOICES) return;
    mixer->voices[slot].playing = 0;
    mixer->voices[slot].paused = 0;
    mixer->voices[slot].cursor_whole = 0;
    mixer->voices[slot].cursor_fraction = 0.0;
}

static float sample_at(const ICX360_AudioVoice *voice, size_t frame, unsigned channel)
{
    size_t next = frame + 1;
    float a, b;
    if (next >= voice->frame_count)
        next = voice->loop ? 0 : frame;
    a = voice->stereo_samples[frame * 2 + channel];
    b = voice->stereo_samples[next * 2 + channel];
    return a + (b - a) * (float)voice->cursor_fraction;
}

void icx360_audio_mix_frame(ICX360_AudioMixer *mixer, float output[ICX360_AUDIO_FRAME_FLOATS])
{
    if (output == NULL) return;
    memset(output, 0, sizeof(float) * ICX360_AUDIO_FRAME_FLOATS);
    if (mixer == NULL) return;

    for (uint32_t voice_index = 0; voice_index < ICX360_AUDIO_MAX_VOICES; ++voice_index) {
        ICX360_AudioVoice *voice = &mixer->voices[voice_index];
        if (!voice->playing || voice->paused || voice->stereo_samples == NULL)
            continue;

        for (uint32_t frame = 0; frame < ICX360_AUDIO_FRAME_SAMPLES; ++frame) {
            size_t out = (size_t)frame;
            float left, right;
            if (voice->cursor_whole >= voice->frame_count) {
                if (voice->loop) {
                    voice->cursor_whole = 0;
                    voice->cursor_fraction = 0.0;
                } else {
                    voice->playing = 0;
                    break;
                }
            }
            left = sample_at(voice, voice->cursor_whole, 0) * voice->volume;
            right = sample_at(voice, voice->cursor_whole, 1) * voice->volume;
            output[out + 0u * ICX360_AUDIO_FRAME_SAMPLES] += left;
            output[out + 1u * ICX360_AUDIO_FRAME_SAMPLES] += right;
            output[out + 2u * ICX360_AUDIO_FRAME_SAMPLES] += (left + right) * 0.35355339f;
            output[out + 3u * ICX360_AUDIO_FRAME_SAMPLES] += 0.0f;
            output[out + 4u * ICX360_AUDIO_FRAME_SAMPLES] += left * 0.5f;
            output[out + 5u * ICX360_AUDIO_FRAME_SAMPLES] += right * 0.5f;

            voice->cursor_fraction += (double)voice->sample_rate / ICX360_AUDIO_RATE;
            voice->cursor_whole += (size_t)voice->cursor_fraction;
            voice->cursor_fraction -= (double)(size_t)voice->cursor_fraction;
        }
    }

    for (size_t i = 0; i < ICX360_AUDIO_FRAME_FLOATS; ++i) {
        if (output[i] > 1.0f) output[i] = 1.0f;
        else if (output[i] < -1.0f) output[i] = -1.0f;
    }
    mixer->mixed_frames += ICX360_AUDIO_FRAME_SAMPLES;
}

uint64_t icx360_audio_time_ms(const ICX360_AudioMixer *mixer)
{
    if (mixer == NULL) return 0;
    return (mixer->mixed_frames * 1000u) / ICX360_AUDIO_RATE;
}
