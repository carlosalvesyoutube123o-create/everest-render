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

void icx360_battle_update(
    ICX360_Battle *battle, const ICX360_Rhythm *rhythm, uint32_t elapsed_ms)
{
    if (battle == NULL || rhythm == NULL) return;

    battle->vocals_mute_ms = tick_down(battle->vocals_mute_ms, elapsed_ms);
    battle->flash_ms = tick_down(battle->flash_ms, elapsed_ms);
    battle->burn_ms = tick_down(battle->burn_ms, elapsed_ms);
    battle->hazard_flash_ms = tick_down(battle->hazard_flash_ms, elapsed_ms);
    battle->parry_flash_ms = tick_down(battle->parry_flash_ms, elapsed_ms);

    /* A reset rhythm restarts its serial; resync instead of missing events. */
    if (rhythm->mechanic_event_serial < battle->seen_event_serial)
        battle->seen_event_serial = 0;
    if (rhythm->mechanic_event_serial != battle->seen_event_serial) {
        battle->seen_event_serial = rhythm->mechanic_event_serial;
        switch (rhythm->last_mechanic_event) {
        case ICX360_MECHANIC_INK:
            if (rhythm->last_mechanic_was_hit) {
                if (battle->ink_level < ICX360_INK_MAX) ++battle->ink_level;
                battle->vocals_mute_ms = ICX360_INK_VOCALS_MUTE_MS;
            }
            break;
        case ICX360_MECHANIC_PARRY:
            if (rhythm->last_mechanic_was_hit) {
                if (battle->cards < ICX360_CARD_MAX) ++battle->cards;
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
    battle->ink_overlay = (float)battle->ink_level / (float)ICX360_INK_MAX;
}

float icx360_battle_vocals_gain(const ICX360_Battle *battle)
{
    return battle != NULL && battle->vocals_mute_ms > 0 ? 0.0f : 1.0f;
}

int icx360_battle_spend_card(ICX360_Battle *battle)
{
    if (battle == NULL || battle->cards == 0) return 0;
    --battle->cards;
    return 1;
}
