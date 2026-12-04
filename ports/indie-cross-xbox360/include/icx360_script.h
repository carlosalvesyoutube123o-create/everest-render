#ifndef ICX360_SCRIPT_H
#define ICX360_SCRIPT_H

#include "icx360_timeline.h"

/* One scripted step event extracted from the original per-song scripts. */
typedef struct {
    const char *song; /* chart folder id, e.g. "bad-time" */
    int step;         /* 16th-note step on the song's tempo map */
    const char *name; /* "Dodge", "Add Camera Zoom", "Bump Rate", "Dodge HUD" */
    const char *value1;
    const char *value2;
} ICX360_ScriptEvent;

extern const ICX360_ScriptEvent icx360_script_events[];
extern const unsigned icx360_script_event_count;

/* Appends the song's scripted events to the timeline (converted from steps to
   milliseconds with the tempo map) and keeps the event list time-sorted.
   Returns the number of events added. */
unsigned icx360_script_apply(ICX360_Timeline *timeline, const char *song_id);

#endif
