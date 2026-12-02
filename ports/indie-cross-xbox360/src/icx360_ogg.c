#include "icx360_ogg.h"

#include "../third_party/stb_vorbis.c"

#include <stdlib.h>
#include <string.h>

int icx360_ogg_load(const char *path, ICX360_OggTrack *track)
{
    int channels = 0, sample_rate = 0;
    short *decoded = NULL;
    int samples_per_channel;
    float *stereo;

    if (path == NULL || track == NULL) return 0;
    memset(track, 0, sizeof(*track));
    samples_per_channel = stb_vorbis_decode_filename(path, &channels, &sample_rate, &decoded);
    if (samples_per_channel <= 0 || decoded == NULL || channels <= 0 ||
        channels > 8 || sample_rate < 8000 || sample_rate > 192000) {
        free(decoded);
        return 0;
    }

    stereo = malloc((size_t)samples_per_channel * 2u * sizeof(float));
    if (stereo == NULL) { free(decoded); return 0; }

    for (int i = 0; i < samples_per_channel; ++i) {
        float left, right;
        if (channels == 1) {
            left = right = decoded[i] / 32768.0f;
        } else {
            left = decoded[(size_t)i * channels] / 32768.0f;
            right = decoded[(size_t)i * channels + 1] / 32768.0f;
            for (int ch = 2; ch < channels; ++ch) {
                float value = decoded[(size_t)i * channels + ch] / 32768.0f;
                if ((ch & 1) == 0) left += value * 0.35355339f;
                else right += value * 0.35355339f;
            }
            if (left > 1.0f) left = 1.0f;
            if (left < -1.0f) left = -1.0f;
            if (right > 1.0f) right = 1.0f;
            if (right < -1.0f) right = -1.0f;
        }
        stereo[(size_t)i * 2] = left;
        stereo[(size_t)i * 2 + 1] = right;
    }

    free(decoded);
    track->samples = stereo;
    track->frame_count = (size_t)samples_per_channel;
    track->sample_rate = (uint32_t)sample_rate;
    track->channels = channels;
    return 1;
}

int icx360_ogg_play(
    ICX360_AudioMixer *mixer, uint32_t slot,
    const ICX360_OggTrack *track, float volume, int loop
)
{
    if (track == NULL || track->samples == NULL) return 0;
    if (!icx360_audio_voice_set(mixer, slot, track->samples,
        track->frame_count, track->sample_rate, volume, loop))
        return 0;
    icx360_audio_voice_play(mixer, slot, 1);
    return 1;
}

void icx360_ogg_unload(ICX360_OggTrack *track)
{
    if (track == NULL) return;
    free(track->samples);
    memset(track, 0, sizeof(*track));
}
