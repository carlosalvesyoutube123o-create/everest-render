#include "icx360_rhythm.h"

#include <string.h>

/* Rules below follow the public Indie Cross 1.5.0 source (Note.hx and
   PlayState.hx: popUpScore, goodNoteHit, noteMiss, bigHit, updateInkProg).
   Source health is 0..2; here it is 0..1000, so one source unit = 500. */

#define WINDOW_NARROW_MS 33   /* 0.2 * safeZoneOffset(166): types 1,3,4,7,9,10,13 */
#define WINDOW_ORANGE_MS 199  /* 1.2 * safeZoneOffset: type 2 (early side) */
#define TYPE_REMOVED 0xFFu
#define JUDGEMENT_POPUP_MS 700u

static void set_judgement(ICX360_Rhythm *game, ICX360_Judgement judgement)
{
    game->last_judgement = judgement;
    game->judgement_timer_ms = JUDGEMENT_POPUP_MS;
}

static void refresh_next(ICX360_Rhythm *game)
{
    while (game->next_note < game->note_count &&
           (game->notes[game->next_note].state != ICX360_NOTE_PENDING ||
            game->notes[game->next_note].owner != ICX360_NOTE_OWNER_PLAYER))
        ++game->next_note;
}

static void refresh_accuracy(ICX360_Rhythm *game)
{
    int64_t played = (int64_t)game->hits + game->misses;
    int64_t points = game->accuracy_points;
    if (points < 0) points = 0;
    game->accuracy_milli = played == 0 ? 1000 :
        (int32_t)(points / played);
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

    /* Validate the complete chart before mutating caller-owned notes.
       A rejected chart must not leave its earlier notes half-initialised. */
    for (size_t i = 0; i < note_count; ++i) {
        if (notes[i].lane >= 4 ||
            (i != 0 && notes[i].time_ms < notes[i - 1].time_ms))
            return 0;
    }
    for (size_t i = 0; i < note_count; ++i) {
        notes[i].state = ICX360_NOTE_PENDING;
        notes[i].presentation_started = 0;
        notes[i].hold_ticks = 0;
    }

    memset(game, 0, sizeof(*game));
    game->notes = notes;
    game->note_count = note_count;
    game->sick_window_ms = 45;
    game->good_window_ms = 90;
    game->bad_window_ms = 135;
    game->shit_window_ms = 166;
    game->accuracy_milli = 1000;
    game->health_milli = 500;
    game->last_judgement = ICX360_JUDGE_NONE;
    game->last_hit_kind = ICX360_NOTE_NORMAL;
    game->last_miss_kind = ICX360_NOTE_NORMAL;
    game->last_miss_source_type = ICX360_SOURCE_NOTE_STANDARD;
    return 1;
}

/* Type after the mechanic-difficulty setting is applied (Note.hx): with
   mechanics disabled outside Nightmare songs, special notes are removed
   (1,3,4,6,7,9,10,13) or become normal notes (2,5,11,12). */
static uint8_t effective_type(const ICX360_Rhythm *game, const ICX360_Note *note)
{
    const uint8_t type = note->source_note_type;
    if (game->hazard_mode == ICX360_HAZARD_DISABLED && !game->nightmare_song) {
        switch (type) {
        case ICX360_SOURCE_NOTE_BLUE_BONES:
        case ICX360_SOURCE_NOTE_INK:
        case ICX360_SOURCE_NOTE_DEATH_INK:
        case ICX360_SOURCE_NOTE_TRICKY:
        case ICX360_SOURCE_NOTE_FLASH:
        case ICX360_SOURCE_NOTE_TUNNEL_DEATH:
        case ICX360_SOURCE_NOTE_TUNNEL_INK:
        case ICX360_SOURCE_NOTE_DEVIL_FIRE:
            return TYPE_REMOVED;
        case ICX360_SOURCE_NOTE_ORANGE_BONES:
        case ICX360_SOURCE_NOTE_PARRY:
        case ICX360_SOURCE_NOTE_BLUE_BOUNCE:
        case ICX360_SOURCE_NOTE_ORANGE_BOUNCE:
            return ICX360_SOURCE_NOTE_STANDARD;
        default:
            break;
        }
    }
    return type;
}

