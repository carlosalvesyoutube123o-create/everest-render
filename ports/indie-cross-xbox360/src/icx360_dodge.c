#include "icx360_dodge.h"

#include <math.h>
#include <string.h>

void icx360_dodge_reset(ICX360_Dodge *dodge)
{
    if (dodge == NULL) return;
    /* Reset every field deterministically. Session start derives the
       Mugman-specific rule from the newly loaded chart after this call. */
    memset(dodge, 0, sizeof(*dodge));
    dodge->hud_enabled = 1;
    dodge->can_pause = 1;
    dodge->resolve_in_ms = -1;
    dodge->clear_in_ms = -1;
}

static int32_t wait_ms(ICX360_DodgeType type, ICX360_DodgeSpecial special,
                       float crochet_ms)
{
    switch (type) {
    case ICX360_DODGE_SANS:
    case ICX360_DODGE_BLUE:
    case ICX360_DODGE_ORANGE:
        return (int32_t)(crochet_ms * 2.0f + 0.5f); /* crochet / 500 seconds */
    case ICX360_DODGE_SAMMY:
        return 700;
    case ICX360_DODGE_CUPHEAD:
    default:
        switch (special) {
        case ICX360_DODGE_SPECIAL_ROUNDABOUT: return 900; /* 0.4 + 0.5 */
        case ICX360_DODGE_SPECIAL_CHASER: return 2200;
        case ICX360_DODGE_SPECIAL_RB_BACK: return 900;
        default: return 700;
        }
    }
}

int icx360_dodge_trigger(
    ICX360_Dodge *dodge, const ICX360_Rhythm *rhythm,
    ICX360_DodgeType type, ICX360_DodgeSpecial special, float crochet_ms)
{
    if (dodge == NULL || rhythm == NULL ||
        type < ICX360_DODGE_SANS || type > ICX360_DODGE_CUPHEAD ||
        special < ICX360_DODGE_SPECIAL_NONE ||
        special > ICX360_DODGE_SPECIAL_RB_BACK ||
        !isfinite(crochet_ms) || crochet_ms < 1.0f || crochet_ms > 10000.0f)
        return 0;
    if (rhythm->hazard_mode == ICX360_HAZARD_DISABLED &&
        !rhythm->nightmare_song) return 0;
    if (dodge->active && special != ICX360_DODGE_SPECIAL_RB_BACK) return 0;
    /* Cuphead's default and "alt" attacks are both hadoken shots. */
    if (type == ICX360_DODGE_CUPHEAD && special == ICX360_DODGE_SPECIAL_NONE)
        special = ICX360_DODGE_SPECIAL_HADOKEN;

    dodge->active = 1;
    dodge->can_pause = 0;
    dodge->pressed = 0;
    dodge->can_press = 1;
    dodge->type = (uint8_t)type;
    dodge->special = (uint8_t)special;
    dodge->resolve_in_ms = wait_ms(type, special, crochet_ms);
    dodge->clear_in_ms = -1;
    return 1;
}

void icx360_dodge_press(ICX360_Dodge *dodge, ICX360_Rhythm *rhythm)
{
    if (dodge == NULL || rhythm == NULL) return;
    /* HUD visibility is presentation-only; hidden prompts remain playable. */
    if (!dodge->can_press) return;
    ++dodge->dodge_count;
    dodge->pressed = 1;
    dodge->can_press = 0;
    if (dodge->type == ICX360_DODGE_BLUE) {
        /* Moving through a blue bone: lethal in mode 0, otherwise -1.0. */
        icx360_rhythm_apply_damage(
            rhythm, ICX360_DODGE_DAMAGE_SANS_MILLI, 1);
        dodge->last_outcome = ICX360_DODGE_OUTCOME_BLUE_PRESSED;
        dodge->last_type = dodge->type;
        ++dodge->outcome_serial;
    }
}

