#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include "icx360_audio.h"
#include "icx360_audio_xsdk.h"
#include "icx360_input.h"
#include "icx360_session.h"
#include "xsdk/gpu.h"
#include "xsdk/kernel.h"
#include "xsdk/log.h"
#include "xsdk/present.h"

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
    CLEAR_ARGB = 0xFF080B12
};

static ICX360_AudioMixer audio_mixer;
static ICX360_Song song;
static ICX360_Session session;
static ICX360_Input input;

static bool configured_song(void)
{
    return ICX360_CHART_PATH[0] != '\0' &&
           ICX360_INST_PATH[0] != '\0';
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

        if (song_ready && audio_ready &&
            session.state == ICX360_SESSION_PLAYING) {
            /* Producer and XSDK audio consumer are deliberately serialized
               on this thread; the PCM ring is not yet cross-thread safe. */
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
            xsdk_present_end();
        }
    }

    if (song_ready)
        icx360_session_stop(&session);
    if (audio_ready)
        icx360_audio_device_close();
    if (song_ready && song.loaded)
        icx360_song_unload(&song, NULL);

    xsdk_present_close();
    status = xsdk_gpu_close();
    if (!NT_SUCCESS(status))
        xsdk_log_write("GPU shutdown failed: 0x%08X", (unsigned)status);

    xsdk_log_write("Indie Cross X360: platform shutdown");
    return 0;
}
