#include "icx360_battle.h"

#include <string.h>

void icx360_battle_reset(ICX360_Battle *battle)
{
    if (battle != NULL) memset(battle, 0, sizeof(*battle));
}

static int32_t tick_down(int32_t value, uint32_t elapsed_ms)
{
    if (value <= 0) return 0;
    return (int64_t)value > (int64_t)elapsed_ms ? value - (int32_t)elapsed_ms : 0;
}

/* Opacity after the Nth ink hit: 0.3, 0.5, 0.7, 0.8, then 1.0 (source table
   for mechanic mode 1; the lethal mode keeps the overlay fully opaque). */
static float ink_alpha(const ICX360_Rhythm *rhythm)
{
    static const float table[ICX360_INK_DEATH_PROGRESS + 1] =
        { 0.0f, 0.3f, 0.5f, 0.7f, 0.8f, 1.0f };
    float alpha;
    if (rhythm->ink_progress == 0) return 0.0f;
    alpha = rhythm->hazard_mode == ICX360_HAZARD_LETHAL ? 1.0f :
        table[rhythm->ink_progress > ICX360_INK_DEATH_PROGRESS ?
              ICX360_INK_DEATH_PROGRESS : rhythm->ink_progress];
    /* 2 s hold, then a 1.2 s fade-out, after which inkProg resets. */
    if (rhythm->ink_timer_ms > ICX360_INK_FADE_START_MS) {
        const float t = (float)(rhythm->ink_timer_ms - ICX360_INK_FADE_START_MS) /
            (float)(ICX360_INK_RESET_MS - ICX360_INK_FADE_START_MS);
        alpha *= t >= 1.0f ? 0.0f : 1.0f - t;
    }
    return alpha;
}

void icx360_battle_update(
    ICX360_Battle *battle, ICX360_Rhythm *rhythm, uint32_t elapsed_ms)
{
    if (battle == NULL || rhythm == NULL) return;

    battle->flash_ms = tick_down(battle->flash_ms, elapsed_ms);
    battle->burn_ms = tick_down(battle->burn_ms, elapsed_ms);
    battle->hazard_flash_ms = tick_down(battle->hazard_flash_ms, elapsed_ms);
    battle->parry_flash_ms = tick_down(battle->parry_flash_ms, elapsed_ms);

    /* Cuphead's source meter gains 1.75 for each sick on these songs only. */
    if (rhythm->sicks < (int32_t)battle->seen_sicks)
        battle->seen_sicks = 0;
    if (rhythm->sicks > (int32_t)battle->seen_sicks) {
        uint32_t gained = (uint32_t)(rhythm->sicks - (int32_t)battle->seen_sicks);
        battle->seen_sicks = (uint32_t)rhythm->sicks;
        if (rhythm->card_gain_enabled && battle->cards == 0) {
            uint64_t meter = (uint64_t)battle->card_meter_milli +
                (uint64_t)gained * 1750u;
            battle->card_meter_milli = meter >= 200000u ? 200000u : (uint32_t)meter;
            if (battle->card_meter_milli >= 200000u) {
                battle->cards = ICX360_CARD_MAX;
                battle->card_meter_milli = 200000u;
                rhythm->card_ready = 1;
                /* The meter is now one complete attack slot. */
            }
        }
    }

    /* A reset rhythm restarts its serial; resync instead of missing events. */
    if (rhythm->mechanic_event_serial < battle->seen_event_serial)
        battle->seen_event_serial = 0;
    if (rhythm->mechanic_event_serial != battle->seen_event_serial) {
        battle->seen_event_serial = rhythm->mechanic_event_serial;
        switch (rhythm->last_mechanic_event) {
        case ICX360_MECHANIC_PARRY:
            if (rhythm->last_mechanic_was_hit) {
                battle->cards = ICX360_CARD_MAX;
                ++battle->parry_total;
                battle->parry_flash_ms = ICX360_PARRY_FLASH_MS;
            }
            break;
        case ICX360_MECHANIC_FLASH:
            if (!rhythm->last_mechanic_was_hit)
                battle->flash_ms = ICX360_FLASH_MS;
            break;
        case ICX360_MECHANIC_DEVIL_FIRE:
            if (rhythm->last_mechanic_was_hit)
                battle->burn_ms = ICX360_BURN_MS;
            break;
        case ICX360_MECHANIC_HAZARD:
            battle->hazard_flash_ms = ICX360_HAZARD_FLASH_MS;
            break;
        default:
            break;
        }
    }
    battle->ink_overlay = ink_alpha(rhythm);
}

float icx360_battle_vocals_gain(const ICX360_Rhythm *rhythm)
{
    return rhythm != NULL && rhythm->vocals_muted ? 0.0f : 1.0f;
}

int icx360_battle_spend_card(ICX360_Battle *battle, ICX360_Rhythm *rhythm)
{
    if (battle == NULL || battle->cards == 0) return 0;
    battle->cards = 0;
    battle->card_meter_milli = 0;
    if (rhythm != NULL) {
        rhythm->card_ready = 0;
        /* PlayState.useAttackSlot() re-enables healing after the Cuphead hit. */
        rhythm->hold_heal_disabled = 0;
    }
    ++battle->attack_serial;
    return 1;
}
