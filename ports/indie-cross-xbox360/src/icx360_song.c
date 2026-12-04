#include "icx360_song.h"
#include "icx360_script.h"

#include "icx360_assets.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define ICX360_CHART_FILE_LIMIT (8u * 1024u * 1024u)

static int chart_uses_bonedoggle_encoding(const char *path)
{
    static const char name[] = "bonedoggle";
    if (path == NULL) return 0;
    for (; *path != '\0'; ++path) {
        size_t i = 0;
        while (name[i] != '\0' && path[i] != '\0' &&
               tolower((unsigned char)path[i]) == name[i])
            ++i;
        if (name[i] == '\0') return 1;
    }
    return 0;
}

static int read_chart(const char *library, const char *relative_path,
                      char **contents, size_t *length)
{
    FILE *file = icx360_asset_open(library, relative_path, "rb");
    long file_size;
    char *buffer;
    if (file == NULL) return 0;
    if (fseek(file, 0, SEEK_END) != 0) { fclose(file); return 0; }
    file_size = ftell(file);
    if (file_size <= 0 || (unsigned long)file_size > ICX360_CHART_FILE_LIMIT ||
        fseek(file, 0, SEEK_SET) != 0) { fclose(file); return 0; }
    buffer = malloc((size_t)file_size + 1);
    if (buffer == NULL) { fclose(file); return 0; }
    if (fread(buffer, 1, (size_t)file_size, file) != (size_t)file_size) {
        free(buffer); fclose(file); return 0;
    }
    fclose(file);
    buffer[file_size] = '\0';
    *contents = buffer;
    *length = (size_t)file_size;
    return 1;
}

int icx360_song_load(
    ICX360_Song *song,
    const char *chart_library, const char *chart_path,
    const char *audio_library, const char *instrumental_path,
    const char *voices_path
)
{
    char *json = NULL;
    size_t json_size = 0;
    char resolved[512];
    int ok = 0;
    uint8_t data_jump;

    if (song == NULL || chart_path == NULL || instrumental_path == NULL)
        return 0;
    data_jump = chart_uses_bonedoggle_encoding(chart_path) ? 12u : 8u;
    memset(song, 0, sizeof(*song));
    song->notes = calloc(ICX360_RHYTHM_MAX_NOTES, sizeof(*song->notes));
    if (song->notes == NULL) goto cleanup;
    if (!read_chart(chart_library, chart_path, &json, &json_size)) goto cleanup;
    if (!icx360_chart_parse(json, json_size, data_jump, song->notes,
        ICX360_RHYTHM_MAX_NOTES, &song->note_count, &song->chart_info))
        goto cleanup;
    if (!icx360_chart_parse_timeline(json, json_size, &song->timeline))
        goto cleanup;
    {
        /* Chart folder is the song id ("data/knockout/knockout-hard.json"). */
        char song_id[64] = {0};
        const char *end = strrchr(chart_path, '/');
        if (end != NULL && end != chart_path) {
            const char *start = end;
            size_t n;
            while (start > chart_path && start[-1] != '/') --start;
            n = (size_t)(end - start);
            if (n > 0 && n < sizeof(song_id)) memcpy(song_id, start, n);
        }
        (void)icx360_script_apply(&song->timeline, song_id);
    }
    free(json);
    json = NULL;

    if (!icx360_rhythm_init(&song->rhythm, song->notes, song->note_count))
        goto cleanup;
    /* The hall stage (Sans) uses the karma buffer before death. */
    song->rhythm.kr_enabled = strcmp(song->chart_info.stage, "hall") == 0;
    /* PlayState awards 1.75 card meter per sick on these three Cuphead songs. */
    song->rhythm.card_gain_enabled =
        strstr(chart_path, "technicolor-tussle") != NULL ||
        strstr(chart_path, "knockout") != NULL ||
        strstr(chart_path, "devils-gambit") != NULL;
    /* PlayState.create(): inNightmareSong = devils-gambit, bad-time, despair. */
    song->rhythm.nightmare_song = strstr(chart_path, "devils-gambit") != NULL ||
        strstr(chart_path, "bad-time") != NULL ||
        strstr(chart_path, "despair") != NULL;
    /* Initialise sustain cadence from the opening tempo. The active cadence
       is refreshed from the integrated chart timeline on every song update,
       so BPM changes also affect holds already in progress. */
    if (song->timeline.initial_bpm > 0.0f)
        icx360_rhythm_set_hold_tick(&song->rhythm,
            (uint32_t)(15000.0f / song->timeline.initial_bpm + 0.5f));
    if (!icx360_asset_resolve(resolved, sizeof(resolved),
        audio_library, instrumental_path) ||
        !icx360_ogg_stream_open(&song->instrumental_stream, resolved))
        goto cleanup;
    if (!icx360_pcm_ring_init(&song->instrumental_ring,
        song->instrumental_pcm, ICX360_SONG_STREAM_CAPACITY_FRAMES))
        goto cleanup;
    if (voices_path != NULL) {
        if (!icx360_asset_resolve(resolved, sizeof(resolved), audio_library, voices_path) ||
            !icx360_ogg_stream_open(&song->vocals_stream, resolved))
            goto cleanup;
        if (!icx360_pcm_ring_init(&song->vocals_ring,
            song->vocals_pcm, ICX360_SONG_STREAM_CAPACITY_FRAMES))
            goto cleanup;
        song->has_vocals = 1;
    }
    song->loaded = 1;
    ok = 1;

cleanup:
    free(json);
    if (!ok) icx360_song_unload(song, NULL);
    return ok;
}

