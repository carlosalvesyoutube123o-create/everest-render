#include "icx360_camera.h"

#include <math.h>
#include <stdlib.h>
#include <errno.h>
#include <string.h>

static int camera_parse_finite_float(const char *text, float *value)
{
    char *end;
    float parsed;
    if (text == NULL || value == NULL || text[0] == '\0') return 0;
    errno = 0;
    parsed = strtof(text, &end);
    if (end == text || *end != '\0' || errno == ERANGE || !isfinite(parsed))
        return 0;
    *value = parsed;
    return 1;
}

static int camera_parse_bump_rate(const char *text, int32_t *rate)
{
    char *end;
    long parsed;
    if (text == NULL || rate == NULL || text[0] == '\0') return 0;
    errno = 0;
    parsed = strtol(text, &end, 10);
    if (end == text || *end != '\0' || errno == ERANGE ||
        parsed < 1 || parsed > 1024) return 0;
    *rate = (int32_t)parsed;
    return 1;
}

void icx360_camera_init(ICX360_Camera *camera, float base_zoom)
{
    if (camera == NULL) return;
    memset(camera, 0, sizeof(*camera));
    camera->initial_zoom = isfinite(base_zoom) && base_zoom > 0.0f ? base_zoom : 1.0f;
    camera->base_zoom = camera->initial_zoom;
    camera->zoom = camera->base_zoom;
    camera->hud_zoom = 1.0f;
    camera->bump_amount = 0.015f;
    camera->bump_every_beats = 4;
    camera->last_beat = -1;
}

void icx360_camera_reset(ICX360_Camera *camera)
{
    float initial, amount;
    if (camera == NULL) return;
    initial = camera->initial_zoom;
    amount = camera->bump_amount;
    icx360_camera_init(camera, initial);
    camera->bump_amount = amount;
}

void icx360_camera_update(
    ICX360_Camera *camera, const ICX360_Timeline *timeline, int64_t song_time_ms)
{
    int64_t beat;
    double elapsed_s, decay;
    if (camera == NULL || timeline == NULL) return;
    if (song_time_ms < camera->last_time_ms) { /* song restarted or seeked back */
        camera->next_event =
            icx360_timeline_first_event_at_or_after(timeline, song_time_ms);
        camera->last_beat = -1;
        /* A retry/restart replays the chart from its stage defaults: do not
           carry Set Camera Zoom or Bump Rate state from the previous pass. */
        camera->base_zoom = camera->initial_zoom;
        camera->bump_every_beats = 4;
        camera->zoom = camera->initial_zoom;
        camera->hud_zoom = 1.0f;
    }
    elapsed_s = ((double)song_time_ms - (double)camera->last_time_ms) / 1000.0;
    if (elapsed_s < 0.0 || camera->last_time_ms == 0) elapsed_s = 0.0;
    camera->last_time_ms = song_time_ms > 0 ? song_time_ms : 0;

    /* Exponential decay toward the resting zoom (FNF lerps ~0.95 per frame). */
    decay = exp(-elapsed_s * 3.0);
    camera->zoom = camera->base_zoom + (camera->zoom - camera->base_zoom) * (float)decay;
    camera->hud_zoom = 1.0f + (camera->hud_zoom - 1.0f) * (float)decay;

    while (camera->next_event < timeline->event_count &&
           (int64_t)timeline->events[camera->next_event].time_ms <= song_time_ms) {
        const ICX360_ChartEvent *e = &timeline->events[camera->next_event++];
        if (strcmp(e->name, "Add Camera Zoom") == 0) {
            float game_delta = 0.015f, hud_delta = 0.03f;
            if (e->value1[0]) (void)camera_parse_finite_float(e->value1, &game_delta);
            if (e->value2[0]) (void)camera_parse_finite_float(e->value2, &hud_delta);
            camera->zoom += game_delta;
            camera->hud_zoom += hud_delta;
        } else if (strcmp(e->name, "Bump Rate") == 0) {
            int32_t rate;
            if (camera_parse_bump_rate(e->value1, &rate))
                camera->bump_every_beats = rate;
        } else if (strcmp(e->name, "Set Camera Zoom") == 0) {
            float z;
            if (camera_parse_finite_float(e->value1, &z) && z > 0.0f) {
                camera->base_zoom = z;
                camera->zoom = z;
            }
        }
    }

    if (camera->bump_every_beats > 0 && song_time_ms >= 0) {
        {
            const double beat_position = (double)icx360_timeline_beat_at(timeline, song_time_ms);
            if (!isfinite(beat_position) || beat_position < 0.0 ||
                beat_position > (double)INT64_MAX) return;
            beat = (int64_t)floor(beat_position);
        }
        if (beat != camera->last_beat) {
            if (camera->last_beat >= 0 && beat > 0 &&
                beat % camera->bump_every_beats == 0) {
                camera->zoom += camera->bump_amount;
                camera->hud_zoom += camera->bump_amount * 2.0f;
            }
            camera->last_beat = beat;
        }
    }
}
