#include "icx360_session.h"

#include <string.h>

int icx360_session_init(
    ICX360_Session *session, ICX360_Song *song, ICX360_AudioMixer *mixer
)
{
    if (session == NULL || song == NULL || mixer == NULL || !song->loaded)
        return 0;
    memset(session, 0, sizeof(*session));
    session->song = song;
    session->mixer = mixer;
    session->state = ICX360_SESSION_READY;
    return 1;
}

int icx360_session_start(ICX360_Session *session)
{
    if (session == NULL || session->song == NULL || session->mixer == NULL ||
        !session->song->loaded)
        return 0;
    if (!icx360_song_start(session->song, session->mixer)) {
        session->state = ICX360_SESSION_ERROR;
        return 0;
    }
    icx360_battle_reset(&session->battle);
    icx360_dodge_reset(&session->dodge);
    session->dodge_cursor = 0;
    session->last_dodge_time_ms = 0;
    session->last_battle_time_ms = 0;
    session->state = ICX360_SESSION_PLAYING;
    return 1;
}

void icx360_session_stop(ICX360_Session *session)
{
    if (session == NULL || session->song == NULL || session->mixer == NULL)
        return;
    icx360_song_unload(session->song, session->mixer);
    session->state = ICX360_SESSION_EMPTY;
}

void icx360_session_update(ICX360_Session *session, const ICX360_Input *input)
{
    if (session == NULL || input == NULL || session->song == NULL ||
        session->mixer == NULL)
        return;

    switch (session->state) {
    case ICX360_SESSION_READY:
        if (input->confirm_pressed)
            (void)icx360_session_start(session);
        break;

    case ICX360_SESSION_PLAYING:
        if (input->reset_pressed) {
            (void)icx360_session_start(session);
            break;
        }
        if (input->pause_pressed) {
            icx360_song_pause(session->song, session->mixer, 1);
            session->state = ICX360_SESSION_PAUSED;
            break;
        }
        icx360_song_update_input(
            session->song, session->mixer,
            (const uint8_t *)input->lane_pressed,
            (const uint8_t *)input->lane_held
        );
        {
            /* Scripted dodge attacks and the attack slot (RB / R3). */
            ICX360_Song *song = session->song;
            const int64_t now_ms = song->rhythm.song_time_ms;
            const int64_t dt = now_ms - session->last_dodge_time_ms;
            icx360_dodge_dispatch_events(&session->dodge, &song->rhythm,
                &song->timeline, &session->dodge_cursor, now_ms);
            if (input->dodge_pressed)
                icx360_dodge_press(&session->dodge, &song->rhythm);
            icx360_dodge_update(&session->dodge, &song->rhythm,
                dt > 0 && dt < 1000000 ? (uint32_t)dt : 0u);
            session->last_dodge_time_ms = now_ms;
            if (input->attack_pressed && song->rhythm.card_ready)
                (void)icx360_battle_spend_card(&session->battle, &song->rhythm);
        }
        {
            const int64_t now = session->song->rhythm.song_time_ms;
            const int64_t step = now - session->last_battle_time_ms;
            icx360_battle_update(&session->battle, &session->song->rhythm,
                step > 0 && step < 1000000 ? (uint32_t)step : 0u);
            session->last_battle_time_ms = now;
        }
        session->mixer->voices[1].volume =
            icx360_battle_vocals_gain(&session->song->rhythm);
        if (session->song->rhythm.game_over) {
            icx360_audio_voice_stop(session->mixer, 0);
            icx360_audio_voice_stop(session->mixer, 1);
            session->song->started = 0;
            session->song->paused = 0;
            session->state = ICX360_SESSION_GAME_OVER;
        } else if (icx360_rhythm_remaining(&session->song->rhythm) == 0) {
            icx360_audio_voice_stop(session->mixer, 0);
            icx360_audio_voice_stop(session->mixer, 1);
            session->song->started = 0;
            session->song->paused = 0;
            session->state = ICX360_SESSION_RESULTS;
        }
        break;

    case ICX360_SESSION_PAUSED:
        if (input->cancel_pressed) {
            icx360_audio_voice_stop(session->mixer, 0);
            icx360_audio_voice_stop(session->mixer, 1);
            session->song->started = 0;
            session->song->paused = 0;
            session->state = ICX360_SESSION_READY;
        } else if (input->pause_pressed || input->confirm_pressed) {
            icx360_song_pause(session->song, session->mixer, 0);
            session->state = ICX360_SESSION_PLAYING;
        }
        break;

    case ICX360_SESSION_RESULTS:
        if (input->confirm_pressed)
            (void)icx360_session_start(session);
        else if (input->cancel_pressed) {
            icx360_audio_voice_stop(session->mixer, 0);
            icx360_audio_voice_stop(session->mixer, 1);
            session->song->started = 0;
            session->song->paused = 0;
            session->state = ICX360_SESSION_READY;
        }
        break;

    case ICX360_SESSION_GAME_OVER:
        if (input->confirm_pressed) (void)icx360_session_start(session);
        else if (input->cancel_pressed) {
            icx360_audio_voice_stop(session->mixer, 0);
            icx360_audio_voice_stop(session->mixer, 1);
            session->song->started = 0;
            session->song->paused = 0;
            session->state = ICX360_SESSION_READY;
        }
        break;
    case ICX360_SESSION_EMPTY:
    case ICX360_SESSION_ERROR:
    default:
        break;
    }
}
