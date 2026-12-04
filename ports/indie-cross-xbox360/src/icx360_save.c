#include "icx360_save.h"

#include <stdio.h>
#include <string.h>

#define MAGIC 0x53584349u /* "ICXS" little-endian */
#define VERSION 1u
#define ENTRY_BYTES (ICX360_SAVE_KEY_MAX + 4 + 1)
#define FIXED_PAYLOAD_BYTES (1 + 3 + 3 + 3 + 8 + 4)

static uint32_t crc32(const uint8_t *data, size_t size)
{
    uint32_t crc = 0xFFFFFFFFu;
    for (size_t i = 0; i < size; ++i) {
        crc ^= data[i];
        for (int bit = 0; bit < 8; ++bit)
            crc = (crc >> 1) ^ (0xEDB88320u & (uint32_t)-(int32_t)(crc & 1u));
    }
    return ~crc;
}

int icx360_save_parse_chart_path(
    const char *chart_path, char *song_id, size_t capacity,
    ICX360_Difficulty *difficulty)
{
    const char *slash, *folder, *base, *dot;
    size_t n, base_len;
    if (chart_path == NULL || song_id == NULL || difficulty == NULL || capacity == 0)
        return 0;
    slash = strrchr(chart_path, '/');
    if (slash == NULL || slash == chart_path) return 0;
    folder = slash;
    while (folder > chart_path && folder[-1] != '/') --folder;
    n = (size_t)(slash - folder);
    if (n == 0 || n >= capacity) return 0;
    memcpy(song_id, folder, n);
    song_id[n] = '\0';
    base = slash + 1;
    dot = strrchr(base, '.');
    base_len = dot != NULL ? (size_t)(dot - base) : strlen(base);
    *difficulty = ICX360_DIFFICULTY_NORMAL;
    if (base_len > 5 && memcmp(base + base_len - 5, "-easy", 5) == 0)
        *difficulty = ICX360_DIFFICULTY_EASY;
    else if (base_len > 5 && memcmp(base + base_len - 5, "-hard", 5) == 0)
        *difficulty = ICX360_DIFFICULTY_HARD;
    return 1;
}

void icx360_save_defaults(ICX360_Save *save)
{
    if (save == NULL) return;
    memset(save, 0, sizeof(*save));
    /* KadeEngineData: everything starts locked; mechanic type 1 (penalty). */
    for (unsigned i = 0; i < ICX360_SAVE_FREEPLAY_SLOTS; ++i)
        save->freeplay_locked[i] = 1;
    for (unsigned i = 0; i < ICX360_SAVE_SECRET_CHARS; ++i)
        save->secret_chars_locked[i] = 1;
    save->hazard_mode = ICX360_HAZARD_PENALTY;
}

static int save_id_valid(const char *id)
{
    size_t n = 0;
    if (id == NULL || id[0] == '\\0' || id[0] == '-') return 0;
    for (; id[n] != '\\0'; ++n) {
        const char ch = id[n];
        if (n >= ICX360_SAVE_KEY_MAX - 6 ||
            !((ch >= 'a' && ch <= 'z') || (ch >= '0' && ch <= '9') || ch == '-'))
            return 0;
        if (ch == '-' && id[n + 1] == '\\0') return 0;
    }
    return n > 0;
}

static int save_key_valid(const char *key)
{
    size_t n = 0;
    if (key == NULL || key[0] == '\\0' || key[0] == '-') return 0;
    for (; key[n] != '\\0'; ++n) {
        const char ch = key[n];
        if (n >= ICX360_SAVE_KEY_MAX - 1 ||
            !((ch >= 'a' && ch <= 'z') || (ch >= '0' && ch <= '9') || ch == '-'))
            return 0;
        if (ch == '-' && key[n + 1] == '\\0') return 0;
    }
    return n > 0;
}

int icx360_save_format_key(
    char *out, size_t capacity, const char *song_id, ICX360_Difficulty difficulty)
{
    const char *suffix;
    int n;
    if (out == NULL || !save_id_valid(song_id) || difficulty < ICX360_DIFFICULTY_EASY ||
        difficulty > ICX360_DIFFICULTY_HARD)
        return 0;
    suffix = difficulty == ICX360_DIFFICULTY_EASY ? "-easy" :
        difficulty == ICX360_DIFFICULTY_HARD ? "-hard" : "";
    n =
        snprintf(out, capacity, "%s%s", song_id, suffix);
    return n >= 0 && (size_t)n < capacity;
}

