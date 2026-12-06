#include "icx360_chart.h"

#include <ctype.h>
#include <stdlib.h>
#include <string.h>

#define JSON_MAX_TOKENS 131072

typedef enum { JT_OBJECT, JT_ARRAY, JT_STRING, JT_PRIMITIVE } JsonType;
typedef struct { JsonType type; size_t start, end, parent, children; } JsonToken;

typedef struct {
    const char *src;
    size_t length, pos, count;
    JsonToken *tokens;
    size_t current_parent;
    size_t depth;
} JsonParser;

static void skip_space(JsonParser *p)
{
    while (p->pos < p->length && isspace((unsigned char)p->src[p->pos]))
        ++p->pos;
}

static size_t add_token(JsonParser *p, JsonType type, size_t start, size_t parent)
{
    size_t index;
    if (p->count >= JSON_MAX_TOKENS) return SIZE_MAX;
    index = p->count++;
    p->tokens[index] = (JsonToken){ type, start, start, parent, 0 };
    if (parent != SIZE_MAX) ++p->tokens[parent].children;
    return index;
}

static int parse_value(JsonParser *p, size_t parent);

static int valid_primitive(const char *src, size_t start, size_t end)
{
    size_t i = start;
    if ((end - start == 4 && memcmp(src + start, "true", 4) == 0) ||
        (end - start == 5 && memcmp(src + start, "false", 5) == 0) ||
        (end - start == 4 && memcmp(src + start, "null", 4) == 0))
        return 1;
    if (i < end && src[i] == '-') ++i;
    if (i >= end) return 0;
    if (src[i] == '0') {
        ++i;
        if (i < end && isdigit((unsigned char)src[i])) return 0;
    } else {
        if (src[i] < '1' || src[i] > '9') return 0;
        while (i < end && isdigit((unsigned char)src[i])) ++i;
    }
    if (i < end && src[i] == '.') {
        ++i;
        if (i >= end || !isdigit((unsigned char)src[i])) return 0;
        while (i < end && isdigit((unsigned char)src[i])) ++i;
    }
    if (i < end && (src[i] == 'e' || src[i] == 'E')) {
        ++i;
        if (i < end && (src[i] == '+' || src[i] == '-')) ++i;
        if (i >= end || !isdigit((unsigned char)src[i])) return 0;
        while (i < end && isdigit((unsigned char)src[i])) ++i;
    }
    return i == end;
}

static int parse_string(JsonParser *p, size_t parent)
{
    size_t token;
    ++p->pos;
    token = add_token(p, JT_STRING, p->pos, parent);
    if (token == SIZE_MAX) return 0;
    while (p->pos < p->length) {
        char c = p->src[p->pos++];
        if (c == '"') {
            p->tokens[token].end = p->pos - 1;
            return 1;
        }
        if (c == '\\') {
            char escaped;
            if (p->pos >= p->length) return 0;
            escaped = p->src[p->pos++];
            if (escaped == 'u') {
                unsigned digit;
                if (p->length - p->pos < 4) return 0;
                for (digit = 0; digit < 4; ++digit) {
                    if (!isxdigit((unsigned char)p->src[p->pos + digit]))
                        return 0;
                }
                p->pos += 4;
            } else if (escaped != '"' && escaped != '\\' && escaped != '/' &&
                       escaped != 'b' && escaped != 'f' && escaped != 'n' &&
                       escaped != 'r' && escaped != 't') {
                return 0;
            }
        } else if ((unsigned char)c < 0x20) return 0;
    }
    return 0;
}

