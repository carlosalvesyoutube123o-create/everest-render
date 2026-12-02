#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include "icx360_audio.h"
#include "icx360_character.h"
#include "icx360_audio_xsdk.h"
#include "icx360_input.h"
#include "icx360_hud.h"
#include "icx360_session.h"
#include "icx360_texture.h"
#include "icx360_sprite.h"
#include "xsdk/gpu.h"
#include "xsdk/kernel.h"
#include "xsdk/log.h"
#include "xsdk/present.h"

#ifndef ICX360_CHARACTER_LIBRARY
#define ICX360_CHARACTER_LIBRARY "preload"
#endif
#ifndef ICX360_CHARACTER_XML
#define ICX360_CHARACTER_XML ""
#endif
#ifndef ICX360_CHARACTER_TEXTURE
#define ICX360_CHARACTER_TEXTURE ""
#endif
#ifndef ICX360_CHARACTER_ANIMATION
#define ICX360_CHARACTER_ANIMATION "idle"
#endif
#ifndef ICX360_CHART_LIBRARY
#define ICX360_CHART_LIBRARY ""
#endif
#ifndef ICX360_CHART_PATH
#define ICX360_CHART_PATH ""
#endif
#ifndef ICX360_AUDIO_LIBRARY
#define ICX360_AUDIO_LIBRARY ""
#endif
#ifndef ICX360_INST_PATH
#define ICX360_INST_PATH ""
#endif
#ifndef ICX360_VOICES_PATH
#define ICX360_VOICES_PATH ""
#endif

enum {
    DISPLAY_BUFFERS = 2,
    SWAP_INTERVAL = 1,
    FRAME_WAIT_MS = 5000,
    AUDIO_WAIT_MS = 20,
    CLEAR_ARGB = 0xFF080B12,
    LANE_WIDTH = 76,
    LANE_GAP = 18,
    RECEPTOR_SIZE = 30
};

static ICX360_AudioMixer audio_mixer;
static ICX360_Song song;
static ICX360_Session session;
static ICX360_Input input;
static ICX360_SpriteRenderer sprite_renderer;
static ICX360_Character player_character;
static bool character_ready;
static uint64_t last_character_time_ms;
static XsdkTexture white_texture;
static bool renderer_ready;
static bool texture_ready;

static bool configured_song(void)
{
    return ICX360_CHART_PATH[0] != '\0' &&
           ICX360_INST_PATH[0] != '\0';
}

static int graphics_open(uint32_t width, uint32_t height)
{
    static const uint8_t white_pixel[4] = {255, 255, 255, 255};
    if (!icx360_sprite_renderer_init(&sprite_renderer, width, height))
        return 0;
    renderer_ready = true;
    if (!NT_SUCCESS(xsdk_texture_create(
            &white_texture, XSDK_FORMAT_R8G8B8A8, 1, 1, 1, true))) {
        return 0;
    }
    texture_ready = true;
    xsdk_texture_upload(&white_texture, 0, white_pixel, 4);
    return 1;
}

static void draw_rect(float x, float y, float width, float height,
                      float r, float g, float b, float a)
{
    if (renderer_ready && texture_ready)
        icx360_sprite_renderer_draw(
            &sprite_renderer, &white_texture,
            x, y, width, height, r, g, b, a
        );
}