static ICX360_SaveEntry *find_entry(
    const ICX360_Save *save, const char *key)
{
    for (uint32_t i = 0; i < save->entry_count; ++i)
        if (strcmp(save->entries[i].key, key) == 0)
            return (ICX360_SaveEntry *)&save->entries[i];
    return NULL;
}

int32_t icx360_save_get_score(
    const ICX360_Save *save, const char *song_id, ICX360_Difficulty difficulty)
{
    char key[ICX360_SAVE_KEY_MAX];
    const ICX360_SaveEntry *e;
    if (save == NULL || !icx360_save_format_key(key, sizeof(key), song_id, difficulty))
        return 0;
    e = find_entry(save, key);
    return e != NULL ? e->score : 0;
}

int icx360_save_get_combo_rank(
    const ICX360_Save *save, const char *song_id, ICX360_Difficulty difficulty)
{
    char key[ICX360_SAVE_KEY_MAX];
    const ICX360_SaveEntry *e;
    if (save == NULL || !icx360_save_format_key(key, sizeof(key), song_id, difficulty))
        return 0;
    e = find_entry(save, key);
    return e != NULL ? e->combo_rank : 0;
}

int icx360_save_record_song(
    ICX360_Save *save, const char *song_id, ICX360_Difficulty difficulty,
    int32_t score, int combo_rank, int botplay)
{
    char key[ICX360_SAVE_KEY_MAX];
    ICX360_SaveEntry *e;
    int improved = 0;
    if (save == NULL || botplay || score < 0 ||
        !icx360_save_format_key(key, sizeof(key), song_id, difficulty))
        return 0;
    if (combo_rank < 0) combo_rank = 0;
    if (combo_rank > 4) combo_rank = 4;
    e = find_entry(save, key);
    if (e == NULL) {
        if (save->entry_count >= ICX360_SAVE_MAX_ENTRIES) return 0;
        e = &save->entries[save->entry_count++];
        memset(e, 0, sizeof(*e));
        memcpy(e->key, key, strlen(key) + 1);
        e->score = score;
        e->combo_rank = (uint8_t)combo_rank;
        return 1;
    }
    if (score > e->score) { e->score = score; improved = 1; }
    if (combo_rank > e->combo_rank) { e->combo_rank = (uint8_t)combo_rank; improved = 1; }
    return improved;
}

void icx360_save_on_song_start(
    ICX360_Save *save, const char *song_id, const char *opponent_id)
{
    static const struct { const char *id; int slot; } opponents[] = {
        { "devilFull", 0 }, { "sammy", 3 }, { "bendyDA", 4 },
        { "cupheadNightmare", 5 }, { "sansNightmare", 6 }, { "bendyNightmare", 7 }
    };
    if (save == NULL) return;
    if (opponent_id != NULL)
        for (size_t i = 0; i < sizeof(opponents) / sizeof(opponents[0]); ++i)
            if (strcmp(opponent_id, opponents[i].id) == 0)
                save->secret_chars_locked[opponents[i].slot] = 0;
    if (song_id != NULL) {
        if (strcmp(song_id, "bad-to-the-bone") == 0) save->secret_chars_locked[1] = 0;
        if (strcmp(song_id, "bonedoggle") == 0) save->secret_chars_locked[2] = 0;
    }
    icx360_save_refresh_unlocks(save);
}

void icx360_save_refresh_unlocks(ICX360_Save *save)
{
    if (save == NULL) return;
    if (!save->secret_chars_locked[0] && !save->secret_chars_locked[1] &&
        !save->secret_chars_locked[2] && !save->secret_chars_locked[3] &&
        !save->secret_chars_locked[4])
        save->freeplay_locked[2] = 0;
}

