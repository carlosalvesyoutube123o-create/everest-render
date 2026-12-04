#ifndef ICX360_DODGE_H
#define ICX360_DODGE_H

#include "icx360_rhythm.h"
#include "icx360_timeline.h"

#include <stdint.h>

/* Scripted dodge attacks, ported from PlayState.dodgeAttackEvent(). */
typedef enum {
    ICX360_DODGE_SANS = 0,  /* press during the alarm window */
    ICX360_DODGE_BLUE,      /* do NOT press: pressing is the penalty */
    ICX360_DODGE_ORANGE,    /* press */
    ICX360_DODGE_SAMMY,     /* axe throw: press */
    ICX360_DODGE_CUPHEAD    /* bullet: press */
} ICX360_DodgeType;

typedef enum {
    ICX360_DODGE_SPECIAL_NONE = 0,
    ICX360_DODGE_SPECIAL_HADOKEN, /* Cuphead default/alt */
    ICX360_DODGE_SPECIAL_ROUNDABOUT,
    ICX360_DODGE_SPECIAL_CHASER,  /* cannot be dodged: -0.1 always */
    ICX360_DODGE_SPECIAL_RB_BACK
} ICX360_DodgeSpecial;

typedef enum {
    ICX360_DODGE_OUTCOME_NONE = 0,
    ICX360_DODGE_OUTCOME_DODGED,
    ICX360_DODGE_OUTCOME_HIT,     /* took damage / died */
    ICX360_DODGE_OUTCOME_AVOIDED, /* blue bone left alone */
    ICX360_DODGE_OUTCOME_BLUE_PRESSED
} ICX360_DodgeOutcome;

#define ICX360_DODGE_DAMAGE_SANS_MILLI 500      /* healthChange(-1.0) */
#define ICX360_DODGE_DAMAGE_HADOKEN_MILLI 700   /* -1.4 */
#define ICX360_DODGE_DAMAGE_ROUNDABOUT_MILLI 300 /* -0.6 */
#define ICX360_DODGE_DAMAGE_CHASER_MILLI 50     /* -0.1 */
#define ICX360_DODGE_CLEAR_AFTER_MS 1000        /* isDodgeEvent timer */

typedef struct {
    uint8_t active;       /* isDodgeEvent */
    uint8_t can_press;
    uint8_t pressed;
    uint8_t hud_enabled;  /* dodgeHud visible (script can switch it off) */
    uint8_t can_pause;
    uint8_t mug_can_hit;  /* Knockout: Mugman on stage makes hadoken lethal */
    uint8_t type;         /* ICX360_DodgeType */
    uint8_t special;      /* ICX360_DodgeSpecial */
    int32_t resolve_in_ms;  /* -1 when no resolution is pending */
    int32_t clear_in_ms;    /* -1 when the event is not clearing */
    uint32_t dodge_count;   /* dodgeAmt */
    uint32_t outcome_serial;
    uint8_t last_outcome;   /* ICX360_DodgeOutcome */
    uint8_t last_type;
} ICX360_Dodge;

void icx360_dodge_reset(ICX360_Dodge *dodge);
/* Starts a dodge event unless one is running (RB_BACK may interrupt) or the
   mechanic mode is DISABLED outside Nightmare songs. crochet_ms is the beat
   length in ms. Returns 1
   when the event started. */
int icx360_dodge_trigger(
    ICX360_Dodge *dodge, const ICX360_Rhythm *rhythm,
    ICX360_DodgeType type, ICX360_DodgeSpecial special, float crochet_ms);
/* Dodge button edge. Blue prompts punish the press immediately. */
void icx360_dodge_press(ICX360_Dodge *dodge, ICX360_Rhythm *rhythm);
/* Advance timers and resolve the pending event. */
void icx360_dodge_update(
    ICX360_Dodge *dodge, ICX360_Rhythm *rhythm, uint32_t elapsed_ms);
/* Drive the dodge system from scripted timeline events ("Dodge", "Dodge HUD").
   cursor is the index of the first undispatched event. */
void icx360_dodge_dispatch_events(
    ICX360_Dodge *dodge, ICX360_Rhythm *rhythm, const ICX360_Timeline *timeline,
    size_t *cursor, int64_t song_time_ms);

#endif
