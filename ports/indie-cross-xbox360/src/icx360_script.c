#include "icx360_script.h"

#include <string.h>

static void sort_events_stable(ICX360_Timeline *timeline)
{
    /* Script events at the same timestamp are ordered in the original source.
       Stable insertion sort preserves that order (qsort does not guarantee it). */
    for (size_t i = 1; i < timeline->event_count; ++i) {
        ICX360_ChartEvent event = timeline->events[i];
        size_t j = i;
        while (j > 0 && timeline->events[j - 1].time_ms > event.time_ms) {
            timeline->events[j] = timeline->events[j - 1];
            --j;
        }
        timeline->events[j] = event;
    }
}

static int text_fits(const char *text, size_t capacity)
{
    return text != NULL && strlen(text) < capacity;
}

static void copy_text(char *out, size_t capacity, const char *text)
{
    size_t n;
    if (capacity == 0) return;
    n = strlen(text);
    if (n >= capacity) n = capacity - 1;
    memcpy(out, text, n);
    out[n] = '\0';
}

unsigned icx360_script_apply(ICX360_Timeline *timeline, const char *song_id)
{
    unsigned required = 0, added = 0;
    if (timeline == NULL || song_id == NULL ||
        timeline->event_count > ICX360_TIMELINE_MAX_EVENTS)
        return 0;

    /* Preflight the entire song: never leave a partially-applied script or
       silently truncate event metadata when the fixed timeline is full. */
    for (unsigned i = 0; i < icx360_script_event_count; ++i) {
        const ICX360_ScriptEvent *s = &icx360_script_events[i];
        if (strcmp(s->song, song_id) != 0) continue;
        if (s->step < 0 ||
            !text_fits(s->name, ICX360_EVENT_NAME_MAX) ||
            !text_fits(s->value1, ICX360_EVENT_VALUE_MAX) ||
            !text_fits(s->value2, ICX360_EVENT_VALUE_MAX))
            return 0;
        ++required;
    }
    if (required > ICX360_TIMELINE_MAX_EVENTS - timeline->event_count)
        return 0;

    for (unsigned i = 0; i < icx360_script_event_count; ++i) {
        const ICX360_ScriptEvent *s = &icx360_script_events[i];
        ICX360_ChartEvent *e;
        if (strcmp(s->song, song_id) != 0) continue;
        e = &timeline->events[timeline->event_count++];
        memset(e, 0, sizeof(*e));
        e->time_ms = icx360_timeline_time_at_step(timeline, s->step);
        copy_text(e->name, sizeof(e->name), s->name);
        copy_text(e->value1, sizeof(e->value1), s->value1);
        copy_text(e->value2, sizeof(e->value2), s->value2);
        ++added;
    }
    if (added != 0)
        sort_events_stable(timeline);
    return added;
}

void icx360_script_dispatch_rhythm(
    ICX360_Rhythm *rhythm, const ICX360_Timeline *timeline,
    size_t *cursor, int64_t song_time_ms)
{
    if (rhythm == NULL || timeline == NULL || cursor == NULL) return;
    while (*cursor < timeline->event_count &&
           (int64_t)timeline->events[*cursor].time_ms <= song_time_ms) {
        const ICX360_ChartEvent *event = &timeline->events[(*cursor)++];
        if (strcmp(event->name, "Set Healing") == 0)
            rhythm->hold_heal_disabled = event->value1[0] == '0';
    }
}