/* Early-side hit window (Note.hx canBeHit). */
static uint32_t early_window(const ICX360_Rhythm *game, uint8_t type)
{
    switch (type) {
    case ICX360_SOURCE_NOTE_BLUE_BONES:
    case ICX360_SOURCE_NOTE_INK:
    case ICX360_SOURCE_NOTE_DEATH_INK:
    case ICX360_SOURCE_NOTE_FLASH:
    case ICX360_SOURCE_NOTE_TUNNEL_DEATH:
    case ICX360_SOURCE_NOTE_TUNNEL_INK:
    case ICX360_SOURCE_NOTE_DEVIL_FIRE:
        return WINDOW_NARROW_MS;
    case ICX360_SOURCE_NOTE_ORANGE_BONES:
        return WINDOW_ORANGE_MS;
    default:
        return game->shit_window_ms;
    }
}

/* Late-side hit window; every type is also "tooLate" after shit_window_ms. */
static uint32_t late_window(const ICX360_Rhythm *game, uint8_t type)
{
    const uint32_t early = early_window(game, type);
    return early < game->shit_window_ms ? early : game->shit_window_ms;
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
}

/* PlayState.update(): at zero health the hall stage spends karma (kr) first;
   other stages die immediately. Health is left at 2/99 (10 milli) while karma
   remains. */
static void check_death(ICX360_Rhythm *game)
{
    if (game->health_milli > 0) return;
    if (!game->kr_enabled) {
        game->health_milli = 0;
        game->game_over = 1;
        return;
    }
    if (game->kr_micro <= 0) {
        game->health_milli = 0;
        game->game_over = 1;
        return;
    }
    game->kr_micro += (int64_t)game->health_milli * 1000;
    game->health_milli = game->kr_micro > 0 ? 10 : 0;
}

static void clamp_health(ICX360_Rhythm *game)
{
    if (game->health_milli > 1000) game->health_milli = 1000;
    check_death(game);
}

/* kr trails health upward instantly and drains 1/5.5 source health per
   second above it (about 90.9 milli per second). */
static void update_karma(ICX360_Rhythm *game, uint32_t elapsed_ms)
{
    const int64_t health_micro = (int64_t)game->health_milli * 1000;
    if (!game->kr_enabled) return;
    if (game->kr_micro < health_micro) {
        game->kr_micro = health_micro;
    } else if (game->kr_micro > health_micro) {
        game->kr_micro -= (int64_t)elapsed_ms * 909 / 10;
    }
    if (game->kr_micro > 1000000) game->kr_micro = 1000000;
}

void icx360_rhythm_apply_damage(
    ICX360_Rhythm *game, int32_t milli, int lethal_in_mode0)
{
    if (game == NULL) return;
    if (lethal_in_mode0 && game->hazard_mode == ICX360_HAZARD_LETHAL) {
        game->kr_micro = 0; /* playerDie() ignores karma */
        game->health_milli = 0;
        game->game_over = 1;
        return;
    }
    game->health_milli -= milli;
    clamp_health(game);
}

static void record_miss_presentation(ICX360_Rhythm *game, const ICX360_Note *note)
{
    game->last_miss_lane = note->lane;
    game->last_miss_kind = note->kind;
    game->last_miss_source_type = note->source_note_type;
    ++game->miss_serial;
}

/* PlayState.bigHit(): lethal in mechanic mode 0, otherwise -0.8 health. The
   note is consumed, vocals mute, and the miss animation plays, but it is not
   a combo-breaking miss. */
static void big_hit(
    ICX360_Rhythm *game, ICX360_Note *note, int was_hit)
{
    note->state = ICX360_NOTE_HIT;
    ++game->big_hit_serial;
    if (game->hazard_mode == ICX360_HAZARD_LETHAL) {
        game->health_milli = 0;
        game->game_over = 1;
    } else {
        game->health_milli -= ICX360_BIG_HIT_HEALTH_MILLI;
    }
    clamp_health(game);
    game->vocals_muted = 1;
    record_miss_presentation(game, note);
    publish_mechanic_event(game, note, ICX360_MECHANIC_HAZARD, was_hit);
}

static void ink_hit(ICX360_Rhythm *game, ICX360_Note *note)
{
    note->state = ICX360_NOTE_HIT; /* ink notes are consumed without score */
    game->vocals_muted = 1;
    game->ink_timer_ms = 0;
    if (game->ink_progress < ICX360_INK_DEATH_PROGRESS) {
        ++game->ink_progress;
    } else {
        game->health_milli = 0; /* playerDie() ignores the mechanic mode */
        game->game_over = 1;
    }
    publish_mechanic_event(game, note, ICX360_MECHANIC_INK, 1);
}