static int parse_container(JsonParser *p, size_t parent, char open, char close, JsonType type)
{
    size_t token;
    if (p->depth >= 128u) return 0;
    ++p->depth;
    token = add_token(p, type, p->pos, parent);
    if (token == SIZE_MAX) return 0;
    ++p->pos;
    skip_space(p);

    if (p->pos < p->length && p->src[p->pos] == close) {
        ++p->pos;
        p->tokens[token].end = p->pos;
        --p->depth;
        return 1;
    }

    if (type == JT_OBJECT) {
        for (;;) {
            if (p->pos >= p->length || p->src[p->pos] != '"') return 0;
            if (!parse_string(p, token)) return 0;
            skip_space(p);
            if (p->pos >= p->length || p->src[p->pos] != ':') return 0;
            ++p->pos;
            if (!parse_value(p, token)) return 0;
            skip_space(p);
            if (p->pos >= p->length) return 0;
            if (p->src[p->pos] == close) break;
            if (p->src[p->pos] != ',') return 0;
            ++p->pos;
            skip_space(p);
        }
    } else {
        for (;;) {
            if (!parse_value(p, token)) return 0;
            skip_space(p);
            if (p->pos >= p->length) return 0;
            if (p->src[p->pos] == close) break;
            if (p->src[p->pos] != ',') return 0;
            ++p->pos;
            skip_space(p);
        }
    }

    if (p->pos >= p->length || p->src[p->pos] != close) return 0;
    ++p->pos;
    p->tokens[token].end = p->pos;
    --p->depth;
    (void)open;
    return 1;
}

static int parse_value(JsonParser *p, size_t parent)
{
    skip_space(p);
    if (p->pos >= p->length) return 0;
    if (p->src[p->pos] == '"') return parse_string(p, parent);
    if (p->src[p->pos] == '{')
        return parse_container(p, parent, '{', '}', JT_OBJECT);
    if (p->src[p->pos] == '[')
        return parse_container(p, parent, '[', ']', JT_ARRAY);
    size_t token = add_token(p, JT_PRIMITIVE, p->pos, parent);
    if (token == SIZE_MAX) return 0;
    while (p->pos < p->length && p->src[p->pos] != ',' &&
           p->src[p->pos] != ']' && p->src[p->pos] != '}' &&
           !isspace((unsigned char)p->src[p->pos])) ++p->pos;
    if (p->tokens[token].start == p->pos) return 0;
    p->tokens[token].end = p->pos;
    if (!valid_primitive(p->src, p->tokens[token].start,
                         p->tokens[token].end)) return 0;
    return 1;
}

static size_t subtree_end(const JsonToken *tokens, size_t count, size_t index)
{
    size_t i = index + 1;
    while (i < count && tokens[i].start < tokens[index].end) ++i;
    return i;
}

static int token_equals(const char *src, const JsonToken *t, const char *value)
{
    size_t n = strlen(value);
    return t->type == JT_STRING && t->end - t->start == n &&
        memcmp(src + t->start, value, n) == 0;
}

static size_t object_get(const char *src, const JsonToken *tokens,
                         size_t count, size_t object, const char *key)
{
    size_t i = object + 1;
    while (i < count && tokens[i].start < tokens[object].end) {
        size_t value = i + 1;
        if (value >= count) return SIZE_MAX;
        if (token_equals(src, &tokens[i], key)) return value;
        i = subtree_end(tokens, count, value);
    }
    return SIZE_MAX;
}

static double token_number(const char *src, const JsonToken *t, int *ok)
{
    char buffer[48], *end = NULL;
    size_t n = t->end - t->start;
    double value;
    if (t->type != JT_PRIMITIVE || n == 0 || n >= sizeof(buffer)) {
        *ok = 0; return 0;
    }
    memcpy(buffer, src + t->start, n); buffer[n] = '\0';
    value = strtod(buffer, &end);
    if (end == buffer || *end != '\0') *ok = 0;
    return value;
}

static int token_true(const char *src, const JsonToken *t)
{
    return t->type == JT_PRIMITIVE && t->end - t->start == 4 &&
        memcmp(src + t->start, "true", 4) == 0;
}

static int token_is_null(const char *src, const JsonToken *t)
{
    return t->type == JT_PRIMITIVE && t->end - t->start == 4 &&
        memcmp(src + t->start, "null", 4) == 0;
}

static int optional_string(
    const char *src, const JsonToken *tokens, size_t count, size_t object,
    const char *key, char *out, size_t capacity
)
{
    size_t token = object_get(src, tokens, count, object, key);
    size_t length;
    out[0] = '\0';
    if (token == SIZE_MAX || token_is_null(src, &tokens[token]))
        return 1;
    if (tokens[token].type != JT_STRING)
        return 0;
    length = tokens[token].end - tokens[token].start;
    if (length >= capacity)
        return 0;
    memcpy(out, src + tokens[token].start, length);
    out[length] = '\0';
    return 1;
}

