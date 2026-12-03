#include "icx360_rhythm.h"

#include <string.h>

static void refresh_next(ICX360_Rhythm *game)
{
    while (game->next_note < game->note_count &&
           (game->notes[game->next_note].state != ICX360_NOTE_PENDING ||
            game->notes[game->next_note].owner != ICX360_NOTE_OWNER_PLAYER))
        ++game->next_note;
}

static void refresh_accuracy(ICX360_Rhythm *game)
{
    int64_t possible = (int64_t)game->hits + game->misses;
    int64_t earned = (int64_t)game->hits * 1000;
    game->accuracy_milli = possible == 0 ? 1000 :
        (int32_t)(earned / possible);
}

int icx360_rhythm_init(
    ICX360_Rhythm *game,
    ICX360_Note *notes,
    size_t note_count
)
{
    if (game == NULL || (note_count != 0 && notes == NULL) ||
        note_count > ICX360_RHYTHM_MAX_NOTES)
        return 0;

    for (size_t i = 0; i < note_count; ++i) {
        if (notes[i].lane >= 4)
            return 0;
        notes[i].state = ICX360_NOTE_PENDING;
        notes[i].presentation_started = 0;
        if (i != 0 && notes[i].time_ms < notes[i - 1].time_ms)
            return 0;
    }

    memset(game, 0, sizeof(*game));
    game->notes = notes;
    game->note_count = note_count;
    game->sick_window_ms = 45;
    game->good_window_ms = 90;
    game->bad_window_ms = 135;
    game->accuracy_milli = 1000;
    game->health_milli = 500;
    game->last_judgement = ICX360_JUDGE_NONE;
    game->hit_serial = 0;
    game->last_hit_lane = 0;
    game->last_hit_kind = ICX360_NOTE_NORMAL;
    game->last_hit_source_type = 0;
    game->miss_serial = 0;
    game->last_miss_lane = 0;
    game->last_miss_kind = ICX360_NOTE_NORMAL;
    game->last_miss_source_type = ICX360_SOURCE_NOTE_STANDARD;
    return 1;
}

static void publish_mechanic_event(
    ICX360_Rhythm *game,
    ICX360_Note *note,
    ICX360_MechanicEvent event,
    int was_hit
)
{
    if (event == ICX360_MECHANIC_NONE)
        return;
    game->last_mechanic_event = event;
    game->last_mechanic_source_type = note->source_note_type;
    game->last_mechanic_was_hit = was_hit != 0;
    ++game->mechanic_event_serial;
    if (event == ICX360_MECHANIC_PARRY && was_hit &&
        game->parry_count < UINT16_MAX)
        ++game->parry_count;
    if (event == ICX360_MECHANIC_INK && was_hit &&
        game->ink_progress < 5)
        ++game->ink_progress;
}

static ICX360_MechanicEvent mechanic_on_hit(uint8_t type)
{
    switch (type) {
    case ICX360_SOURCE_NOTE_BLUE_BONES:
    case ICX360_SOURCE_NOTE_DEATH_INK:
    case ICX360_SOURCE_NOTE_TUNNEL_DEATH:
    case ICX360_SOURCE_NOTE_BLUE_BOUNCE:
        return ICX360_MECHANIC_HAZARD;
    case ICX360_SOURCE_NOTE_INK:
    case ICX360_SOURCE_NOTE_TUNNEL_INK:
        return ICX360_MECHANIC_INK;
    case ICX360_SOURCE_NOTE_PARRY:
        return ICX360_MECHANIC_PARRY;
    case ICX360_SOURCE_NOTE_TRICKY:
        return ICX360_MECHANIC_TRICKY;
    case ICX360_SOURCE_NOTE_FLASH:
        return ICX360_MECHANIC_FLASH;
    case ICX360_SOURCE_NOTE_DEVIL_FIRE:
        return ICX360_MECHANIC_DEVIL_FIRE;
    default:
        return ICX360_MECHANIC_NONE;
    }
}

static ICX360_MechanicEvent mechanic_on_miss(uint8_t type)
{
    switch (type) {
    case ICX360_SOURCE_NOTE_ORANGE_BONES:
    case ICX360_SOURCE_NOTE_ORANGE_BOUNCE:
        return ICX360_MECHANIC_HAZARD;
    case ICX360_SOURCE_NOTE_FLASH:
        return ICX360_MECHANIC_FLASH;
    default:
        return ICX360_MECHANIC_NONE;
    }
}

/* Notes the player must NOT touch: contact is the penalty (matrix IDs 1, 4,
   9, 11 and Devil fire 13). */
static int is_avoid_note(uint8_t type)
{
    return type == ICX360_SOURCE_NOTE_BLUE_BONES ||
        type == ICX360_SOURCE_NOTE_DEATH_INK ||
        type == ICX360_SOURCE_NOTE_TUNNEL_DEATH ||
        type == ICX360_SOURCE_NOTE_BLUE_BOUNCE ||
        type == ICX360_SOURCE_NOTE_DEVIL_FIRE;
}