static void draw_hud_pixel(void *context, float x, float y, float w, float h,\n                            float r, float g, float b, float a)\n{\n    (void)context;\n    draw_rect(x, y, w, h, r, g, b, a);\n}\n\nstatic void draw_gameplay(uint32_t width, uint32_t height)
{
    const float lane_width = (float)LANE_WIDTH;
    const float gap = (float)LANE_GAP;
    const float total = lane_width * 4.0f + gap * 3.0f;
    const float start_x = ((float)width - total) * 0.5f;
    const float receptor_y = (float)height * 0.78f;
    const float pixels_per_ms = 0.22f;
    const float note_width = lane_width * 0.72f;
    const float note_inset = (lane_width - note_width) * 0.5f;
    const float colors[4][3] = {
        {0.20f, 0.72f, 1.00f},
        {0.35f, 1.00f, 0.55f},
        {1.00f, 0.78f, 0.20f},
        {1.00f, 0.35f, 0.48f}
    };
    const int64_t song_time = song.loaded ? song.rhythm.song_time_ms : 0;

    for (unsigned lane = 0; lane < 4; ++lane) {
        const float x = start_x + lane * (lane_width + gap);
        draw_rect(x, 0.0f, lane_width, (float)height,
                  0.10f, 0.13f, 0.19f, 0.24f);
        draw_rect(x, receptor_y, lane_width, 3.0f,
                  colors[lane][0], colors[lane][1], colors[lane][2], 0.45f);
        draw_rect(x + (lane_width - RECEPTOR_SIZE) * 0.5f,
                  receptor_y - RECEPTOR_SIZE * 0.5f,
                  RECEPTOR_SIZE, RECEPTOR_SIZE,
                  colors[lane][0], colors[lane][1], colors[lane][2], 0.95f);
    }

    if (!song.loaded || song.notes == NULL)
        return;

    for (size_t i = 0; i < song.note_count; ++i) {
        const ICX360_Note *note = &song.notes[i];
        int64_t delta;
        float x, y, sustain_height;
        if (note->state != ICX360_NOTE_PENDING &&
            note->state != ICX360_NOTE_HOLDING)
            continue;
        delta = (int64_t)note->time_ms - song_time;
        if (delta < -180 || delta > 2100)
            continue;
        x = start_x + note->lane * (lane_width + gap) + note_inset;
        y = receptor_y - (float)delta * pixels_per_ms;
        sustain_height = (float)note->sustain_ms * pixels_per_ms;
        if (sustain_height > 0.0f)
            draw_rect(x + note_width * 0.34f, y - sustain_height,
                      note_width * 0.32f, sustain_height,
                      colors[note->lane][0], colors[note->lane][1],
                      colors[note->lane][2], 0.62f);
        draw_rect(x, y - 11.0f, note_width, 22.0f,
                  colors[note->lane][0], colors[note->lane][1],
                  colors[note->lane][2], 1.0f);
    }
}