static int compare_notes(const void *a, const void *b)
{
    const ICX360_Note *na = a, *nb = b;
    if (na->time_ms < nb->time_ms) return -1;
    if (na->time_ms > nb->time_ms) return 1;
    return (int)na->lane - (int)nb->lane;
}

int icx360_chart_parse(
    const char *json, size_t json_size, uint8_t data_jump,
    ICX360_Note *notes, size_t note_capacity,
    size_t *note_count, ICX360_ChartInfo *info
)
{
    JsonToken *tokens;
    JsonParser parser;
    size_t root, song, sections, i, used = 0, section_count = 0;
    size_t bpm_token, speed_token;
    int ok = 1;
    float bpm = 100.0f;
    float scroll_speed = 1.0f;
    ICX360_ChartInfo chart_info = {0};

    if (json == NULL || note_count == NULL || json_size == 0 ||
        (data_jump != 8u && data_jump != 12u) ||
        note_capacity > ICX360_RHYTHM_MAX_NOTES ||
        (note_capacity != 0 && notes == NULL)) return 0;
    *note_count = 0;
    tokens = calloc(JSON_MAX_TOKENS, sizeof(*tokens));
    if (tokens == NULL) return 0;
    parser = (JsonParser){ json, json_size, 0, 0, tokens, SIZE_MAX, 0 };
    if (!parse_value(&parser, SIZE_MAX)) { free(tokens); return 0; }
    /* A chart must be exactly one JSON document; reject valid prefixes with
       trailing garbage instead of silently accepting a concatenated file. */
    skip_space(&parser);
    if (parser.pos != parser.length) { free(tokens); return 0; }
    root = 0;
    if (tokens[root].type != JT_OBJECT) { free(tokens); return 0; }
    song = object_get(json, tokens, parser.count, root, "song");
    if (song == SIZE_MAX || tokens[song].type != JT_OBJECT) { free(tokens); return 0; }
    sections = object_get(json, tokens, parser.count, song, "notes");
    if (sections == SIZE_MAX || tokens[sections].type != JT_ARRAY) { free(tokens); return 0; }
    bpm_token = object_get(json, tokens, parser.count, song, "bpm");
    if (bpm_token != SIZE_MAX) {
        double n = token_number(json, &tokens[bpm_token], &ok);
        if (!ok || n <= 0 || n > 1000) { free(tokens); return 0; }
        bpm = (float)n;
    }
    speed_token = object_get(json, tokens, parser.count, song, "speed");
    if (speed_token != SIZE_MAX) {
        double n = token_number(json, &tokens[speed_token], &ok);
        if (!ok || n <= 0 || n > 20) { free(tokens); return 0; }
        scroll_speed = (float)n;
    }
    if (!optional_string(json, tokens, parser.count, song, "player1",
            chart_info.player1, sizeof(chart_info.player1)) ||
        !optional_string(json, tokens, parser.count, song, "player2",
            chart_info.player2, sizeof(chart_info.player2)) ||
        !optional_string(json, tokens, parser.count, song, "player3",
            chart_info.player3, sizeof(chart_info.player3)) ||
        !optional_string(json, tokens, parser.count, song, "stage",
            chart_info.stage, sizeof(chart_info.stage)) ||
        !optional_string(json, tokens, parser.count, song, "noteStyle",
            chart_info.note_style, sizeof(chart_info.note_style))) {
        free(tokens);
        return 0;
    }

    i = sections + 1;
    while (i < parser.count && tokens[i].start < tokens[sections].end) {
        size_t section = i, notes_array, must_hit_token, note_i;
        int must_hit;
        if (tokens[section].type != JT_OBJECT) { free(tokens); return 0; }
        ++section_count;
        must_hit_token = object_get(json, tokens, parser.count, section, "mustHitSection");
        must_hit = must_hit_token != SIZE_MAX && token_true(json, &tokens[must_hit_token]);
        notes_array = object_get(json, tokens, parser.count, section, "sectionNotes");
        if (notes_array != SIZE_MAX) {
            if (tokens[notes_array].type != JT_ARRAY) { free(tokens); return 0; }
            note_i = notes_array + 1;
            while (note_i < parser.count && tokens[note_i].start < tokens[notes_array].end) {
                size_t time_t, lane_t, sustain_t, type_t, arr_end;
                double time, lane, sustain = 0;
                uint32_t raw_note_data, side_code;
                uint8_t source_note_type;
                int must_press, player3_note = 0;
                int local_ok = 1;
                if (tokens[note_i].type != JT_ARRAY) { free(tokens); return 0; }
                time_t = note_i + 1;
                lane_t = subtree_end(tokens, parser.count, time_t);
                sustain_t = subtree_end(tokens, parser.count, lane_t);
                arr_end = subtree_end(tokens, parser.count, note_i);
                if (time_t >= parser.count || lane_t >= parser.count ||
                    sustain_t >= parser.count || lane_t >= arr_end ||
                    sustain_t >= arr_end) { free(tokens); return 0; }
                time = token_number(json, &tokens[time_t], &local_ok);
                lane = token_number(json, &tokens[lane_t], &local_ok);
                if (sustain_t < arr_end)
                    sustain = token_number(json, &tokens[sustain_t], &local_ok);
                type_t = subtree_end(tokens, parser.count, sustain_t);
                if (!local_ok || time < 0 || time > 4294967295.0 ||
                    lane < 0 || lane > 255 || (double)(uint32_t)lane != lane ||
                    sustain < 0 || sustain > 4294967295.0) {
                    free(tokens); return 0;
                }

                /* Indie Cross packs note type and ownership into the raw lane:
                   data_jump is 8 normally and 12 for Bonedoggle. */
                raw_note_data = (uint32_t)lane;
                side_code = raw_note_data % data_jump;
                source_note_type = (uint8_t)(raw_note_data / data_jump);
                /* Note.hx defines source IDs 0..13. Do not silently turn
                   unknown encoded mechanics into ordinary notes at runtime. */
                if (source_note_type > 13u) { free(tokens); return 0; }
                must_press = must_hit;
                if (side_code > 3u) must_press = !must_press;
                if (side_code > 7u) {
                    must_press = 0;
                    player3_note = 1;
                }

                /* Preserve all three source lanes. Only PLAYER notes are
                   judged locally; opponent and player-three notes drive their
                   own presentation timelines in the runtime. */
                {
                    uint8_t kind = ICX360_NOTE_NORMAL;
                    uint8_t owner = player3_note ? ICX360_NOTE_OWNER_PLAYER3 :
                        (must_press ? ICX360_NOTE_OWNER_PLAYER : ICX360_NOTE_OWNER_OPPONENT);
                    if (type_t < arr_end && tokens[type_t].type == JT_STRING) {
                        if (token_equals(json, &tokens[type_t], "Hurt Note"))
                            kind = ICX360_NOTE_HURT;
                        else if (token_equals(json, &tokens[type_t], "Alt Animation"))
                            kind = ICX360_NOTE_ALT_ANIMATION;
                        else if (token_equals(json, &tokens[type_t], "No Animation"))
                            kind = ICX360_NOTE_NO_ANIMATION;
                    }
                    if (used >= note_capacity || used >= ICX360_RHYTHM_MAX_NOTES) {
                        free(tokens); return 0;
                    }
                    notes[used++] = (ICX360_Note){
                        .time_ms = (uint32_t)(time + 0.5),
                        .sustain_ms = (uint32_t)(sustain + 0.5),
                        .lane = (uint8_t)(raw_note_data % 4u),
                        .owner = owner,
                        .state = ICX360_NOTE_PENDING,
                        .kind = kind,
                        .source_note_type = source_note_type
                    };
                }
                note_i = arr_end;
            }
        }
        i = subtree_end(tokens, parser.count, section);
    }

    qsort(notes, used, sizeof(*notes), compare_notes);
    *note_count = used;
    chart_info.initial_bpm = bpm;
    chart_info.scroll_speed = scroll_speed;
    chart_info.section_count = (uint32_t)section_count;
    chart_info.note_count = used;
    chart_info.data_jump = data_jump;
    if (info != NULL) *info = chart_info;
    free(tokens);
    return 1;
}

