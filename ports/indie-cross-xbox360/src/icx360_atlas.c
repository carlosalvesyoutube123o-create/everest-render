#include "icx360_atlas.h"

#include <ctype.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>

static const char *skip_space(const char *p, const char *end)
{
    while (p < end && isspace((unsigned char)*p))
        ++p;
    return p;
}

static int name_char(char c)
{
    return isalnum((unsigned char)c) || c == '_' || c == '-' || c == ':';
}

static const char *find_tag_end(const char *p, const char *end)
{
    char quote = 0;
    for (; p < end; ++p) {
        if (quote != 0) {
            if (*p == quote)
                quote = 0;
        } else if (*p == '"' || *p == '\'') {
            quote = *p;
        } else if (*p == '>') {
            return p;
        }
    }
    return NULL;
}

static int parse_integer(const char *value, int32_t *out)
{
    char *tail;
    long parsed;
    if (value == NULL || *value == '\0')
        return 0;
    parsed = strtol(value, &tail, 10);
    if (*tail != '\0' || parsed < INT32_MIN || parsed > INT32_MAX)
        return 0;
    *out = (int32_t)parsed;
    return 1;
}

static int attribute(
    const char *tag, const char *tag_end,
    const char *wanted, char *out, size_t out_capacity
)
{
    const char *p = tag;
    size_t wanted_length = strlen(wanted);

    while (p < tag_end) {
        const char *key;
        size_t key_length;
        const char *value;
        char quote;

        p = skip_space(p, tag_end);
        if (p >= tag_end || *p == '/' || *p == '?') {
            ++p;
            continue;
        }
        key = p;
        while (p < tag_end && name_char(*p))
            ++p;
        key_length = (size_t)(p - key);
        p = skip_space(p, tag_end);
        if (p >= tag_end || *p != '=') {
            while (p < tag_end && !isspace((unsigned char)*p))
                ++p;
            continue;
        }
        ++p;
        p = skip_space(p, tag_end);
        if (p >= tag_end || (*p != '"' && *p != '\''))
            return 0;
        quote = *p++;
        value = p;
        while (p < tag_end && *p != quote)
            ++p;
        if (p >= tag_end)
            return 0;
        if (key_length == wanted_length &&
            memcmp(key, wanted, wanted_length) == 0) {
            size_t value_length = (size_t)(p - value);
            if (value_length + 1 > out_capacity)
                return 0;
            memcpy(out, value, value_length);
            out[value_length] = '\0';
            return 1;
        }
        ++p;
    }
    return 0;
}

static int optional_int(
    const char *tag, const char *tag_end,
    const char *key, int32_t fallback, int32_t *out
)
{
    char value[32];
    if (!attribute(tag, tag_end, key, value, sizeof(value))) {
        *out = fallback;
        return 1;
    }
    return parse_integer(value, out);
}

int icx360_atlas_parse(
    const char *xml, size_t xml_bytes,
    ICX360_AtlasFrame *frames, size_t frame_capacity,
    size_t *frame_count
)
{
    const char *p;
    const char *end;
    size_t count = 0;

    if (frame_count != NULL)
        *frame_count = 0;
    if (xml == NULL || frames == NULL || frame_count == NULL)
        return 0;

    p = xml;
    end = xml + xml_bytes;
    while (p < end) {
        const char *open = memchr(p, '<', (size_t)(end - p));
        const char *close;
        const char *name_start;
        size_t tag_name_length;
        ICX360_AtlasFrame frame;
        char name[ICX360_ATLAS_NAME_MAX];
        char number[32];

        if (open == NULL)
            break;
        if (open + 4 <= end && memcmp(open, "<!--", 4) == 0) {
            const char *comment_end = NULL;
            for (const char *q = open + 4; q + 3 <= end; ++q) {
                if (memcmp(q, "-->", 3) == 0) {
                    comment_end = q + 3;
                    break;
                }
            }
            if (comment_end == NULL)
                return 0;
            p = comment_end;
            continue;
        }
        close = find_tag_end(open + 1, end);
        if (close == NULL)
            return 0;
        name_start = skip_space(open + 1, close);
        if (name_start < close && *name_start != '/' && *name_start != '?') {
            const char *name_end = name_start;
            while (name_end < close && name_char(*name_end))
                ++name_end;
            tag_name_length = (size_t)(name_end - name_start);
            if (tag_name_length == 10 &&
                memcmp(name_start, "SubTexture", 10) == 0) {
                memset(&frame, 0, sizeof(frame));
                if (!attribute(name_end, close, "name", name, sizeof(name)) ||
                    !attribute(name_end, close, "x", number, sizeof(number)) ||
                    !parse_integer(number, &frame.x) ||
                    !attribute(name_end, close, "y", number, sizeof(number)) ||
                    !parse_integer(number, &frame.y) ||
                    !attribute(name_end, close, "width", number, sizeof(number)) ||
                    !parse_integer(number, &frame.width) ||
                    !attribute(name_end, close, "height", number, sizeof(number)) ||
                    !parse_integer(number, &frame.height))
                    return 0;
                if (frame.width <= 0 || frame.height <= 0)
                    return 0;
                if (strlen(name) >= sizeof(frame.name))
                    return 0;
                memcpy(frame.name, name, strlen(name) + 1);
                if (!optional_int(name_end, close, "frameX", 0, &frame.frame_x) ||
                    !optional_int(name_end, close, "frameY", 0, &frame.frame_y) ||
                    !optional_int(name_end, close, "frameWidth", frame.width, &frame.frame_width) ||
                    !optional_int(name_end, close, "frameHeight", frame.height, &frame.frame_height))
                    return 0;
                if (frame.frame_width <= 0 || frame.frame_height <= 0 ||
                    count >= frame_capacity || count >= UINT16_MAX)
                    return 0;
                frames[count++] = frame;
            }
        }
        p = close + 1;
    }

    *frame_count = count;
    return count != 0;
}