int icx360_song_start(ICX360_Song *song, ICX360_AudioMixer *mixer)
{
    if (song == NULL || !song->loaded || mixer == NULL) return 0;
    icx360_rhythm_reset(&song->rhythm);
    icx360_ogg_stream_rewind(&song->instrumental_stream);
    if (song->has_vocals) icx360_ogg_stream_rewind(&song->vocals_stream);
    icx360_pcm_ring_clear(&song->instrumental_ring);
    if (song->has_vocals) icx360_pcm_ring_clear(&song->vocals_ring);
    song->instrumental_eof = 0;
    song->vocals_eof = 0;
    icx360_song_pump_audio(song);
    if (!icx360_audio_stream_voice_set(mixer, 0, &song->instrumental_ring,
        song->instrumental_stream.sample_rate, 1.0f))
        return 0;
    if (song->has_vocals &&
        !icx360_audio_stream_voice_set(mixer, 1, &song->vocals_ring,
            song->vocals_stream.sample_rate, 1.0f)) {
        icx360_audio_voice_stop(mixer, 0);
        return 0;
    }
    icx360_audio_voice_play(mixer, 0, 1);
    if (song->has_vocals) icx360_audio_voice_play(mixer, 1, 1);
    song->last_audio_time_ms = icx360_audio_time_ms(mixer);
    song->started = 1;
    song->paused = 0;
    return 1;
}

void icx360_song_pump_audio(ICX360_Song *song)
{
    float decoded[ICX360_OGG_STREAM_MAX_FRAMES * 2u];
    if (song == NULL || !song->loaded) return;

    while (!song->instrumental_eof &&
           icx360_pcm_ring_free(&song->instrumental_ring) >= ICX360_OGG_STREAM_MAX_FRAMES) {
        size_t frames = icx360_ogg_stream_read(&song->instrumental_stream,
            decoded, ICX360_OGG_STREAM_MAX_FRAMES);
        if (frames == 0) {
            song->instrumental_eof = 1;
            icx360_pcm_ring_mark_eof(&song->instrumental_ring);
            break;
        }
        if (icx360_pcm_ring_write(&song->instrumental_ring, decoded, frames) != frames)
            break;
    }

    if (song->has_vocals) {
        while (!song->vocals_eof &&
               icx360_pcm_ring_free(&song->vocals_ring) >= ICX360_OGG_STREAM_MAX_FRAMES) {
            size_t frames = icx360_ogg_stream_read(&song->vocals_stream,
                decoded, ICX360_OGG_STREAM_MAX_FRAMES);
            if (frames == 0) {
                song->vocals_eof = 1;
                icx360_pcm_ring_mark_eof(&song->vocals_ring);
                break;
            }
            if (icx360_pcm_ring_write(&song->vocals_ring, decoded, frames) != frames)
                break;
        }
    }
}

void icx360_song_update_input(
    ICX360_Song *song, ICX360_AudioMixer *mixer,
    const uint8_t lane_pressed[4], const uint8_t lane_held[4]
)
{
    uint64_t now, elapsed;
    if (song == NULL || mixer == NULL || !song->started || song->paused)
        return;
    icx360_song_pump_audio(song);
    now = icx360_audio_time_ms(mixer);
    elapsed = now - song->last_audio_time_ms;
    song->last_audio_time_ms = now;
    if (elapsed > UINT32_MAX) elapsed = UINT32_MAX;
    {
        int64_t update_time = song->rhythm.song_time_ms +
            (int64_t)elapsed;
        float bpm = icx360_timeline_bpm_at(&song->timeline, update_time);
        if (bpm > 0.0f)
            icx360_rhythm_set_hold_tick(&song->rhythm,
                (uint32_t)(15000.0f / bpm + 0.5f));
    }
    icx360_rhythm_update_input(&song->rhythm, (uint32_t)elapsed,
                               lane_pressed, lane_held);
}

void icx360_song_update(
    ICX360_Song *song, ICX360_AudioMixer *mixer,
    const uint8_t lane_pressed[4]
)
{
    icx360_song_update_input(song, mixer, lane_pressed, lane_pressed);
}

void icx360_song_pause(ICX360_Song *song, ICX360_AudioMixer *mixer, int paused)
{
    if (song == NULL || mixer == NULL || !song->started) return;
    song->paused = paused != 0;
    icx360_rhythm_pause(&song->rhythm, song->paused);
    icx360_audio_voice_pause(mixer, 0, song->paused);
    icx360_audio_voice_pause(mixer, 1, song->paused);
    song->last_audio_time_ms = icx360_audio_time_ms(mixer);
}

void icx360_song_unload(ICX360_Song *song, ICX360_AudioMixer *mixer)
{
    if (song == NULL) return;
    if (mixer != NULL) {
        icx360_audio_voice_stop(mixer, 0);
        icx360_audio_voice_stop(mixer, 1);
    }
    icx360_ogg_stream_close(&song->instrumental_stream);
    icx360_ogg_stream_close(&song->vocals_stream);
    free(song->notes);
    memset(song, 0, sizeof(*song));
}
