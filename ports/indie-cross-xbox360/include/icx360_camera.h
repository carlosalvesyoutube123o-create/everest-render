#ifndef ICX360_CAMERA_H
#define ICX360_CAMERA_H

#include "icx360_timeline.h"

#include <stdint.h>

/* Gameplay camera: base zoom plus a beat "bump" that decays back to base.
   Driven only by the song clock so it is deterministic and host-testable. */
typedef struct {
    float initial_zoom;   /* stage default restored when playback rewinds */
    float base_zoom;      /* current resting zoom, may change via chart events */
    float zoom;           /* current zoom applied by the renderer */
    float bump_amount;    /* extra zoom added on each bump beat */
    float hud_zoom;       /* HUD zoom, bumped together with the camera */
    int32_t bump_every_beats; /* 0 disables beat bumps; FNF default is 4 */
    int64_t last_beat;
    int64_t last_time_ms;
    size_t next_event;    /* first timeline event not yet dispatched */
} ICX360_Camera;

void icx360_camera_init(ICX360_Camera *camera, float base_zoom);
void icx360_camera_reset(ICX360_Camera *camera);
/* Advance to song_time_ms: fires due chart events ("Add Camera Zoom",
   "Set Camera Zoom", "Bump Rate") and beat bumps, then decays toward base. */
void icx360_camera_update(
    ICX360_Camera *camera, const ICX360_Timeline *timeline, int64_t song_time_ms);

#endif
