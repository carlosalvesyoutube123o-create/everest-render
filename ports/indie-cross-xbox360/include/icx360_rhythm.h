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
    uint16_t hold_ticks;      /* Sustain pieces already credited (heal ticks). */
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
    ICX360_JUDGE_MISS,
    ICX360_JUDGE_SHIT /* appended: keeps existing enum values stable */
} ICX360_Judgement;

/* Source mechanicType (PlayState.hx): 0 = lethal hazards, 1 = health
   penalties (default), 2 = mechanics disabled (special notes removed or
   converted to normal notes outside Nightmare songs). The zero-initialised
   default here is PENALTY, so the enum order differs from the source ints. */
typedef enum {
    ICX360_HAZARD_PENALTY = 0,
    ICX360_HAZARD_LETHAL,
    ICX360_HAZARD_DISABLED
} ICX360_HazardMode;

/* Health is stored in 1/1000 units. The source uses 0..2, so one source unit
   is 500 milli. Values below are the source constants converted. */
#define ICX360_BIG_HIT_HEALTH_MILLI 400     /* bigHit(): -0.8 */
#define ICX360_FIRE_HEALTH_MILLI 200        /* Devil fire: -0.4 */
#define ICX360_MISS_HEALTH_MILLI 80         /* late normal note: -0.1 + -0.06 */
#define ICX360_SHIT_HEALTH_MILLI 100        /* "shit" rating: -0.2 */
#define ICX360_BAD_HEALTH_MILLI 30          /* "bad" rating: -0.06 */
#define ICX360_HOLD_DROP_HEALTH_MILLI 100   /* dropped sustain: -0.2 */
#define ICX360_HOLD_TICK_HEAL_MICRO 7500    /* sustain piece: +0.015 source = 7.5 milli */
#define ICX360_INK_FADE_START_MS 2000       /* ink timer before fade */
#define ICX360_INK_RESET_MS 3200            /* + 1.2 s fade, then inkProg = 0 */
#define ICX360_INK_DEATH_PROGRESS 5         /* a hit at progress > 4 kills */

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
    uint32_t shit_window_ms; /* outer hit window and tooLate boundary (166 ms) */
    uint32_t hold_tick_ms;  /* one sustain piece (stepCrochet); 0 disables heal ticks */
    uint8_t hold_heal_disabled; /* source canheal == false; zero-init keeps healing on */
    uint32_t hold_heal_micro; /* sub-milli remainder of hold heal */
    uint8_t paused;
    uint8_t game_over;
    uint8_t hazard_mode; /* ICX360_HazardMode */
    uint8_t kr_enabled;     /* Sans hall stage: karma buffer before death */
    int64_t kr_micro;       /* karma in 1/1,000,000 health-range units (milli*1000) */
    uint8_t nightmare_song; /* Nightmare songs keep mechanics even when disabled */
    uint8_t vocals_muted;   /* set by ink/big hits/misses, cleared by the next hit */
    uint8_t card_ready;     /* Cuphead meter full (cardfloat >= 200) */
    uint8_t card_gain_enabled; /* Sick-note card gain for Cuphead songs. */
    uint32_t ink_timer_ms;  /* time since the last ink hit */
    int32_t accuracy_points; /* sick 1000, good 750, bad 500 */
    int32_t sicks, goods, bads, shits; /* rating counters for the combo rank */
    uint32_t big_hit_serial; /* increments on every hazard penalty */
    ICX360_Judgement last_judgement;
    uint32_t judgement_timer_ms; /* transient rating popup lifetime */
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
/* Set the sustain piece length (stepCrochet, ms) used for hold heal ticks. */
void icx360_rhythm_set_hold_tick(ICX360_Rhythm *game, uint32_t step_ms);
uint32_t icx360_rhythm_remaining(const ICX360_Rhythm *game);
/* partyIsOver(): final score x (1.25 - 0.25 * mechanicType): 1.25 in lethal
   mode, 1.0 for penalty mode, 0.75 when mechanics are disabled. */
int32_t icx360_rhythm_final_score(const ICX360_Rhythm *game);
/* Ratings.GenerateLetterRank combo tier: 0 Clear, 1 SDCB, 2 FC, 3 GFC, 4 MFC. */
int icx360_rhythm_combo_rank(const ICX360_Rhythm *game);
/* Scripted damage (dodge attacks): lethal_in_mode0 kills in LETHAL mode like
   playerDie(); otherwise milli health is removed. Honors the hall karma rule. */
void icx360_rhythm_apply_damage(
    ICX360_Rhythm *game, int32_t milli, int lethal_in_mode0);

#endif
