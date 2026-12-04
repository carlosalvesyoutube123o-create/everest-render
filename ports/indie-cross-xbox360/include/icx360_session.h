#ifndef ICX360_SESSION_H
#define ICX360_SESSION_H

#include "icx360_battle.h"
#include "icx360_dodge.h"
#include "icx360_input.h"
#include "icx360_song.h"

typedef enum {
    ICX360_SESSION_EMPTY = 0,
    ICX360_SESSION_READY,
    ICX360_SESSION_PLAYING,
    ICX360_SESSION_PAUSED,
    ICX360_SESSION_RESULTS,
    ICX360_SESSION_GAME_OVER,
    ICX360_SESSION_ERROR
} ICX360_SessionState;

typedef struct {
    ICX360_Song *song;
    ICX360_AudioMixer *mixer;
    ICX360_SessionState state;
    ICX360_Battle battle;
    int64_t last_battle_time_ms;
    ICX360_Dodge dodge;
    size_t dodge_cursor;     /* first dodge event not yet dispatched */
    size_t script_cursor;    /* first rhythm-state script event not yet dispatched */
    int64_t last_dodge_time_ms;
} ICX360_Session;

/* Binds an already loaded song to a mixer. */
int icx360_session_init(ICX360_Session *session,
                        ICX360_Song *song, ICX360_AudioMixer *mixer);
int icx360_session_start(ICX360_Session *session);
void icx360_session_update(ICX360_Session *session, const ICX360_Input *input);
void icx360_session_stop(ICX360_Session *session);

#endif
