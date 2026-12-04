#ifndef ICX360_TIMELINE_H
#define ICX360_TIMELINE_H

#include <stddef.h>
#include <stdint.h>

#define ICX360_TIMELINE_MAX_BPM_POINTS 128
#define ICX360_TIMELINE_MAX_EVENTS 768
#define ICX360_EVENT_NAME_MAX 32
#define ICX360_EVENT_VALUE_MAX 24

/* Tempo in force from time_ms onward. */
typedef struct {
    uint32_t time_ms;
    float bpm;
} ICX360_BpmPoint;

/* One Psych-style chart event: [time, [[name, value1, value2], ...]]. */
typedef struct {
    uint32_t time_ms;
    char name[ICX360_EVENT_NAME_MAX];
    char value1[ICX360_EVENT_VALUE_MAX];
    char value2[ICX360_EVENT_VALUE_MAX];
} ICX360_ChartEvent;

typedef struct {
    float initial_bpm;
    size_t bpm_count;
    size_t event_count;
    ICX360_BpmPoint bpm[ICX360_TIMELINE_MAX_BPM_POINTS];
    ICX360_ChartEvent events[ICX360_TIMELINE_MAX_EVENTS]; /* sorted by time_ms */
} ICX360_Timeline;

/* Tempo (BPM) in force at time_ms. Always > 0 for an initialised timeline. */
float icx360_timeline_bpm_at(const ICX360_Timeline *tl, int64_t time_ms);
/* Fractional beat position at time_ms, integrating every tempo change. */
double icx360_timeline_beat_at(const ICX360_Timeline *tl, int64_t time_ms);
/* Scroll-speed multiplier produced by "Change Scroll Speed" events at time_ms
   (value1 = multiplier, value2 = tween seconds), applied to base_speed. */
float icx360_timeline_scroll_speed_at(
    const ICX360_Timeline *tl, float base_speed, int64_t time_ms);
/* Time in ms of a 16th-note step (4 steps per beat) across tempo changes. */
uint32_t icx360_timeline_time_at_step(const ICX360_Timeline *tl, int step);
/* Index of the first event with time_ms >= from_ms (event_count when none). */
size_t icx360_timeline_first_event_at_or_after(
    const ICX360_Timeline *tl, int64_t from_ms);

#endif
