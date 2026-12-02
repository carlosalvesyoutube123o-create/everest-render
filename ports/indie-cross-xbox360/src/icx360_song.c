#include "icx360_song.h"

#include "icx360_assets.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define ICX360_CHART_FILE_LIMIT (8u * 1024u * 1024u)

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

    if (song == NULL || chart_path == NULL || instrumental_path == NULL)
        return 0;
    memset(song, 0, sizeof(*song));
    song->notes = calloc(ICX360_RHYTHM_MAX_NOTES, sizeof(*song->notes));
    if (song->notes == NULL) goto cleanup;
    if (!read_chart(chart_library, chart_path, &json, &json_size)) goto cleanup;
    if (!icx360_chart_parse(json, json_size, song->notes,
        ICX360_RHYTHM_MAX_NOTES, &song->note_count, &song->chart_info))
        goto cleanup;
    free(json);
    json = NULL;

    if (!icx360_rhythm_init(&song->rhythm, song->notes, song->note_count))
        goto cleanup;
    if (!icx360_asset_resolve(resolved, sizeof(resolved),
        audio_library, instrumental_path) ||
        !icx360_ogg_load(resolved, &song->instrumental))
        goto cleanup;
    if (voices_path != NULL) {
        if (!icx360_asset_resolve(resolved, sizeof(resolved),
            audio_library, voices_path) ||
            !icx360_ogg_load(resolved, &song->vocals))
            goto cleanup;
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
    if (!icx360_ogg_play(mixer, 0, &song->instrumental, 1.0f, 0))
        return 0;
    if (song->vocals.samples != NULL &&
        !icx360_ogg_play(mixer, 1, &song->vocals, 1.0f, 0)) {
        icx360_audio_voice_stop(mixer, 0);
        return 0;
    }
    song->last_audio_time_ms = icx360_audio_time_ms(mixer);
    song->started = 1;
    song->paused = 0;
    return 1;
}

void icx360_song_update_input(
    ICX360_Song *song, ICX360_AudioMixer *mixer,
    const uint8_t lane_pressed[4], const uint8_t lane_held[4]
)
{
    uint64_t now, elapsed;
    if (song == NULL || mixer == NULL || !song->started || song->paused)
        return;
    now = icx360_audio_time_ms(mixer);
    elapsed = now - song->last_audio_time_ms;
    song->last_audio_time_ms = now;
    if (elapsed > UINT32_MAX) elapsed = UINT32_MAX;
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
    icx360_ogg_unload(&song->instrumental);
    icx360_ogg_unload(&song->vocals);
    free(song->notes);
    memset(song, 0, sizeof(*song));
}
