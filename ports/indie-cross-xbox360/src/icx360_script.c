#include "icx360_script.h"

#include <stdlib.h>
#include <string.h>

static int compare_events(const void *a, const void *b)
{
    const ICX360_ChartEvent *ea = a, *eb = b;
    return ea->time_ms < eb->time_ms ? -1 : ea->time_ms > eb->time_ms;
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
        qsort(timeline->events, timeline->event_count,
              sizeof(timeline->events[0]), compare_events);
    return added;
}