static int copy_token_text(
    const char *src, const JsonToken *t, char *out, size_t capacity)
{
    size_t n;
    if (capacity == 0 || (t->type != JT_STRING && t->type != JT_PRIMITIVE))
        return 0;
    out[0] = '\0';
    n = t->end - t->start;
    if (t->type == JT_PRIMITIVE && n == 4 &&
        memcmp(src + t->start, "null", 4) == 0)
        return 1;
    if (n >= capacity) return 0;
    memcpy(out, src + t->start, n);
    out[n] = '\0';
    return 1;
}

static void sort_timeline_events_stable(ICX360_Timeline *timeline)
{
    /* Preserve source order for events sharing a timestamp. Some scripts
       intentionally pair multiple commands on one step. */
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

int icx360_chart_parse_timeline(
    const char *json, size_t json_size, ICX360_Timeline *timeline)
{
    JsonToken *tokens;
    JsonParser parser;
    size_t song, sections, events, i, bpm_token;
    double bpm = 100.0, section_start_ms = 0.0;
    int ok = 1;

    if (json == NULL || json_size == 0 || timeline == NULL) return 0;
    memset(timeline, 0, sizeof(*timeline));
    tokens = calloc(JSON_MAX_TOKENS, sizeof(*tokens));
    if (tokens == NULL) return 0;
    parser = (JsonParser){ json, json_size, 0, 0, tokens, SIZE_MAX, 0 };
    if (!parse_value(&parser, SIZE_MAX)) { free(tokens); return 0; }
    skip_space(&parser);
    if (parser.pos != parser.length || tokens[0].type != JT_OBJECT) {
        free(tokens); return 0;
    }
    song = object_get(json, tokens, parser.count, 0, "song");
    if (song == SIZE_MAX || tokens[song].type != JT_OBJECT) { free(tokens); return 0; }
    sections = object_get(json, tokens, parser.count, song, "notes");
    if (sections == SIZE_MAX || tokens[sections].type != JT_ARRAY) { free(tokens); return 0; }
    bpm_token = object_get(json, tokens, parser.count, song, "bpm");
    if (bpm_token != SIZE_MAX) {
        double n = token_number(json, &tokens[bpm_token], &ok);
        if (!ok || n <= 0 || n > 1000) { free(tokens); return 0; }
        bpm = n;
    }
    timeline->initial_bpm = (float)bpm;

    /* Tempo map: FNF sections are lengthInSteps (default 16) quarter-beat
       steps long at the tempo in force; changeBPM sections switch tempo at
       their start. */
    i = sections + 1;
    while (i < parser.count && tokens[i].start < tokens[sections].end) {
        size_t change_t, bpm_t, length_t;
        double steps = 16.0;
        if (tokens[i].type != JT_OBJECT) { free(tokens); return 0; }
        change_t = object_get(json, tokens, parser.count, i, "changeBPM");
        bpm_t = object_get(json, tokens, parser.count, i, "bpm");
        length_t = object_get(json, tokens, parser.count, i, "lengthInSteps");
        if (change_t != SIZE_MAX) {
            int is_true = token_true(json, &tokens[change_t]);
            int is_false = tokens[change_t].type == JT_PRIMITIVE &&
                tokens[change_t].end - tokens[change_t].start == 5 &&
                memcmp(json + tokens[change_t].start, "false", 5) == 0;
            if (!is_true && !is_false) {
                free(tokens); memset(timeline, 0, sizeof(*timeline)); return 0;
            }
            if (is_true) {
                int local_ok = 1;
                double n;
                if (bpm_t == SIZE_MAX) {
                    free(tokens); memset(timeline, 0, sizeof(*timeline)); return 0;
                }
                n = token_number(json, &tokens[bpm_t], &local_ok);
                if (!local_ok || n <= 0 || n > 1000) {
                    free(tokens); memset(timeline, 0, sizeof(*timeline)); return 0;
                }
                if (n != bpm) {
                    if (timeline->bpm_count >= ICX360_TIMELINE_MAX_BPM_POINTS) {
                        free(tokens); memset(timeline, 0, sizeof(*timeline)); return 0;
                    }
                    bpm = n;
                    timeline->bpm[timeline->bpm_count++] = (ICX360_BpmPoint){
                        (uint32_t)(section_start_ms + 0.5), (float)n };
                }
            }
        }
        if (length_t != SIZE_MAX) {
            int local_ok = 1;
            double n = token_number(json, &tokens[length_t], &local_ok);
            if (!local_ok || n <= 0 || n > 256 || (double)(uint32_t)n != n) {
                free(tokens); memset(timeline, 0, sizeof(*timeline)); return 0;
            }
            steps = n;
        }
        section_start_ms += steps * (15000.0 / bpm);
        if (section_start_ms > 4294967295.0) {
            free(tokens); memset(timeline, 0, sizeof(*timeline)); return 0;
        }
        i = subtree_end(tokens, parser.count, i);
    }

    events = object_get(json, tokens, parser.count, song, "events");
    if (events != SIZE_MAX) {
        if (tokens[events].type != JT_ARRAY) {
            free(tokens); memset(timeline, 0, sizeof(*timeline)); return 0;
        }
        i = events + 1;
        while (i < parser.count && tokens[i].start < tokens[events].end) {
            size_t group_end = subtree_end(tokens, parser.count, i);
            size_t time_t = i + 1, list_t, item;
            int local_ok = 1;
            double time;
            if (tokens[i].type != JT_ARRAY || time_t >= group_end) {
                free(tokens); memset(timeline, 0, sizeof(*timeline)); return 0;
            }
            time = token_number(json, &tokens[time_t], &local_ok);
            list_t = subtree_end(tokens, parser.count, time_t);
            if (!local_ok || time < 0 || time > 4294967295.0 ||
                list_t >= group_end || tokens[list_t].type != JT_ARRAY ||
                subtree_end(tokens, parser.count, list_t) != group_end) {
                free(tokens); memset(timeline, 0, sizeof(*timeline)); return 0;
            }
            item = list_t + 1;
            while (item < group_end && tokens[item].start < tokens[list_t].end) {
                size_t item_end = subtree_end(tokens, parser.count, item);
                size_t name_t = item + 1, v1_t, v2_t;
                if (tokens[item].type != JT_ARRAY || name_t >= item_end ||
                    tokens[name_t].type != JT_STRING) {
                    free(tokens); memset(timeline, 0, sizeof(*timeline)); return 0;
                }
                v1_t = subtree_end(tokens, parser.count, name_t);
                v2_t = v1_t < item_end ? subtree_end(tokens, parser.count, v1_t) : item_end;
                if ((v2_t < item_end &&
                     subtree_end(tokens, parser.count, v2_t) != item_end) ||
                    (v1_t < item_end && tokens[v1_t].type != JT_STRING &&
                     tokens[v1_t].type != JT_PRIMITIVE) ||
                    (v2_t < item_end && tokens[v2_t].type != JT_STRING &&
                     tokens[v2_t].type != JT_PRIMITIVE)) {
                    free(tokens); memset(timeline, 0, sizeof(*timeline)); return 0;
                }
                {
                    ICX360_ChartEvent *e;
                    if (timeline->event_count >= ICX360_TIMELINE_MAX_EVENTS) {
                        free(tokens);
                        memset(timeline, 0, sizeof(*timeline));
                        return 0;
                    }
                    e = &timeline->events[timeline->event_count++];
                    e->time_ms = (uint32_t)(time + 0.5);
                    if (!copy_token_text(json, &tokens[name_t],
                            e->name, sizeof(e->name)) ||
                        (v1_t < item_end &&
                         !copy_token_text(json, &tokens[v1_t],
                            e->value1, sizeof(e->value1))) ||
                        (v2_t < item_end &&
                         !copy_token_text(json, &tokens[v2_t],
                            e->value2, sizeof(e->value2)))) {
                        free(tokens);
                        memset(timeline, 0, sizeof(*timeline));
                        return 0;
                    }
                }
                item = item_end;
            }
            i = group_end;
        }
        sort_timeline_events_stable(timeline);
    }
    free(tokens);
    return 1;
}
