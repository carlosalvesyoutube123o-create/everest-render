#ifndef ICX360_RHYTHM_H
#define ICX360_RHYTHM_H

#include <stddef.h>
#include <stdint.h>

#define ICX360_RHYTHM_MAX_NOTES 8192

typedef enum {
    ICX360_NOTE_PENDING = 0,
    ICX360_NOTE_HOLDING,
    ICX360_NOTE_HIT,
    ICX360_NOTE_MISSED
} ICX360_NoteState;

typedef enum {
    ICX360_NOTE_NORMAL = 0,
    ICX360_NOTE_HURT,
    ICX360_NOTE_ALT_ANIMATION,
    ICX360_NOTE_NO_ANIMATION
} ICX360_NoteKind;

typedef enum {
    ICX360_NOTE_OWNER_PLAYER = 0,
    ICX360_NOTE_OWNER_OPPONENT,
    ICX360_NOTE_OWNER_PLAYER3
} ICX360_NoteOwner;

/* Source note IDs encoded in the chart lane value (raw / data_jump).
   Names follow the upstream Indie Cross Note.hx type table. */
typedef enum {
    ICX360_SOURCE_NOTE_STANDARD = 0,
    ICX360_SOURCE_NOTE_BLUE_BONES = 1,
    ICX360_SOURCE_NOTE_ORANGE_BONES = 2,
    ICX360_SOURCE_NOTE_INK = 3,
    ICX360_SOURCE_NOTE_DEATH_INK = 4,
    ICX360_SOURCE_NOTE_PARRY = 5,
    ICX360_SOURCE_NOTE_TRICKY = 6,
    ICX360_SOURCE_NOTE_FLASH = 7,
    ICX360_SOURCE_NOTE_NIGHTMARE_RUN = 8,
    ICX360_SOURCE_NOTE_TUNNEL_DEATH = 9,
    ICX360_SOURCE_NOTE_TUNNEL_INK = 10,
    ICX360_SOURCE_NOTE_BLUE_BOUNCE = 11,
    ICX360_SOURCE_NOTE_ORANGE_BOUNCE = 12,
    ICX360_SOURCE_NOTE_DEVIL_FIRE = 13
} ICX360_SourceNoteType;

typedef struct {
    uint32_t time_ms;
    uint32_t sustain_ms;
    uint8_t lane;
    uint8_t owner;
    uint8_t state;
    uint8_t kind;
    uint8_t source_note_type; /* Indie Cross encoded note type (raw note data / data_jump). */
    uint8_t presentation_started; /* Non-player choreography dispatched by the song clock. */
} ICX360_Note;

typedef enum {
    ICX360_MECHANIC_NONE = 0,
    ICX360_MECHANIC_HAZARD,
    ICX360_MECHANIC_INK,
    ICX360_MECHANIC_PARRY,
    ICX360_MECHANIC_TRICKY,
    ICX360_MECHANIC_FLASH,
    ICX360_MECHANIC_DEVIL_FIRE
} ICX360_MechanicEvent;

typedef enum {
    ICX360_JUDGE_NONE = 0,
    ICX360_JUDGE_SICK,
    ICX360_JUDGE_GOOD,
    ICX360_JUDGE_BAD,
    ICX360_JUDGE_MISS
} ICX360_Judgement;

/* Source mechanic-difficulty setting (matrix: lethal in the strictest mode,
   health penalties otherwise, and fully removable in ordinary songs).
   Zero-initialised default is PENALTY. */
typedef enum {
    ICX360_HAZARD_PENALTY = 0,
    ICX360_HAZARD_LETHAL,
    ICX360_HAZARD_DISABLED
} ICX360_HazardMode;

/* Provisional "big hit" health cost in 1/1000 units. The exact original value
   is not yet verified against the target archive. */
#define ICX360_BIG_HIT_HEALTH_MILLI 250

typedef struct {
    ICX360_Note *notes;
    size_t note_count;
    size_t next_note;
    int64_t song_time_ms;
    int32_t score;
    int32_t combo;
    int32_t misses;
    int32_t hits;
    int32_t accuracy_milli;
    int32_t health_milli; /* 0..1000; starts at 500 (50%). */
    uint32_t sick_window_ms;
    uint32_t good_window_ms;
    uint32_t bad_window_ms;
    uint8_t paused;
    uint8_t game_over;
    uint8_t hazard_mode; /* ICX360_HazardMode */
    uint32_t big_hit_serial; /* increments on every hazard penalty */
    ICX360_Judgement last_judgement;
    uint32_t hit_serial;
    uint8_t last_hit_lane;
    uint8_t last_hit_kind;
    uint8_t last_hit_source_type;
    uint32_t miss_serial;
    uint8_t last_miss_lane;
    uint8_t last_miss_kind;
    uint8_t last_miss_source_type;
    /* Source-specific event consumed by character, HUD, audio and stage code. */
    ICX360_MechanicEvent last_mechanic_event;
    uint8_t last_mechanic_source_type;
    uint8_t last_mechanic_was_hit;
    uint32_t mechanic_event_serial;
    uint16_t parry_count;
    uint8_t ink_progress;
} ICX360_Rhythm;

int icx360_rhythm_init(
    ICX360_Rhythm *game,
    ICX360_Note *notes,
    size_t note_count
);
void icx360_rhythm_update_input(
    ICX360_Rhythm *game,
    uint32_t elapsed_ms,
    const uint8_t lane_pressed[4],
    const uint8_t lane_held[4]
);
/* Compatibility helper: a pressed lane is treated as held for this update. */
void icx360_rhythm_update(
    ICX360_Rhythm *game,
    uint32_t elapsed_ms,
    const uint8_t lane_pressed[4]
);
void icx360_rhythm_pause(ICX360_Rhythm *game, int paused);
void icx360_rhythm_reset(ICX360_Rhythm *game);
uint32_t icx360_rhythm_remaining(const ICX360_Rhythm *game);

#endif