/* popUpScore + hitGoodNote for a normal-path hit. */
static void normal_hit(
    ICX360_Rhythm *game, ICX360_Note *note, uint32_t delta, int extra_heal)
{
    int32_t heal;
    note->state = note->sustain_ms > 0 ?
        ICX360_NOTE_HOLDING : ICX360_NOTE_HIT;

    if (delta <= game->sick_window_ms) {
        game->score += 350;
        heal = extra_heal ? 100 : 50;
        game->accuracy_points += 1000;
        game->hits++;
        game->sicks++;
        set_judgement(game, ICX360_JUDGE_SICK);
    } else if (delta <= game->good_window_ms) {
        game->score += 200;
        heal = extra_heal ? 40 : 20;
        game->accuracy_points += 750;
        game->hits++;
        game->goods++;
        set_judgement(game, ICX360_JUDGE_GOOD);
    } else if (delta <= game->bad_window_ms) {
        heal = -ICX360_BAD_HEALTH_MILLI;
        game->accuracy_points += 500;
        game->hits++;
        game->bads++;
        set_judgement(game, ICX360_JUDGE_BAD);
    } else {
        /* "shit": -300 score, -0.2 health, counted as a miss. The source
           zeroes the combo and then hitGoodNote adds one, leaving combo 1. */
        game->score -= 300;
        heal = -ICX360_SHIT_HEALTH_MILLI;
        game->misses++;
        game->shits++;
        game->combo = 0;
        set_judgement(game, ICX360_JUDGE_SHIT);
    }
    game->health_milli += heal;
    game->combo++;
    game->vocals_muted = 0;
    clamp_health(game);
    game->last_hit_lane = note->lane;
    game->last_hit_kind = note->kind;
    game->last_hit_source_type = note->source_note_type;
    ++game->hit_serial;
}

/* Psych-style Hurt Notes punish contact instead of awarding a hit. */
static void hurt_hit(ICX360_Rhythm *game, ICX360_Note *note)
{
    note->state = ICX360_NOTE_MISSED;
    game->misses++;
    game->combo = 0;
    game->score -= 50;
    game->health_milli -= 200;
    clamp_health(game);
    set_judgement(game, ICX360_JUDGE_MISS);
    record_miss_presentation(game, note);
}

static void register_hit(ICX360_Rhythm *game, ICX360_Note *note, uint32_t delta)
{
    const uint8_t type = effective_type(game, note);

    if (note->kind == ICX360_NOTE_HURT) {
        hurt_hit(game, note);
        publish_mechanic_event(game, note,
            type == ICX360_SOURCE_NOTE_STANDARD ? ICX360_MECHANIC_NONE :
            ICX360_MECHANIC_HAZARD, 0);
        return;
    }

    switch (type) {
    case ICX360_SOURCE_NOTE_BLUE_BONES:
    case ICX360_SOURCE_NOTE_DEATH_INK:
    case ICX360_SOURCE_NOTE_TUNNEL_DEATH:
    case ICX360_SOURCE_NOTE_BLUE_BOUNCE:
        big_hit(game, note, 1);
        break;
    case ICX360_SOURCE_NOTE_INK:
    case ICX360_SOURCE_NOTE_TUNNEL_INK:
        ink_hit(game, note);
        break;
    case ICX360_SOURCE_NOTE_DEVIL_FIRE:
        note->state = ICX360_NOTE_HIT;
        game->health_milli -= ICX360_FIRE_HEALTH_MILLI;
        clamp_health(game);
        publish_mechanic_event(game, note, ICX360_MECHANIC_DEVIL_FIRE, 1);
        break;
    case ICX360_SOURCE_NOTE_PARRY:
        normal_hit(game, note, delta, 1);
        game->card_ready = 1; /* meterUpdate(): cardfloat += 200 (cap 200) */
        publish_mechanic_event(game, note, ICX360_MECHANIC_PARRY, 1);
        break;
    case ICX360_SOURCE_NOTE_ORANGE_BONES:
    case ICX360_SOURCE_NOTE_ORANGE_BOUNCE:
        normal_hit(game, note, delta, 1);
        break;
    case ICX360_SOURCE_NOTE_TRICKY:
        normal_hit(game, note, delta, 1);
        publish_mechanic_event(game, note, ICX360_MECHANIC_TRICKY, 1);
        break;
    case ICX360_SOURCE_NOTE_FLASH:
        normal_hit(game, note, delta, 0);
        publish_mechanic_event(game, note, ICX360_MECHANIC_FLASH, 1);
        break;
    default:
        normal_hit(game, note, delta, 0);
        break;
    }
}