/* Special notes that simply despawn when late: no miss, no combo loss. */
static int is_silent_when_late(uint8_t type)
{
    return is_avoid_note(type) ||
        type == ICX360_SOURCE_NOTE_INK ||
        type == ICX360_SOURCE_NOTE_PARRY ||
        type == ICX360_SOURCE_NOTE_TUNNEL_INK;
}

/* Notes that must be hit; missing them is the big-hit penalty (IDs 2, 12). */
static int is_big_hit_on_miss(uint8_t type)
{
    return type == ICX360_SOURCE_NOTE_ORANGE_BONES ||
        type == ICX360_SOURCE_NOTE_ORANGE_BOUNCE;
}

static void apply_big_hit(ICX360_Rhythm *game)
{
    ++game->big_hit_serial;
    if (game->hazard_mode == ICX360_HAZARD_DISABLED)
        return;
    if (game->hazard_mode == ICX360_HAZARD_LETHAL)
        game->health_milli = 0;
    else
        game->health_milli -= ICX360_BIG_HIT_HEALTH_MILLI;
    if (game->health_milli <= 0) {
        game->health_milli = 0;
        game->game_over = 1;
    }
}

static void register_miss(ICX360_Rhythm *game, ICX360_Note *note)
{
    if (note->kind != ICX360_NOTE_HURT &&
        is_silent_when_late(note->source_note_type)) {
        note->state = ICX360_NOTE_HIT; /* consumed without any penalty */
        return;
    }
    note->state = ICX360_NOTE_MISSED;
    game->misses++;
    game->combo = 0;
    game->score -= 10;
    if (note->kind != ICX360_NOTE_HURT &&
        is_big_hit_on_miss(note->source_note_type)) {
        apply_big_hit(game);
    } else {
        game->health_milli -= 100;
        if (game->health_milli < 0) game->health_milli = 0;
        if (game->health_milli == 0) game->game_over = 1;
    }
    game->last_judgement = ICX360_JUDGE_MISS;
    game->last_miss_lane = note->lane;
    game->last_miss_kind = note->kind;
    game->last_miss_source_type = note->source_note_type;
    ++game->miss_serial;
    publish_mechanic_event(game, note,
        mechanic_on_miss(note->source_note_type), 0);
}

static void register_hit(ICX360_Rhythm *game, ICX360_Note *note, uint32_t delta)
{
    /* Psych-style Hurt Notes punish contact instead of awarding a hit. */
    if (note->kind == ICX360_NOTE_HURT) {
        note->state = ICX360_NOTE_MISSED;
        game->misses++;
        game->combo = 0;
        game->score -= 50;
        game->health_milli -= 200;
        if (game->health_milli < 0) game->health_milli = 0;
        if (game->health_milli == 0) game->game_over = 1;
        game->last_judgement = ICX360_JUDGE_MISS;
        game->last_miss_lane = note->lane;
        game->last_miss_kind = note->kind;
        game->last_miss_source_type = note->source_note_type;
        ++game->miss_serial;
        publish_mechanic_event(game, note,
            mechanic_on_hit(note->source_note_type), 0);
        return;
    }
    /* Contact with an avoid-note is the penalty: it is neither a hit nor a
       miss, and earns no score or combo. */
    if (is_avoid_note(note->source_note_type)) {
        note->state = ICX360_NOTE_HIT;
        apply_big_hit(game);
        publish_mechanic_event(game, note,
            mechanic_on_hit(note->source_note_type), 1);
        return;
    }
    game->health_milli += 20;
    if (game->health_milli > 1000) game->health_milli = 1000;
    note->state = note->sustain_ms > 0 ?
        ICX360_NOTE_HOLDING : ICX360_NOTE_HIT;
    game->hits++;
    game->combo++;
    if (delta <= game->sick_window_ms) {
        game->score += 350;
        game->last_judgement = ICX360_JUDGE_SICK;
    } else if (delta <= game->good_window_ms) {
        game->score += 200;
        game->last_judgement = ICX360_JUDGE_GOOD;
    } else {
        game->score += 50;
        game->last_judgement = ICX360_JUDGE_BAD;
    }
    game->last_hit_lane = note->lane;
    game->last_hit_kind = note->kind;
    game->last_hit_source_type = note->source_note_type;
    ++game->hit_serial;
    publish_mechanic_event(game, note,
        mechanic_on_hit(note->source_note_type), 1);
}

static void update_holds(
    ICX360_Rhythm *game, const uint8_t lane_held[4]
)
{
    for (size_t i = 0; i < game->note_count; ++i) {
        ICX360_Note *note = &game->notes[i];
        int64_t end_time;
        if (note->state != ICX360_NOTE_HOLDING ||
            note->owner != ICX360_NOTE_OWNER_PLAYER)
            continue;
        end_time = (int64_t)note->time_ms + note->sustain_ms;
        if (game->song_time_ms >= end_time) {
            note->state = ICX360_NOTE_HIT;
            game->score += 50;
            game->health_milli += 5;
            if (game->health_milli > 1000) game->health_milli = 1000;
        } else if (lane_held == NULL || !lane_held[note->lane]) {
            register_miss(game, note);
        }
    }
}

