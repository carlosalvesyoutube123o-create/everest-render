#ifndef ICX360_CHART_H
#define ICX360_CHART_H

#include "icx360_rhythm.h"
#include "icx360_timeline.h"

#include <stddef.h>
#include <stdint.h>

#define ICX360_CHART_ID_MAX 48

typedef struct {
    float initial_bpm;
    float scroll_speed;
    char player1[ICX360_CHART_ID_MAX];
    char player2[ICX360_CHART_ID_MAX];
    char player3[ICX360_CHART_ID_MAX];
    char stage[ICX360_CHART_ID_MAX];
    char note_style[ICX360_CHART_ID_MAX];
    uint32_t section_count;
    size_t note_count;
    uint8_t data_jump;
} ICX360_ChartInfo;

/* Imports the original Psych/FNF song JSON layout.
   Player, opponent and third-character notes are retained with ownership metadata. */
int icx360_chart_parse(
    const char *json,
    size_t json_size,
    uint8_t data_jump,
    ICX360_Note *notes,
    size_t note_capacity,
    size_t *note_count,
    ICX360_ChartInfo *info
);

/* Builds the tempo map and Psych-style event list from the same chart JSON.
   Section changeBPM/bpm/lengthInSteps drive the tempo map; song.events are
   copied, time-sorted, and bounded by ICX360_TIMELINE_MAX_*. */
int icx360_chart_parse_timeline(
    const char *json,
    size_t json_size,
    ICX360_Timeline *timeline
);

#endif