/* Late note handling per type (PlayState.update). */
static void register_late(ICX360_Rhythm *game, ICX360_Note *note)
{
    const uint8_t type = effective_type(game, note);

    if (note->kind == ICX360_NOTE_HURT) {
        /* Not-a-source type: late Hurt Notes keep the previous behaviour. */
        note->state = ICX360_NOTE_MISSED;
        game->misses++;
        game->combo = 0;
        game->score -= 10;
        game->health_milli -= ICX360_MISS_HEALTH_MILLI;
        clamp_health(game);
        set_judgement(game, ICX360_JUDGE_MISS);
        record_miss_presentation(game, note);
        return;
    }

    switch (type) {
    case ICX360_SOURCE_NOTE_ORANGE_BONES:
    case ICX360_SOURCE_NOTE_ORANGE_BOUNCE:
        big_hit(game, note, 0);
        return;
    case ICX360_SOURCE_NOTE_FLASH:
        note->state = ICX360_NOTE_HIT;
        game->vocals_muted = 1;
        publish_mechanic_event(game, note, ICX360_MECHANIC_FLASH, 0);
        return;
    case ICX360_SOURCE_NOTE_BLUE_BONES:
    case ICX360_SOURCE_NOTE_INK:
    case ICX360_SOURCE_NOTE_DEATH_INK:
    case ICX360_SOURCE_NOTE_PARRY:
    case ICX360_SOURCE_NOTE_TUNNEL_DEATH:
    case ICX360_SOURCE_NOTE_TUNNEL_INK:
    case ICX360_SOURCE_NOTE_DEVIL_FIRE:
        note->state = ICX360_NOTE_HIT; /* despawns with no penalty */
        return;
    default:
        break; /* 0, 6, 8, 11: normal miss */
    }

    note->state = ICX360_NOTE_MISSED;
    game->misses++;
    game->combo = 0;
    game->score -= 10;
    game->health_milli -= ICX360_MISS_HEALTH_MILLI;
    clamp_health(game);
    game->vocals_muted = 1;
    set_judgement(game, ICX360_JUDGE_MISS);
    record_miss_presentation(game, note);
}

static void drop_hold(ICX360_Rhythm *game, ICX360_Note *note)
{
    note->state = ICX360_NOTE_MISSED;
    game->misses++;
    game->health_milli -= ICX360_HOLD_DROP_HEALTH_MILLI;
    clamp_health(game);
    set_judgement(game, ICX360_JUDGE_MISS);
    record_miss_presentation(game, note);
}

/* Source goodNote() credits healthTween(0.015) for every sustain piece held
   (one piece per step). Pieces are credited as the song clock passes them. */
