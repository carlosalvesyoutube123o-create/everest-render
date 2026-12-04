#include "icx360_script.h"

#include <stdlib.h>
#include <string.h>

static int compare_events(const void *a, const void *b)
{
    const ICX360_ChartEvent *ea = a, *eb = b;
    return ea->time_ms < eb->time_ms ? -1 : ea->time_ms > eb->time_ms;
}

static void copy_text(char *out, size_t capacity, const char *text)
{
    size_t n = strlen(text);
    if (n >= capacity) n = capacity - 1;
    memcpy(out, text, n);
    out[n] = '\0';
}

unsigned icx360_script_apply(ICX360_Timeline *timeline, const char *song_id)
{
    unsigned added = 0;
    if (timeline == NULL || song_id == NULL) return 0;
    for (unsigned i = 0; i < icx360_script_event_count; ++i) {
        const ICX360_ScriptEvent *s = &icx360_script_events[i];
        ICX360_ChartEvent *e;
        if (strcmp(s->song, song_id) != 0) continue;
        if (timeline->event_count >= ICX360_TIMELINE_MAX_EVENTS) break;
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
