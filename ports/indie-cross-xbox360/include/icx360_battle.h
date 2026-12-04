#ifndef ICX360_BATTLE_H
#define ICX360_BATTLE_H

#include "icx360_rhythm.h"

#include <stdint.h>

/* Durations of the screen flashes are presentation values (not gameplay). */
#define ICX360_FLASH_MS 1500
#define ICX360_BURN_MS 1200
#define ICX360_HAZARD_FLASH_MS 300
#define ICX360_PARRY_FLASH_MS 250
#define ICX360_CARD_MAX 1 /* cardfloat caps at 200 = one attack slot */

/* Presentation state derived from rhythm state and mechanic events: Bendy ink
   overlay (opacity table and fade from PlayState.updateInkProg), vocals mute,
   Cuphead attack slot and parry flash, flash-note sequence, Devil-fire burn
   and hazard feedback. Deterministic: driven by the rhythm and elapsed time. */
typedef struct {
    uint32_t seen_event_serial;
    uint32_t seen_sicks;
    uint32_t card_meter_milli; /* cardfloat x 1000, capped at 200000. */
    float ink_overlay;          /* 0..1 opacity of the ink screen */
    int32_t flash_ms;           /* >0 during the flash sequence */
    int32_t burn_ms;            /* >0 while burn feedback plays */
    int32_t hazard_flash_ms;    /* >0 after a hazard contact / orange miss */
    int32_t parry_flash_ms;     /* >0 after a successful parry */
    uint8_t cards;              /* attack slots available, 0..ICX360_CARD_MAX */
    uint32_t parry_total;       /* successful parries this song */
    uint32_t attack_serial;     /* increments when a charged Cuphead card is used */
} ICX360_Battle;

void icx360_battle_reset(ICX360_Battle *battle);
/* Consume the newest rhythm mechanic event (if any) and advance timers. */
void icx360_battle_update(
    ICX360_Battle *battle, ICX360_Rhythm *rhythm, uint32_t elapsed_ms);
/* Gain for the vocals voice: 0 while the source would have vocals.volume = 0. */
float icx360_battle_vocals_gain(const ICX360_Rhythm *rhythm);
/* useAttackSlot(): spend the parry slot. Returns 1 when it was available. */
int icx360_battle_spend_card(ICX360_Battle *battle, ICX360_Rhythm *rhythm);

#endif
