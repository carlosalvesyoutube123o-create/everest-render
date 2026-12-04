#ifndef ICX360_SAVE_H
#define ICX360_SAVE_H

#include "icx360_rhythm.h"

#include <stddef.h>
#include <stdint.h>

#define ICX360_SAVE_MAX_ENTRIES 160
#define ICX360_SAVE_KEY_MAX 40
#define ICX360_SAVE_WEEKS 3
#define ICX360_SAVE_FREEPLAY_SLOTS 3
#define ICX360_SAVE_SECRET_CHARS 8
#define ICX360_SAVE_BLOB_MAX 8192

typedef enum {
    ICX360_DIFFICULTY_EASY = 0,
    ICX360_DIFFICULTY_NORMAL = 1,
    ICX360_DIFFICULTY_HARD = 2
} ICX360_Difficulty;

typedef struct {
    char key[ICX360_SAVE_KEY_MAX]; /* Highscore.formatSong(): song[-easy|-hard] */
    int32_t score;
    uint8_t combo_rank;            /* 0 Clear .. 4 MFC */
} ICX360_SaveEntry;

/* Mirrors the FlxG.save fields the original game persists (Highscore.hx,
   KadeEngineData.hx): best scores/combos, weeks beaten, freeplay locks, secret
   character unlocks and the mechanic setting. */
typedef struct {
    uint32_t entry_count;
    ICX360_SaveEntry entries[ICX360_SAVE_MAX_ENTRIES];
    uint8_t weeks_beat[ICX360_SAVE_WEEKS];
    uint8_t weeks_beat_hard[ICX360_SAVE_WEEKS];
    uint8_t freeplay_locked[ICX360_SAVE_FREEPLAY_SLOTS];
    uint8_t secret_chars_locked[ICX360_SAVE_SECRET_CHARS];
    uint8_t hazard_mode; /* ICX360_HazardMode */
} ICX360_Save;

void icx360_save_defaults(ICX360_Save *save);
/* Highscore.formatSong(): "bad-time" + HARD -> "bad-time-hard". */
int icx360_save_format_key(
    char *out, size_t capacity, const char *song_id, ICX360_Difficulty difficulty);
int32_t icx360_save_get_score(
    const ICX360_Save *save, const char *song_id, ICX360_Difficulty difficulty);
int icx360_save_get_combo_rank(
    const ICX360_Save *save, const char *song_id, ICX360_Difficulty difficulty);
/* Keeps the best score and best combo separately, like the original. Returns 1
   when a stored value improved. Botplay never saves. */
int icx360_save_record_song(
    ICX360_Save *save, const char *song_id, ICX360_Difficulty difficulty,
    int32_t score, int combo_rank, int botplay);
/* PlayState.create() -> checkHiddenChars(): facing a secret opponent (or
   playing Bad to the Bone / Bonedoggle) unlocks that secret character.
   opponent_id is the chart's player2 (e.g. "devilFull"). */
void icx360_save_on_song_start(
    ICX360_Save *save, const char *song_id, const char *opponent_id);
/* PlayState.endSong(): story weeks beaten and freeplay slots 0/1 unlock. */
void icx360_save_on_song_complete(
    ICX360_Save *save, const char *song_id, ICX360_Difficulty difficulty);
/* MainMenuState: freeplay slot 2 unlocks once secret characters 0..4 are found. */
void icx360_save_refresh_unlocks(ICX360_Save *save);

/* Splits "data/knockout/knockout-hard.json" into the song id ("knockout") and
   difficulty. The folder name is the id. Returns 0 for unusable paths. */
int icx360_save_parse_chart_path(
    const char *chart_path, char *song_id, size_t capacity,
    ICX360_Difficulty *difficulty);

/* Binary profile with magic, version and CRC-32. Returns bytes written/0. */
size_t icx360_save_serialize(const ICX360_Save *save, uint8_t *out, size_t capacity);
/* Returns 1 on success; a corrupt or foreign blob leaves *save at defaults. */
int icx360_save_deserialize(ICX360_Save *save, const uint8_t *data, size_t size);
/* Atomic file helpers: write "<path>.tmp" then rename over path. */
int icx360_save_write_file(const ICX360_Save *save, const char *path);
int icx360_save_read_file(ICX360_Save *save, const char *path);

#endif