void icx360_save_on_song_complete(
    ICX360_Save *save, const char *song_id, ICX360_Difficulty difficulty)
{
    int week = -1;
    if (save == NULL || song_id == NULL) return;
    if (strcmp(song_id, "knockout") == 0) week = 0;
    else if (strcmp(song_id, "burning-in-hell") == 0 ||
             strcmp(song_id, "final-stretch") == 0) week = 1;
    else if (strcmp(song_id, "nightmare-run") == 0) week = 2;
    else if (strcmp(song_id, "last-reel") == 0 &&
             difficulty != ICX360_DIFFICULTY_HARD) week = 2;
    if (week < 0) return;
    save->weeks_beat[week] = 1;
    save->freeplay_locked[0] = 0;
    save->freeplay_locked[1] = 0;
    if (difficulty == ICX360_DIFFICULTY_HARD)
        save->weeks_beat_hard[week] = 1;
}

static int save_values_valid(const ICX360_Save *save)
{
    if (save == NULL || save->entry_count > ICX360_SAVE_MAX_ENTRIES ||
        save->hazard_mode > ICX360_HAZARD_DISABLED)
        return 0;
    for (size_t i = 0; i < ICX360_SAVE_WEEKS; ++i)
        if (save->weeks_beat[i] > 1 || save->weeks_beat_hard[i] > 1)
            return 0;
    for (size_t i = 0; i < ICX360_SAVE_FREEPLAY_SLOTS; ++i)
        if (save->freeplay_locked[i] > 1)
            return 0;
    for (size_t i = 0; i < ICX360_SAVE_SECRET_CHARS; ++i)
        if (save->secret_chars_locked[i] > 1)
            return 0;
    for (uint32_t i = 0; i < save->entry_count; ++i) {
        const ICX360_SaveEntry *entry = &save->entries[i];
        if (entry->key[0] == '\0' ||
            memchr(entry->key, '\0', sizeof(entry->key)) == NULL ||
            entry->score < 0 || entry->combo_rank > 4)
            return 0;
        for (uint32_t j = 0; j < i; ++j)
            if (strcmp(entry->key, save->entries[j].key) == 0)
                return 0;
    }
    return 1;
}

static void put32(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8);
    p[2] = (uint8_t)(v >> 16); p[3] = (uint8_t)(v >> 24);
}

