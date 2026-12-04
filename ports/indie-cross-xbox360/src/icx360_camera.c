#include "icx360_camera.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

void icx360_camera_init(ICX360_Camera *camera, float base_zoom)
{
    if (camera == NULL) return;
    memset(camera, 0, sizeof(*camera));
    camera->base_zoom = base_zoom > 0.0f ? base_zoom : 1.0f;
    camera->zoom = camera->base_zoom;
    camera->hud_zoom = 1.0f;
    camera->bump_amount = 0.015f;
    camera->bump_every_beats = 4;
    camera->last_beat = -1;
}

void icx360_camera_reset(ICX360_Camera *camera)
{
    float base, amount;
    int32_t every;
    if (camera == NULL) return;
    base = camera->base_zoom; amount = camera->bump_amount;
    every = camera->bump_every_beats;
    icx360_camera_init(camera, base);
    camera->bump_amount = amount;
    camera->bump_every_beats = every;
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
    }
    elapsed_s = (double)(song_time_ms - camera->last_time_ms) / 1000.0;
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
            camera->zoom += e->value1[0] ? (float)atof(e->value1) : 0.015f;
            camera->hud_zoom += e->value2[0] ? (float)atof(e->value2) : 0.03f;
        } else if (strcmp(e->name, "Bump Rate") == 0) {
            const int rate = atoi(e->value1);
            if (rate > 0) camera->bump_every_beats = rate;
        } else if (strcmp(e->name, "Set Camera Zoom") == 0) {
            float z = (float)atof(e->value1);
            if (z > 0.0f) { camera->base_zoom = z; camera->zoom = z; }
        }
    }

    if (camera->bump_every_beats > 0 && song_time_ms >= 0) {
        beat = (int64_t)floor(icx360_timeline_beat_at(timeline, song_time_ms));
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
