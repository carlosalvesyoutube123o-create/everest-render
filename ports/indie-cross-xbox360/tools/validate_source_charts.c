#include "icx360_chart.h"

#include <stdio.h>
#include <stdlib.h>

int main(int argc, char **argv)
{
    FILE *file;
    long file_size;
    char *json;
    ICX360_Note *notes;
    ICX360_ChartInfo info;
    ICX360_Timeline *timeline;
    size_t note_count = 0;
    unsigned long data_jump;

    if (argc != 3) {
        fprintf(stderr, "usage: %s chart.json data_jump\n", argv[0]);
        return 2;
    }

    data_jump = strtoul(argv[2], NULL, 10);
    if (data_jump != 8u && data_jump != 12u) {
        fprintf(stderr, "unsupported Indie Cross data_jump: %lu\n", data_jump);
        return 2;
    }

    file = fopen(argv[1], "rb");
    if (file == NULL) {
        perror(argv[1]);
        return 1;
    }
    if (fseek(file, 0, SEEK_END) != 0 || (file_size = ftell(file)) <= 0 ||
        fseek(file, 0, SEEK_SET) != 0) {
        fprintf(stderr, "could not determine chart size: %s\n", argv[1]);
        fclose(file);
        return 1;
    }

    json = malloc((size_t)file_size + 1u);
    notes = calloc(ICX360_RHYTHM_MAX_NOTES, sizeof(*notes));
    if (json == NULL || notes == NULL) {
        fprintf(stderr, "out of memory validating %s\n", argv[1]);
        free(json);
        free(notes);
        fclose(file);
        return 1;
    }

    if (fread(json, 1, (size_t)file_size, file) != (size_t)file_size) {
        fprintf(stderr, "could not read chart: %s\n", argv[1]);
        free(json);
        free(notes);
        fclose(file);
        return 1;
    }
    fclose(file);
    json[file_size] = '\0';

    if (!icx360_chart_parse(json, (size_t)file_size, (uint8_t)data_jump,
            notes, ICX360_RHYTHM_MAX_NOTES, &note_count, &info)) {
        fprintf(stderr, "chart parser rejected: %s\n", argv[1]);
        free(json);
        free(notes);
        return 1;
    }

    timeline = calloc(1, sizeof(*timeline));
    if (timeline == NULL ||
        !icx360_chart_parse_timeline(json, (size_t)file_size, timeline)) {
        fprintf(stderr, "timeline parser rejected: %s\n", argv[1]);
        free(timeline);
        free(json);
        free(notes);
        return 1;
    }

    printf("PASS %s | BPM %.2f | sections %u | player notes %zu | data_jump %u"
        " | bpm changes %zu | events %zu\n",
        argv[1], info.initial_bpm, (unsigned)info.section_count,
        note_count, (unsigned)info.data_jump,
        timeline->bpm_count, timeline->event_count);
    free(timeline);

    free(json);
    free(notes);
    return 0;
}