static void credit_hold_ticks(
    ICX360_Rhythm *game, ICX360_Note *note, int64_t end_time)
{
    int64_t reached, due;
    if (game->hold_tick_ms == 0 || game->hold_heal_disabled)
        return;
    reached = (game->song_time_ms < end_time ? game->song_time_ms : end_time)
        - (int64_t)note->time_ms;
    if (reached <= 0)
        return;
    due = reached / (int64_t)game->hold_tick_ms;
    while ((int64_t)note->hold_ticks < due && note->hold_ticks < 0xFFFF) {
        ++note->hold_ticks;
        game->hold_heal_micro += ICX360_HOLD_TICK_HEAL_MICRO;
    }
    if (game->hold_heal_micro >= 1000) {
        game->health_milli += (int32_t)(game->hold_heal_micro / 1000);
        game->hold_heal_micro %= 1000;
        clamp_health(game);
    }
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
        /* A released lane must drop the hold before awarding this frame's
           sustain ticks; otherwise a single release frame grants free heal. */
        if (game->song_time_ms < end_time &&
            (lane_held == NULL || !lane_held[note->lane])) {
            drop_hold(game, note);
            continue;
        }
        credit_hold_ticks(game, note, end_time);
        if (game->song_time_ms >= end_time) {
            note->state = ICX360_NOTE_HIT;
            game->score += 50;
            game->health_milli += 5;
            clamp_health(game);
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
    if (game->judgement_timer_ms > elapsed_ms)
        game->judgement_timer_ms -= elapsed_ms;
    else
        game->judgement_timer_ms = 0;
    update_karma(game, elapsed_ms);
    check_death(game);
    if (game->game_over) return;
    if (game->ink_progress > 0) {
        game->ink_timer_ms += elapsed_ms;
        if (game->ink_timer_ms >= ICX360_INK_RESET_MS)
            game->ink_progress = 0; /* inkProg resets after timer + fade */
    }

    /* Opponent and third-character notes are timed by the song, not judged
       against the local controller; mechanic-disabled specials are removed. */
    for (size_t i = 0; i < game->note_count; ++i) {
        ICX360_Note *note = &game->notes[i];
        if (note->state != ICX360_NOTE_PENDING)
            continue;
        if (note->owner != ICX360_NOTE_OWNER_PLAYER) {
            if (game->song_time_ms >
                (int64_t)note->time_ms + game->bad_window_ms)
                note->state = ICX360_NOTE_HIT;
        } else if (effective_type(game, note) == TYPE_REMOVED) {
            note->state = ICX360_NOTE_HIT;
        }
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
                uint8_t type;
                int64_t difference;
                uint32_t delta;
                if (note->state != ICX360_NOTE_PENDING ||
                    note->owner != ICX360_NOTE_OWNER_PLAYER)
                    continue;
                if (note->time_ms > (uint64_t)game->song_time_ms +
                    WINDOW_ORANGE_MS)
                    break;
                if (note->lane != lane)
                    continue;
                type = effective_type(game, note);
                difference = (int64_t)note->time_ms - game->song_time_ms;
                delta = (uint32_t)(difference < 0 ? -difference : difference);
                if (difference >= 0 ? delta > early_window(game, type) :
                                      delta > late_window(game, type))
                    continue;
                if (delta < best_delta) {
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
            (int64_t)note->time_ms + game->shit_window_ms)
            register_late(game, note);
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
    const uint8_t hazard_mode = game != NULL ? game->hazard_mode : 0;
    const uint8_t nightmare = game != NULL ? game->nightmare_song : 0;
    const uint8_t kr_enabled = game != NULL ? game->kr_enabled : 0;
    const uint32_t hold_tick_ms = game != NULL ? game->hold_tick_ms : 0;
    if (game == NULL || game->notes == NULL)
        return;
    for (size_t i = 0; i < game->note_count; ++i) {
        game->notes[i].state = ICX360_NOTE_PENDING;
        game->notes[i].presentation_started = 0;
        game->notes[i].hold_ticks = 0;
    }
    game->hold_heal_micro = 0;
    game->hold_tick_ms = hold_tick_ms;     /* chart tempo survives a retry */
    game->hold_heal_disabled = 0; /* song scripts reinitialise canheal on every attempt */
    game->next_note = 0;
    game->song_time_ms = 0;
    game->score = 0;
    game->combo = 0;
    game->misses = 0;
    game->hits = 0;
    game->accuracy_milli = 1000;
    game->accuracy_points = 0;
    game->sicks = game->goods = game->bads = game->shits = 0;
    game->health_milli = 500;
    game->paused = 0;
    game->game_over = 0;
    game->hazard_mode = hazard_mode;     /* settings survive a retry */
    game->nightmare_song = nightmare;
    game->kr_enabled = kr_enabled;
    game->big_hit_serial = 0;
    game->vocals_muted = 0;
    game->card_ready = 0;
    game->kr_micro = 0;
    game->ink_timer_ms = 0;
    game->last_judgement = ICX360_JUDGE_NONE;
    game->judgement_timer_ms = 0;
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

int icx360_rhythm_combo_rank(const ICX360_Rhythm *game)
{
    if (game == NULL) return 0;
    if (game->misses == 0 && game->bads == 0 && game->shits == 0)
        return game->goods == 0 ? 4 : 3;
    if (game->misses == 0) return 2;
    if (game->misses < 10) return 1;
    return 0;
}

int32_t icx360_rhythm_final_score(const ICX360_Rhythm *game)
{
    if (game == NULL) return 0;
    switch (game->hazard_mode) {
    case ICX360_HAZARD_LETHAL: return (int32_t)(((int64_t)game->score * 5 +
        (game->score >= 0 ? 2 : -2)) / 4);
    case ICX360_HAZARD_DISABLED: return (int32_t)(((int64_t)game->score * 3 +
        (game->score >= 0 ? 2 : -2)) / 4);
    default: return game->score;
    }
}

void icx360_rhythm_set_hold_tick(ICX360_Rhythm *game, uint32_t step_ms)
{
    if (game != NULL)
        game->hold_tick_ms = step_ms;
}
