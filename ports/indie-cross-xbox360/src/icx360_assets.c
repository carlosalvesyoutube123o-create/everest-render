#include "icx360_assets.h"

#include <ctype.h>
#include <stdio.h>
#include <string.h>

static int valid_library(const char *value)
{
    if (value == NULL || value[0] == '\0')
        return 0;

    for (size_t i = 0; value[i] != '\0'; ++i) {
        const unsigned char ch = (unsigned char)value[i];
        if (!(isalnum(ch) || ch == '_' || ch == '-'))
            return 0;
    }
    return 1;
}

static int valid_relative_path(const char *value)
{
    size_t segment_length = 0;

    if (value == NULL || value[0] == '\0' || value[0] == '/' || value[0] == '\\')
        return 0;

    for (size_t i = 0; ; ++i) {
        const char ch = value[i];

        if (ch == ':' || ch == '\\')
            return 0;

        if (ch == '/' || ch == '\0') {
            if (segment_length == 0)
                return 0;
            if (segment_length == 1 && value[i - 1] == '.')
                return 0;
            if (segment_length == 2 && value[i - 2] == '.' && value[i - 1] == '.')
                return 0;
            segment_length = 0;
            if (ch == '\0')
                break;
        } else {
            ++segment_length;
        }
    }
    return 1;
}

static void copy_slashes(char *out, const char *in)
{
    size_t i = 0;
    for (; in[i] != '\0'; ++i)
        out[i] = in[i] == '/' ? '\\' : in[i];
    out[i] = '\0';
}

int icx360_asset_resolve(
    char *out,
    size_t out_capacity,
    const char *library,
    const char *relative_path
)
{
    char normalized[384];
    int written;

    if (out == NULL || out_capacity == 0 || !valid_relative_path(relative_path))
        return 0;

    if (library == NULL || library[0] == '\0' ||
        strcmp(library, "default") == 0 || strcmp(library, "preload") == 0) {
        if (strlen(relative_path) >= sizeof(normalized))
            return 0;
        copy_slashes(normalized, relative_path);
        written = snprintf(out, out_capacity, "game:\\assets\\%s", normalized);
    } else {
        if (!valid_library(library) || strlen(relative_path) >= sizeof(normalized))
            return 0;
        copy_slashes(normalized, relative_path);
        written = snprintf(
            out,
            out_capacity,
            "game:\\libraries\\%s\\assets\\%s\\%s",
            library,
            library,
            normalized
        );
    }

    return written > 0 && (size_t)written < out_capacity;
}

FILE *icx360_asset_open(
    const char *library,
    const char *relative_path,
    const char *mode
)
{
    char path[512];

    if (mode == NULL || mode[0] == '\0')
        return NULL;
    if (!icx360_asset_resolve(path, sizeof(path), library, relative_path))
        return NULL;

    return fopen(path, mode);
}
