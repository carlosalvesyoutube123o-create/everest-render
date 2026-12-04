#include "icx360_timeline.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

static const ICX360_ChartEvent *speed_event(const ICX360_ChartEvent *e)
{
    return strcmp(e->name, "Change Scroll Speed") == 0 ? e : NULL;
}

static int parse_finite_number(const char *text, double *value)
{
    char *end;
    double parsed;
    if (text == NULL || text[0] == '\0') return 0;
    parsed = strtod(text, &end);
    if (end == text || *end != '\0' || !isfinite(parsed)) return 0;
    *value = parsed;
    return 1;
}

float icx360_timeline_bpm_at(const ICX360_Timeline *tl, int64_t time_ms)
{
    float bpm;
    if (tl == NULL) return 100.0f;
    bpm = tl->initial_bpm > 0.0f ? tl->initial_bpm : 100.0f;
    for (size_t i = 0; i < tl->bpm_count; ++i) {
        if ((int64_t)tl->bpm[i].time_ms > time_ms) break;
        if (tl->bpm[i].bpm > 0.0f) bpm = tl->bpm[i].bpm;
    }
    return bpm;
}

double icx360_timeline_beat_at(const ICX360_Timeline *tl, int64_t time_ms)
{
    double beats = 0.0, at = 0.0, bpm;
    if (tl == NULL || time_ms <= 0) return 0.0;
    bpm = tl->initial_bpm > 0.0f ? tl->initial_bpm : 100.0;
    for (size_t i = 0; i < tl->bpm_count; ++i) {
        double t = (double)tl->bpm[i].time_ms;
        if (t > (double)time_ms) break;
        if (t > at) { beats += (t - at) * bpm / 60000.0; at = t; }
        if (tl->bpm[i].bpm > 0.0f) bpm = tl->bpm[i].bpm;
    }
    return beats + ((double)time_ms - at) * bpm / 60000.0;
}

static double tween_value(double from, double target, double seconds,
                          double elapsed)
{
    if (seconds > 0.0 && elapsed < seconds)
        return from + (target - from) * (elapsed / seconds);
    return target;
}

float icx360_timeline_scroll_speed_at(
    const ICX360_Timeline *tl, float base_speed, int64_t time_ms)
{
    double from = base_speed, target = base_speed, seconds = 0.0;
    int64_t start_ms = 0;
    if (tl == NULL) return base_speed;
    for (size_t i = 0; i < tl->event_count; ++i) {
        const ICX360_ChartEvent *e = speed_event(&tl->events[i]);
        double next_target;
        if (e == NULL) continue;
        if ((int64_t)e->time_ms > time_ms) break;
        double multiplier, duration;
        if (!parse_finite_number(e->value1, &multiplier) ||
            multiplier <= 0.0)
            continue; /* ignore malformed or non-positive multipliers */
        next_target = (double)base_speed * multiplier;
        if (!isfinite(next_target) || next_target <= 0.0) continue;
        /* A new event starts from wherever the previous tween had reached. */
        from = tween_value(from, target, seconds,
            (double)((int64_t)e->time_ms - start_ms) / 1000.0);
        target = next_target;
        seconds = parse_finite_number(e->value2, &duration) && duration > 0.0
            ? duration : 0.0; /* invalid durations retain source snap behavior */
        start_ms = (int64_t)e->time_ms;
    }
    return (float)tween_value(from, target, seconds,
        (double)(time_ms - start_ms) / 1000.0);
}

size_t icx360_timeline_first_event_at_or_after(
    const ICX360_Timeline *tl, int64_t from_ms)
{
    size_t i = 0;
    if (tl == NULL) return 0;
    while (i < tl->event_count && (int64_t)tl->events[i].time_ms < from_ms) ++i;
    return i;
}

uint32_t icx360_timeline_time_at_step(const ICX360_Timeline *tl, int step)
{
    double target_beats, beats = 0.0, at = 0.0, bpm;
    if (tl == NULL || step <= 0) return 0;
    target_beats = (double)step / 4.0;
    bpm = tl->initial_bpm > 0.0f ? tl->initial_bpm : 100.0;
    for (size_t i = 0; i < tl->bpm_count; ++i) {
        const double t = (double)tl->bpm[i].time_ms;
        const double segment_end = beats + (t - at) * bpm / 60000.0;
        if (target_beats <= segment_end) break;
        beats = segment_end; at = t;
        if (tl->bpm[i].bpm > 0.0f) bpm = tl->bpm[i].bpm;
    }
    {
        const double result = at + (target_beats - beats) * 60000.0 / bpm;
        /* Chart steps can exceed the millisecond range used by the runtime.
           Saturate rather than converting an out-of-range double to uint32_t. */
        if (!isfinite(result) || result >= (double)UINT32_MAX - 0.5)
            return UINT32_MAX;
        if (result <= 0.0) return 0;
        return (uint32_t)(result + 0.5);
    }
}
