#include "icx360_audio.h"

#include <math.h>
#include <string.h>


int icx360_pcm_ring_init(ICX360_PcmRing *ring, float *storage, size_t capacity_frames)
{
    if (ring == NULL || storage == NULL || capacity_frames < 2) return 0;
    memset(ring, 0, sizeof(*ring));
    ring->storage = storage;
    ring->capacity_frames = capacity_frames;
    return 1;
}

void icx360_pcm_ring_clear(ICX360_PcmRing *ring)
{
    if (ring == NULL || ring->storage == NULL || ring->capacity_frames < 2) return;
    ring->read_index = 0;
    ring->write_index = 0;
    ring->underrun_frames = 0;
    ring->eof = 0;
}

size_t icx360_pcm_ring_available(const ICX360_PcmRing *ring)
{
    if (ring == NULL || ring->storage == NULL || ring->capacity_frames < 2) return 0;
    if (ring->write_index >= ring->read_index)
        return ring->write_index - ring->read_index;
    return ring->capacity_frames - ring->read_index + ring->write_index;
}

size_t icx360_pcm_ring_free(const ICX360_PcmRing *ring)
{
    if (ring == NULL || ring->capacity_frames < 2) return 0;
    return ring->capacity_frames - 1u - icx360_pcm_ring_available(ring);
}

size_t icx360_pcm_ring_write(ICX360_PcmRing *ring, const float *samples, size_t frames)
{
    size_t written = 0;
    if (ring == NULL || ring->storage == NULL || samples == NULL || ring->eof) return 0;
    while (written < frames && icx360_pcm_ring_free(ring) != 0) {
        size_t index = ring->write_index;
        ring->storage[index * 2u] = samples[written * 2u];
        ring->storage[index * 2u + 1u] = samples[written * 2u + 1u];
        ring->write_index = (index + 1u) % ring->capacity_frames;
        ++written;
    }
    return written;
}

size_t icx360_pcm_ring_read(ICX360_PcmRing *ring, float *out, size_t frames)
{
    size_t read = 0;
    if (ring == NULL || ring->storage == NULL || out == NULL) return 0;
    while (read < frames && icx360_pcm_ring_available(ring) != 0) {
        size_t index = ring->read_index;
        out[read * 2u] = ring->storage[index * 2u];
        out[read * 2u + 1u] = ring->storage[index * 2u + 1u];
        ring->read_index = (index + 1u) % ring->capacity_frames;
        ++read;
    }
    if (read < frames && !ring->eof) ring->underrun_frames += frames - read;
    return read;
}

void icx360_pcm_ring_mark_eof(ICX360_PcmRing *ring)
{
    if (ring != NULL) ring->eof = 1;
}

int icx360_pcm_ring_drained(const ICX360_PcmRing *ring)
{
    return ring != NULL && ring->eof && icx360_pcm_ring_available(ring) == 0;
}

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


int icx360_audio_stream_voice_set(
    ICX360_AudioMixer *mixer, uint32_t slot, ICX360_PcmRing *ring,
    uint32_t sample_rate, float volume
)
{
    if (mixer == NULL || slot >= ICX360_AUDIO_MAX_VOICES ||
        ring == NULL || ring->storage == NULL || ring->capacity_frames < 2 ||
        sample_rate < 8000 || sample_rate > 192000 ||
        !isfinite(volume) || volume < 0.0f || volume > 4.0f)
        return 0;
    memset(&mixer->voices[slot], 0, sizeof(mixer->voices[slot]));
    mixer->voices[slot].stream_ring = ring;
    mixer->voices[slot].streaming = 1;
    mixer->voices[slot].sample_rate = sample_rate;
    mixer->voices[slot].volume = volume;
    return 1;
}

void icx360_audio_voice_play(ICX360_AudioMixer *mixer, uint32_t slot, int restart)
{
    ICX360_AudioVoice *voice;
    if (mixer == NULL || slot >= ICX360_AUDIO_MAX_VOICES) return;
    voice = &mixer->voices[slot];
    if (voice->stereo_samples == NULL && !voice->streaming) return;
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
        if (!voice->playing || voice->paused || (voice->stereo_samples == NULL && !voice->streaming))
            continue;

        for (uint32_t frame = 0; frame < ICX360_AUDIO_FRAME_SAMPLES; ++frame) {
            size_t out = (size_t)frame;
            float left, right;
            if (voice->streaming) {
                ICX360_PcmRing *ring = voice->stream_ring;
                size_t available = icx360_pcm_ring_available(ring);
                if (available == 0) {
                    if (icx360_pcm_ring_drained(ring)) voice->playing = 0;
                    else ring->underrun_frames++;
                    break;
                }
                {
                    size_t first = ring->read_index;
                    size_t second = (first + 1u) % ring->capacity_frames;
                    float l0 = ring->storage[first * 2u];
                    float r0 = ring->storage[first * 2u + 1u];
                    float l1 = available > 1 ? ring->storage[second * 2u] : l0;
                    float r1 = available > 1 ? ring->storage[second * 2u + 1u] : r0;
                    left = (l0 + (l1 - l0) * (float)voice->cursor_fraction) * voice->volume;
                    right = (r0 + (r1 - r0) * (float)voice->cursor_fraction) * voice->volume;
                }
            } else {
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
            }
            output[out + 0u * ICX360_AUDIO_FRAME_SAMPLES] += left;
            output[out + 1u * ICX360_AUDIO_FRAME_SAMPLES] += right;
            output[out + 2u * ICX360_AUDIO_FRAME_SAMPLES] += (left + right) * 0.35355339f;
            output[out + 3u * ICX360_AUDIO_FRAME_SAMPLES] += 0.0f;
            output[out + 4u * ICX360_AUDIO_FRAME_SAMPLES] += left * 0.5f;
            output[out + 5u * ICX360_AUDIO_FRAME_SAMPLES] += right * 0.5f;

            voice->cursor_fraction += (double)voice->sample_rate / ICX360_AUDIO_RATE;
            voice->cursor_whole += (size_t)voice->cursor_fraction;
            voice->cursor_fraction -= (double)(size_t)voice->cursor_fraction;
            if (voice->streaming && voice->cursor_whole != 0) {
                size_t available = icx360_pcm_ring_available(voice->stream_ring);
                size_t discard = voice->cursor_whole < available ? voice->cursor_whole : available;
                voice->stream_ring->read_index =
                    (voice->stream_ring->read_index + discard) % voice->stream_ring->capacity_frames;
                voice->cursor_whole -= discard;
                if (discard == 0 && voice->cursor_whole != 0)
                    voice->stream_ring->underrun_frames++;
            }
        }
    }

    for (size_t i = 0; i < ICX360_AUDIO_FRAME_FLOATS; ++i) {
        /* A malformed decoder/sample must never leak NaN/Inf to the XAudio
           callback: comparisons do not clamp NaN, so silence it explicitly. */
        if (!isfinite(output[i])) output[i] = 0.0f;
        else if (output[i] > 1.0f) output[i] = 1.0f;
        else if (output[i] < -1.0f) output[i] = -1.0f;
    }
    mixer->mixed_frames += ICX360_AUDIO_FRAME_SAMPLES;
}

uint64_t icx360_audio_time_ms(const ICX360_AudioMixer *mixer)
{
    if (mixer == NULL) return 0;
    return (mixer->mixed_frames * 1000u) / ICX360_AUDIO_RATE;
}
