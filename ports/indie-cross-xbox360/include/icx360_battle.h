#ifndef ICX360_BATTLE_H
#define ICX360_BATTLE_H

#include "icx360_rhythm.h"

#include <stdint.h>

/* Durations are provisional until compared with the target archive. */
#define ICX360_INK_VOCALS_MUTE_MS 1500
#define ICX360_FLASH_MS 1500
#define ICX360_BURN_MS 1200
#define ICX360_HAZARD_FLASH_MS 300
#define ICX360_PARRY_FLASH_MS 250
#define ICX360_CARD_MAX 5
#define ICX360_INK_MAX 5

/* Presentation/mechanic state derived from rhythm mechanic events: Bendy ink
   overlay and vocal muting, Cuphead card meter and parry flash, flash-note
   sequence, Devil-fire burn and generic hazard hit feedback. Deterministic:
   driven only by the rhythm event serial and elapsed time. */
typedef struct {
    uint32_t seen_event_serial;
    uint8_t ink_level;          /* 0..ICX360_INK_MAX */
    float ink_overlay;          /* 0..1 opacity target for the ink screen */
    int32_t vocals_mute_ms;     /* >0 while vocals are muted by ink */
    int32_t flash_ms;           /* >0 during the flash sequence */
    int32_t burn_ms;            /* >0 while burn feedback plays */
    int32_t hazard_flash_ms;    /* >0 after a hazard contact / orange miss */
    int32_t parry_flash_ms;     /* >0 after a successful parry */
    uint8_t cards;              /* Cuphead cards, 0..ICX360_CARD_MAX */
    uint32_t parry_total;       /* successful parries this song */
} ICX360_Battle;

void icx360_battle_reset(ICX360_Battle *battle);
/* Consume the newest rhythm mechanic event (if any) and advance timers. */
void icx360_battle_update(
    ICX360_Battle *battle, const ICX360_Rhythm *rhythm, uint32_t elapsed_ms);
/* Gain for the vocals voice: 0 while ink mutes it, otherwise 1. */
float icx360_battle_vocals_gain(const ICX360_Battle *battle);
/* Spend one card (super art / EX). Returns 1 when a card was available. */
int icx360_battle_spend_card(ICX360_Battle *battle);

#endif