int main(void)
{
    uint32_t width = 0;
    uint32_t height = 0;
    bool running = true;
    bool audio_ready = false;
    bool song_ready = false;
    NTSTATUS status;

    memset(&input, 0, sizeof(input));
    icx360_audio_mixer_init(&audio_mixer);
    xsdk_log_write("Indie Cross X360: native runtime");

    status = xsdk_gpu_open();
    if (!NT_SUCCESS(status)) {
        xsdk_log_write("GPU initialization failed: 0x%08X", (unsigned)status);
        return 1;
    }

    status = xsdk_present_open(
        XSDK_DISPLAY_720P, DISPLAY_BUFFERS, SWAP_INTERVAL, &width, &height
    );
    if (!NT_SUCCESS(status)) {
        xsdk_log_write("Display initialization failed: 0x%08X", (unsigned)status);
        (void)xsdk_gpu_close();
        return 2;
    }

    if (!graphics_open(width, height))
        xsdk_log_write("Sprite graphics initialization failed; continuing with clear-only output");

    if (ICX360_CHARACTER_XML[0] != '\0' && ICX360_CHARACTER_TEXTURE[0] != '\0') {
        if (icx360_character_load(&player_character, ICX360_CHARACTER_LIBRARY,
                ICX360_CHARACTER_XML, ICX360_CHARACTER_TEXTURE,
                ICX360_CHARACTER_ANIMATION, 120.0f, 260.0f, 1.0f)) {
            character_ready = true;
            xsdk_log_write("Character atlas loaded.");
        } else {
            xsdk_log_write("Character atlas failed to load; continuing without character.");
        }
    }

    if (configured_song()) {
        const char *voices = ICX360_VOICES_PATH[0] != '\0'
            ? ICX360_VOICES_PATH : NULL;
        if (icx360_song_load(
                &song, ICX360_CHART_LIBRARY, ICX360_CHART_PATH,
                ICX360_AUDIO_LIBRARY, ICX360_INST_PATH, voices)) {
            song_ready = true;
            if (icx360_audio_device_open()) {
                audio_ready = true;
                if (!icx360_session_init(&session, &song, &audio_mixer))
                    xsdk_log_write("Song loaded but session initialization failed");
                else
                    xsdk_log_write("Song ready. Press A to start; Start pauses; LB restarts.");
            } else {
                xsdk_log_write("Song loaded but XSDK audio initialization failed");
            }
        } else {
            xsdk_log_write("Configured song could not be loaded; check game:\\assets paths");
        }
    } else {
        xsdk_log_write("No song configured. Set ICX360_CHART_PATH and ICX360_INST_PATH in CMake.");
    }

    xsdk_log_write("Display ready: %ux%u", (unsigned)width, (unsigned)height);
    xsdk_log_write("X/A/Y/B or D-pad: lanes; Back: exit");

    while (running) {
        INPUT_STATE raw = {0};
        if (XamInputGetState(0, 0, &raw) == ERROR_SUCCESS) {
            icx360_input_update(
                &input, raw.gamepad.buttons,
                raw.gamepad.thumb_lx, raw.gamepad.thumb_ly
            );
            if (input.exit_pressed)
                running = false;
            if (song_ready && audio_ready)
                icx360_session_update(&session, &input);
        }

        if (character_ready && song_ready && song.loaded) {
            const uint64_t now = song.rhythm.song_time_ms;
            const uint64_t elapsed = now >= last_character_time_ms
                ? now - last_character_time_ms : 0;
            if (elapsed > 0 && elapsed <= UINT32_MAX)
                icx360_character_update(&player_character, (uint32_t)elapsed);
            last_character_time_ms = now;
            if (player_character.animation.finished)
                (void)icx360_character_set_animation(
                    &player_character, ICX360_CHARACTER_ANIMATION, 100, 1);
            for (unsigned lane = 0; lane < 4; ++lane) {
                if (input.lane_pressed[lane]) {
                    static const char *sing_prefixes[4] = {
                        "singLEFT", "singDOWN", "singUP", "singRIGHT"
                    };
                    if (!icx360_character_set_animation(
                            &player_character, sing_prefixes[lane], 100, 0))
                        (void)icx360_character_set_animation(
                            &player_character, ICX360_CHARACTER_ANIMATION, 100, 1);
                    break;
                }
            }
        }

        if (song_ready && audio_ready &&
            session.state == ICX360_SESSION_PLAYING) {
            /* Audio producer and consumer stay serialized on this thread. */
            (void)icx360_audio_device_pump(&audio_mixer, AUDIO_WAIT_MS);
        }

        {
            uint32_t front_buffer = 0;
            status = xsdk_present_begin(&front_buffer, FRAME_WAIT_MS);
            if (!NT_SUCCESS(status)) {
                xsdk_log_write("Frame begin failed: 0x%08X", (unsigned)status);
                break;
            }
            xsdk_gpu_resolve(front_buffer, width, height, CLEAR_ARGB);
            draw_gameplay(width, height);\n            if (song_ready && song.loaded)\n                icx360_hud_draw(&song.rhythm, width, draw_hud_pixel, NULL);
            if (character_ready)
                icx360_character_draw(&player_character, &sprite_renderer);
            xsdk_present_end();
        }
    }

    if (song_ready)
        icx360_session_stop(&session);
    if (audio_ready)
        icx360_audio_device_close();
    if (song_ready && song.loaded)
        icx360_song_unload(&song, NULL);
    if (character_ready)
        icx360_character_unload(&player_character);
    if (texture_ready)
        icx360_texture_unload(&white_texture);
    if (renderer_ready)
        icx360_sprite_renderer_shutdown(&sprite_renderer);

    xsdk_present_close();
    status = xsdk_gpu_close();
    if (!NT_SUCCESS(status))
        xsdk_log_write("GPU shutdown failed: 0x%08X", (unsigned)status);

    xsdk_log_write("Indie Cross X360: platform shutdown");
    return 0;
}