void icx360_rhythm_update_input(
    ICX360_Rhythm *game,
    uint32_t elapsed_ms,
    const uint8_t lane_pressed[4],
    const uint8_t lane_held[4]
)
{
    if (game == NULL || game->notes == NULL || game->paused || game->game_over)
        return;

    game->song_time_ms += elapsed_ms;
    /* Opponent and third-character notes are timed by the song, not judged
       against the local controller. Resolve their visual notes on schedule. */
    for (size_t i = 0; i < game->note_count; ++i) {
        ICX360_Note *note = &game->notes[i];
        if (note->owner != ICX360_NOTE_OWNER_PLAYER &&
            note->state == ICX360_NOTE_PENDING &&
            game->song_time_ms > (int64_t)note->time_ms + game->bad_window_ms)
            note->state = ICX360_NOTE_HIT;
    }
    update_holds(game, lane_held);
    if (game->game_over) { refresh_accuracy(game); return; }
    refresh_next(game);

    for (size_t lane = 0; lane < 4; ++lane) {
        ICX360_Note *best = NULL;
        uint32_t best_delta = UINT32_MAX;
        if (lane_pressed != NULL && lane_pressed[lane]) {
            for (size_t i = game->next_note; i < game->note_count; ++i) {
                ICX360_Note *note = &game->notes[i];
                int64_t difference;
                uint32_t delta;
                if (note->state != ICX360_NOTE_PENDING ||
                    note->owner != ICX360_NOTE_OWNER_PLAYER)
                    continue;
                if (note->time_ms > (uint64_t)game->song_time_ms +
                    game->bad_window_ms)
                    break;
                if (note->lane != lane)
                    continue;
                difference = (int64_t)note->time_ms - game->song_time_ms;
                delta = (uint32_t)(difference < 0 ? -difference : difference);
                if (delta <= game->bad_window_ms && delta < best_delta) {
                    best = note;
                    best_delta = delta;
                }
            }
            if (best != NULL)
                register_hit(game, best, best_delta);
            if (game->game_over) break;
        }
    }

    for (size_t i = game->next_note; i < game->note_count; ++i) {
        ICX360_Note *note = &game->notes[i];
        if (note->state != ICX360_NOTE_PENDING ||
            note->owner != ICX360_NOTE_OWNER_PLAYER)
            continue;
        if ((int64_t)game->song_time_ms >
            (int64_t)note->time_ms + game->bad_window_ms)
            register_miss(game, note);
        else
            break;
        if (game->game_over) break;
    }

    refresh_next(game);
    refresh_accuracy(game);
}

void icx360_rhythm_update(
    ICX360_Rhythm *game,
    uint32_t elapsed_ms,
    const uint8_t lane_pressed[4]
)
{
    icx360_rhythm_update_input(game, elapsed_ms, lane_pressed, lane_pressed);
}

void icx360_rhythm_pause(ICX360_Rhythm *game, int paused)
{
    if (game != NULL)
        game->paused = paused != 0;
}

void icx360_rhythm_reset(ICX360_Rhythm *game)
{
    if (game == NULL || game->notes == NULL)
        return;
    for (size_t i = 0; i < game->note_count; ++i) {
        game->notes[i].state = ICX360_NOTE_PENDING;
        game->notes[i].presentation_started = 0;
    }
    game->next_note = 0;
    game->song_time_ms = 0;
    game->score = 0;
    game->combo = 0;
    game->misses = 0;
    game->hits = 0;
    game->accuracy_milli = 1000;
    game->health_milli = 500;
    game->paused = 0;
    game->game_over = 0;
    game->big_hit_serial = 0;
    game->last_judgement = ICX360_JUDGE_NONE;
    game->hit_serial = 0;
    game->last_hit_lane = 0;
    game->last_hit_kind = ICX360_NOTE_NORMAL;
    game->last_hit_source_type = ICX360_SOURCE_NOTE_STANDARD;
    game->miss_serial = 0;
    game->last_miss_lane = 0;
    game->last_miss_kind = ICX360_NOTE_NORMAL;
    game->last_miss_source_type = ICX360_SOURCE_NOTE_STANDARD;
    game->last_mechanic_event = ICX360_MECHANIC_NONE;
    game->last_mechanic_source_type = ICX360_SOURCE_NOTE_STANDARD;
    game->last_mechanic_was_hit = 0;
    game->mechanic_event_serial = 0;
    game->parry_count = 0;
    game->ink_progress = 0;
}

uint32_t icx360_rhythm_remaining(const ICX360_Rhythm *game)
{
    uint32_t remaining = 0;
    if (game == NULL)
        return 0;
    for (size_t i = 0; i < game->note_count; ++i) {
        if (game->notes[i].owner == ICX360_NOTE_OWNER_PLAYER &&
            (game->notes[i].state == ICX360_NOTE_PENDING ||
             game->notes[i].state == ICX360_NOTE_HOLDING))
            ++remaining;
    }
    return remaining;
}
