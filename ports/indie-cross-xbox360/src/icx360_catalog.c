#include "icx360_catalog.h"
#include "icx360_assets.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CATALOG_FILE_LIMIT (128u * 1024u)

static int copy_field(char *out, size_t capacity, const char *start, size_t length)
{
    if (length == 0 || length >= capacity) return 0;
    memcpy(out, start, length);
    out[length] = '\0';
    return 1;
}

static int valid_asset_path(const char *path)
{
    char resolved[512];
    return icx360_asset_resolve(resolved, sizeof(resolved), "preload", path);
}

int icx360_catalog_parse(ICX360_Catalog *catalog, const char *text, size_t length)
{
    size_t pos = 0;
    if (catalog == NULL || text == NULL || length == 0 ||
        length > CATALOG_FILE_LIMIT) return 0;
    memset(catalog, 0, sizeof(*catalog));

    while (pos < length) {
        size_t end = pos, first, second, third;
        ICX360_CatalogEntry entry = {0};
        while (end < length && text[end] != '\n') ++end;
        while (pos < end && (text[pos] == ' ' || text[pos] == '\t' || text[pos] == '\r')) ++pos;
        while (end > pos && (text[end-1] == ' ' || text[end-1] == '\t' || text[end-1] == '\r')) --end;
        if (pos < end && text[pos] != '#') {
            first = pos;
            while (first < end && text[first] != '|') ++first;
            second = first < end ? first + 1 : end;
            while (second < end && text[second] != '|') ++second;
            third = second < end ? second + 1 : end;
            while (third < end && text[third] != '|') ++third;
            if (first == end || second == end || third == end ||
                catalog->count >= ICX360_CATALOG_MAX_SONGS ||
                !copy_field(entry.name, sizeof(entry.name), text + pos, first - pos) ||
                !copy_field(entry.chart, sizeof(entry.chart), text + first + 1, second - first - 1) ||
                !copy_field(entry.instrumental, sizeof(entry.instrumental), text + second + 1, third - second - 1))
                return 0;
            if (third + 1 < end &&
                !copy_field(entry.vocals, sizeof(entry.vocals), text + third + 1, end - third - 1))
                return 0;
            if (!valid_asset_path(entry.chart) || !valid_asset_path(entry.instrumental) ||
                (entry.vocals[0] != '\0' && !valid_asset_path(entry.vocals)))
                return 0;
            catalog->entries[catalog->count++] = entry;
        }
        pos = end;
        while (pos < length && text[pos] != '\n') ++pos;
        if (pos < length) ++pos;
    }
    return catalog->count > 0;
}

int icx360_catalog_load(ICX360_Catalog *catalog, const char *library,
                        const char *manifest_path)
{
    FILE *file;
    long size;
    char *buffer;
    size_t read_count;
    int ok;
    if (catalog == NULL || manifest_path == NULL) return 0;
    file = icx360_asset_open(library, manifest_path, "rb");
    if (file == NULL) return 0;
    if (fseek(file, 0, SEEK_END) != 0) { fclose(file); return 0; }
    size = ftell(file);
    if (size <= 0 || (unsigned long)size > CATALOG_FILE_LIMIT ||
        fseek(file, 0, SEEK_SET) != 0) { fclose(file); return 0; }
    buffer = malloc((size_t)size + 1u);
    if (buffer == NULL) { fclose(file); return 0; }
    read_count = fread(buffer, 1, (size_t)size, file);
    fclose(file);
    if (read_count != (size_t)size) { free(buffer); return 0; }
    buffer[read_count] = '\0';
    ok = icx360_catalog_parse(catalog, buffer, read_count);
    free(buffer);
    return ok;
}

void icx360_catalog_move(ICX360_Catalog *catalog, int direction)
{
    if (catalog == NULL || catalog->count == 0 || direction == 0) return;
    if (direction < 0)
        catalog->selected = catalog->selected == 0 ? catalog->count - 1 : catalog->selected - 1;
    else
        catalog->selected = (catalog->selected + 1) % catalog->count;
}

const ICX360_CatalogEntry *icx360_catalog_selected(const ICX360_Catalog *catalog)
{
    if (catalog == NULL || catalog->count == 0 || catalog->selected >= catalog->count)
        return NULL;
    return &catalog->entries[catalog->selected];
}
