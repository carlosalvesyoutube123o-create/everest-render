#ifndef ICX360_CHART_H
#define ICX360_CHART_H

#include "icx360_rhythm.h"

#include <stddef.h>
#include <stdint.h>

typedef struct {
    float initial_bpm;
    uint32_t section_count;
    size_t note_count;
    uint8_t data_jump;
} ICX360_ChartInfo;

/* Imports the original Psych/FNF song JSON layout.
   Only the local player's four lanes are emitted; opponent/extra lanes are skipped. */
int icx360_chart_parse(
    const char *json,
    size_t json_size,
    uint8_t data_jump,
    ICX360_Note *notes,
    size_t note_capacity,
    size_t *note_count,
    ICX360_ChartInfo *info
);

#endif