static void resolve(ICX360_Dodge *dodge, ICX360_Rhythm *rhythm)
{
    const int dodged = dodge->pressed &&
        dodge->special != ICX360_DODGE_SPECIAL_CHASER;
    dodge->last_type = dodge->type;
    dodge->can_press = 0;
    dodge->can_pause = dodge->special != ICX360_DODGE_SPECIAL_ROUNDABOUT;
    dodge->resolve_in_ms = -1;
    dodge->clear_in_ms = ICX360_DODGE_CLEAR_AFTER_MS;

    if (dodged) {
        /* A pressed blue prompt was already punished at press time. */
        dodge->last_outcome = dodge->type == ICX360_DODGE_BLUE ?
            ICX360_DODGE_OUTCOME_BLUE_PRESSED : ICX360_DODGE_OUTCOME_DODGED;
    } else if (dodge->type == ICX360_DODGE_BLUE) {
        dodge->last_outcome = ICX360_DODGE_OUTCOME_AVOIDED;
    } else {
        dodge->last_outcome = ICX360_DODGE_OUTCOME_HIT;
        switch (dodge->special) {
        case ICX360_DODGE_SPECIAL_CHASER:
            icx360_rhythm_apply_damage(
                rhythm, ICX360_DODGE_DAMAGE_CHASER_MILLI, 0);
            break;
        case ICX360_DODGE_SPECIAL_HADOKEN:
            /* Lethal in mode 0, or when Mugman is on stage (Knockout). */
            icx360_rhythm_apply_damage(
                rhythm, ICX360_DODGE_DAMAGE_HADOKEN_MILLI,
                1);
            if (dodge->mug_can_hit) {
                rhythm->health_milli = 0;
                rhythm->game_over = 1;
            }
            break;
        case ICX360_DODGE_SPECIAL_ROUNDABOUT:
        case ICX360_DODGE_SPECIAL_RB_BACK:
            icx360_rhythm_apply_damage(
                rhythm, ICX360_DODGE_DAMAGE_ROUNDABOUT_MILLI, 1);
            break;
        default:
            icx360_rhythm_apply_damage(
                rhythm, ICX360_DODGE_DAMAGE_SANS_MILLI, 1);
            break;
        }
    }
    ++dodge->outcome_serial;
}

void icx360_dodge_update(
    ICX360_Dodge *dodge, ICX360_Rhythm *rhythm, uint32_t elapsed_ms)
{
    if (dodge == NULL || rhythm == NULL || !dodge->active) return;
    if (dodge->resolve_in_ms >= 0) {
        if ((int64_t)elapsed_ms >= dodge->resolve_in_ms) {
            const uint32_t spill = elapsed_ms - (uint32_t)dodge->resolve_in_ms;
            resolve(dodge, rhythm);
            elapsed_ms = spill;
        } else {
            dodge->resolve_in_ms -= (int32_t)elapsed_ms;
            return;
        }
    }
    if (dodge->clear_in_ms >= 0) {
        if ((int64_t)elapsed_ms >= dodge->clear_in_ms) {
            dodge->clear_in_ms = -1;
            dodge->active = 0;
        } else {
            dodge->clear_in_ms -= (int32_t)elapsed_ms;
        }
    }
}

static int type_from_text(const char *text, ICX360_DodgeType *out)
{
    if (strcmp(text, "sans") == 0) *out = ICX360_DODGE_SANS;
    else if (strcmp(text, "blue") == 0) *out = ICX360_DODGE_BLUE;
    else if (strcmp(text, "orange") == 0) *out = ICX360_DODGE_ORANGE;
    else if (strcmp(text, "sammy") == 0) *out = ICX360_DODGE_SAMMY;
    else if (strcmp(text, "cuphead") == 0) *out = ICX360_DODGE_CUPHEAD;
    else return 0;
    return 1;
}

static ICX360_DodgeSpecial special_from_text(const char *text)
{
    if (strcmp(text, "hadoken") == 0 || strcmp(text, "alt") == 0)
        return ICX360_DODGE_SPECIAL_HADOKEN;
    if (strcmp(text, "roundabout") == 0) return ICX360_DODGE_SPECIAL_ROUNDABOUT;
    if (strcmp(text, "chaser") == 0) return ICX360_DODGE_SPECIAL_CHASER;
    if (strcmp(text, "rb_back") == 0) return ICX360_DODGE_SPECIAL_RB_BACK;
    return ICX360_DODGE_SPECIAL_NONE;
}

void icx360_dodge_dispatch_events(
    ICX360_Dodge *dodge, ICX360_Rhythm *rhythm, const ICX360_Timeline *timeline,
    size_t *cursor, int64_t song_time_ms)
{
    if (dodge == NULL || rhythm == NULL || timeline == NULL || cursor == NULL)
        return;
    while (*cursor < timeline->event_count &&
           (int64_t)timeline->events[*cursor].time_ms <= song_time_ms) {
        const ICX360_ChartEvent *e = &timeline->events[(*cursor)++];
        if (strcmp(e->name, "Dodge") == 0) {
            ICX360_DodgeType type;
            if (type_from_text(e->value1, &type)) {
                const float bpm = icx360_timeline_bpm_at(timeline, e->time_ms);
                (void)icx360_dodge_trigger(dodge, rhythm, type,
                    special_from_text(e->value2), 60000.0f / bpm);
            }
        } else if (strcmp(e->name, "Dodge HUD") == 0) {
            dodge->hud_enabled = e->value1[0] != '0';
        }
    }
}