static uint32_t get32(const uint8_t *p)
{
    return (uint32_t)p[0] | (uint32_t)p[1] << 8 |
           (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
}

size_t icx360_save_serialize(const ICX360_Save *save, uint8_t *out, size_t capacity)
{
    size_t payload, total;
    uint8_t *p;
    if (out == NULL || !save_values_valid(save)) return 0;
    payload = FIXED_PAYLOAD_BYTES + (size_t)save->entry_count * ENTRY_BYTES;
    total = 12 + payload + 4;
    if (total > capacity) return 0;
    put32(out, MAGIC);
    put32(out + 4, VERSION);
    put32(out + 8, (uint32_t)payload);
    p = out + 12;
    *p++ = save->hazard_mode;
    memcpy(p, save->weeks_beat, 3); p += 3;
    memcpy(p, save->weeks_beat_hard, 3); p += 3;
    memcpy(p, save->freeplay_locked, 3); p += 3;
    memcpy(p, save->secret_chars_locked, 8); p += 8;
    put32(p, save->entry_count); p += 4;
    for (uint32_t i = 0; i < save->entry_count; ++i) {
        memset(p, 0, ICX360_SAVE_KEY_MAX);
        for (size_t k = 0; k + 1 < ICX360_SAVE_KEY_MAX && save->entries[i].key[k]; ++k)
            p[k] = (uint8_t)save->entries[i].key[k];
        p += ICX360_SAVE_KEY_MAX;
        put32(p, (uint32_t)save->entries[i].score); p += 4;
        *p++ = save->entries[i].combo_rank;
    }
    put32(p, crc32(out + 12, payload));
    return total;
}

int icx360_save_deserialize(ICX360_Save *save, const uint8_t *data, size_t size)
{
    uint32_t payload, count;
    const uint8_t *p;
    ICX360_Save loaded;
    if (save == NULL) return 0;
    icx360_save_defaults(save);
    if (data == NULL || size < 12 + FIXED_PAYLOAD_BYTES + 4) return 0;
    if (get32(data) != MAGIC || get32(data + 4) != VERSION) return 0;
    payload = get32(data + 8);
    if (payload < FIXED_PAYLOAD_BYTES || (size_t)payload + 16 != size) return 0;
    if (crc32(data + 12, payload) != get32(data + 12 + payload)) return 0;
    icx360_save_defaults(&loaded);
    p = data + 12;
    loaded.hazard_mode = *p++;
    if (loaded.hazard_mode > ICX360_HAZARD_DISABLED) return 0;
    memcpy(loaded.weeks_beat, p, 3); p += 3;
    memcpy(loaded.weeks_beat_hard, p, 3); p += 3;
    memcpy(loaded.freeplay_locked, p, 3); p += 3;
    memcpy(loaded.secret_chars_locked, p, 8); p += 8;
    count = get32(p); p += 4;
    if (count > ICX360_SAVE_MAX_ENTRIES ||
        payload != FIXED_PAYLOAD_BYTES + (uint32_t)count * ENTRY_BYTES) return 0;
    for (uint32_t i = 0; i < count; ++i) {
        ICX360_SaveEntry *e = &loaded.entries[i];
        memcpy(e->key, p, ICX360_SAVE_KEY_MAX);
        e->key[ICX360_SAVE_KEY_MAX - 1] = '\0';
        p += ICX360_SAVE_KEY_MAX;
        e->score = (int32_t)get32(p); p += 4;
        e->combo_rank = *p++;
        if (e->combo_rank > 4) return 0;
    }
    loaded.entry_count = count;
    if (!save_values_valid(&loaded)) return 0;
    *save = loaded;
    return 1;
}

int icx360_save_write_file(const ICX360_Save *save, const char *path)
{
    uint8_t blob[ICX360_SAVE_BLOB_MAX];
    char tmp[512], backup[512];
    size_t n;
    FILE *file;
    int had_previous = 0;

    if (save == NULL || path == NULL ||
        snprintf(tmp, sizeof(tmp), "%s.tmp", path) >= (int)sizeof(tmp) ||
        snprintf(backup, sizeof(backup), "%s.bak", path) >= (int)sizeof(backup))
        return 0;
    n = icx360_save_serialize(save, blob, sizeof(blob));
    if (n == 0) return 0;

    /* Never touch the last good profile until the replacement is complete. */
    file = fopen(tmp, "wb");
    if (file == NULL) return 0;
    if (fwrite(blob, 1, n, file) != n || fflush(file) != 0) {
        fclose(file);
        remove(tmp);
        return 0;
    }
    if (fclose(file) != 0) {
        remove(tmp);
        return 0;
    }

    file = fopen(path, "rb");
    if (file != NULL) {
        fclose(file);
        had_previous = 1;
        (void)remove(backup);
        if (rename(path, backup) != 0) {
            remove(tmp);
            return 0;
        }
    }

    if (rename(tmp, path) != 0) {
        /* Restore the old profile if installing the new one fails. */
        if (had_previous)
            (void)rename(backup, path);
        remove(tmp);
        return 0;
    }
    if (had_previous)
        (void)remove(backup);
    return 1;
}

int icx360_save_read_file(ICX360_Save *save, const char *path)
{
    uint8_t blob[ICX360_SAVE_BLOB_MAX];
    char backup[512];
    size_t n;
    FILE *file;

    if (save == NULL || path == NULL ||
        snprintf(backup, sizeof(backup), "%s.bak", path) >= (int)sizeof(backup))
        return 0;
    icx360_save_defaults(save);

    file = fopen(path, "rb");
    if (file != NULL) {
        n = fread(blob, 1, sizeof(blob), file);
        fclose(file);
        if (icx360_save_deserialize(save, blob, n))
            return 1;
    }

    /* Recover the previous committed profile after interruption mid-replace. */
    icx360_save_defaults(save);
    file = fopen(backup, "rb");
    if (file == NULL) return 0;
    n = fread(blob, 1, sizeof(blob), file);
    fclose(file);
    if (icx360_save_deserialize(save, blob, n))
        return 1;
    icx360_save_defaults(save);
    return 0;
}
