#include "icx360_ogg.h"

#include "../third_party/stb_vorbis.c"

#include <stdlib.h>
#include <string.h>

int icx360_ogg_stream_open(ICX360_OggStream *stream, const char *path)
{
    int error = 0;
    stb_vorbis *decoder;
    stb_vorbis_info info;

    if (stream == NULL || path == NULL) return 0;
    memset(stream, 0, sizeof(*stream));
    decoder = stb_vorbis_open_filename(path, &error, NULL);
    if (decoder == NULL) return 0;

    info = stb_vorbis_get_info(decoder);
    if (info.channels < 1 || info.channels > 8 ||
        info.sample_rate < 8000 || info.sample_rate > 192000) {
        stb_vorbis_close(decoder);
        return 0;
    }

    stream->decoder = decoder;
    stream->sample_rate = info.sample_rate;
    stream->channels = info.channels;
    return 1;
}

size_t icx360_ogg_stream_read(
    ICX360_OggStream *stream, float *stereo_out, size_t max_frames
)
{
    float decoded[ICX360_OGG_STREAM_MAX_FRAMES * 8u];
    stb_vorbis *decoder;
    size_t frames;
    int count;

    if (stream == NULL || stream->decoder == NULL || stereo_out == NULL ||
        max_frames == 0 || max_frames > ICX360_OGG_STREAM_MAX_FRAMES ||
        stream->eof)
        return 0;

    decoder = (stb_vorbis *)stream->decoder;
    count = stb_vorbis_get_samples_float_interleaved(
        decoder, stream->channels, decoded,
        (int)(max_frames * (size_t)stream->channels)
    );
    if (count <= 0) {
        stream->eof = 1;
        return 0;
    }

    frames = (size_t)count;
    for (size_t i = 0; i < frames; ++i) {
        float left, right;
        if (stream->channels == 1) {
            left = right = decoded[i];
        } else {
            left = decoded[i * (size_t)stream->channels];
            right = decoded[i * (size_t)stream->channels + 1u];
            for (int ch = 2; ch < stream->channels; ++ch) {
                float value = decoded[i * (size_t)stream->channels + (size_t)ch];
                if ((ch & 1) == 0) left += value * 0.35355339f;
                else right += value * 0.35355339f;
            }
        }
        if (left > 1.0f) left = 1.0f;
        if (left < -1.0f) left = -1.0f;
        if (right > 1.0f) right = 1.0f;
        if (right < -1.0f) right = -1.0f;
        stereo_out[i * 2u] = left;
        stereo_out[i * 2u + 1u] = right;
    }
    return frames;
}

void icx360_ogg_stream_rewind(ICX360_OggStream *stream)
{
    if (stream == NULL || stream->decoder == NULL) return;
    if (stb_vorbis_seek_start((stb_vorbis *)stream->decoder))
        stream->eof = 0;
}

void icx360_ogg_stream_close(ICX360_OggStream *stream)
{
    if (stream == NULL) return;
    if (stream->decoder != NULL)
        stb_vorbis_close((stb_vorbis *)stream->decoder);
    memset(stream, 0, sizeof(*stream));
}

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