int icx360_animation_from_prefix(
    ICX360_Animation *animation,
    const ICX360_AtlasFrame *frames, size_t atlas_count,
    const char *prefix, uint16_t *index_storage,
    size_t index_capacity, uint32_t frame_duration_ms, int loop
)
{
    size_t prefix_length;
    size_t count = 0;

    if (animation == NULL || frames == NULL || prefix == NULL ||
        index_storage == NULL || frame_duration_ms == 0)
        return 0;
    prefix_length = strlen(prefix);
    if (prefix_length == 0)
        return 0;

    for (size_t i = 0; i < atlas_count; ++i) {
        if (strncmp(frames[i].name, prefix, prefix_length) == 0 &&
            isdigit((unsigned char)frames[i].name[prefix_length])) {
            /* Match a complete animation prefix followed by its frame number.
               A plain "singLEFT" must not also collect "singLEFT-alt0000". */
            if (count >= index_capacity || i > UINT16_MAX)
                return 0;
            index_storage[count++] = (uint16_t)i;
        }
    }
    if (count == 0)
        return 0;

    animation->frame_indices = index_storage;
    animation->frame_count = (uint16_t)count;
    animation->current_frame = 0;
    animation->frame_duration_ms = frame_duration_ms;
    animation->elapsed_ms = 0;
    animation->loop = loop != 0;
    animation->finished = 0;
    return 1;
}

void icx360_animation_update(ICX360_Animation *animation, uint32_t elapsed_ms)
{
    uint64_t accumulated;
    uint64_t steps;

    if (animation == NULL || animation->frame_count == 0 ||
        animation->frame_duration_ms == 0 || animation->finished ||
        animation->current_frame >= animation->frame_count)
        return;

    accumulated = (uint64_t)animation->elapsed_ms + elapsed_ms;
    steps = accumulated / animation->frame_duration_ms;
    animation->elapsed_ms = (uint32_t)(accumulated % animation->frame_duration_ms);

    if (steps == 0)
        return;
    if (animation->loop) {
        uint64_t next = (uint64_t)animation->current_frame +
                        (steps % animation->frame_count);
        animation->current_frame = (uint16_t)(next % animation->frame_count);
    } else {
        uint64_t remaining =
            (uint64_t)animation->frame_count - 1u - animation->current_frame;
        if (steps >= remaining) {
            animation->current_frame = (uint16_t)(animation->frame_count - 1u);
            animation->elapsed_ms = 0;
            animation->finished = 1;
        } else {
            animation->current_frame =
                (uint16_t)(animation->current_frame + (uint16_t)steps);
        }
    }
}

const ICX360_AtlasFrame *icx360_animation_current(
    const ICX360_Animation *animation,
    const ICX360_AtlasFrame *frames, size_t atlas_count
)
{
    uint16_t index;
    if (animation == NULL || frames == NULL || animation->frame_count == 0 ||
        animation->frame_indices == NULL ||
        animation->current_frame >= animation->frame_count)
        return NULL;
    index = animation->frame_indices[animation->current_frame];
    return index < atlas_count ? &frames[index] : NULL;
}
