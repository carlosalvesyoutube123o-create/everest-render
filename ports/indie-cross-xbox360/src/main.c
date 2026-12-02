#include <stdbool.h>
#include <stdint.h>

#include "icx360_input.h"
#include "xsdk/gpu.h"
#include "xsdk/kernel.h"
#include "xsdk/log.h"
#include "xsdk/present.h"

enum {
    DISPLAY_BUFFERS = 2,
    SWAP_INTERVAL = 1,
    FRAME_WAIT_MS = 5000,
    CLEAR_ARGB = 0xFF080B12
};

int main(void)
{
    uint32_t width = 0;
    uint32_t height = 0;
    bool running = true;

    xsdk_log_write("Indie Cross X360: native platform bring-up");

    NTSTATUS status = xsdk_gpu_open();
    if (!NT_SUCCESS(status)) {
        xsdk_log_write("GPU initialization failed: 0x%08X", (unsigned)status);
        return 1;
    }

    status = xsdk_present_open(
        XSDK_DISPLAY_720P,
        DISPLAY_BUFFERS,
        SWAP_INTERVAL,
        &width,
        &height
    );
    if (!NT_SUCCESS(status)) {
        xsdk_log_write("Display initialization failed: 0x%08X", (unsigned)status);
        (void)xsdk_gpu_close();
        return 2;
    }

    xsdk_log_write("Display ready: %ux%u", (unsigned)width, (unsigned)height);
    xsdk_log_write("D-pad / X-A-Y-B: four rhythm lanes; Start: pause event; Back: exit");

    while (running) {
        INPUT_STATE raw = {0};
        ICX360_Input input = {0};

        if (XamInputGetState(0, 0, &raw) == ERROR_SUCCESS) {
            icx360_input_update(
                &input,
                raw.gamepad.buttons,
                raw.gamepad.thumb_lx,
                raw.gamepad.thumb_ly
            );

            if (input.pause_pressed)
                xsdk_log_write("Input: pause requested (gameplay pause handler not wired yet)");

            for (unsigned lane = 0; lane < 4; ++lane) {
                if (input.lane_pressed[lane])
                    xsdk_log_write("Input: lane %u pressed", lane);
            }

            if (input.exit_pressed)
                running = false;
        }

        uint32_t front_buffer = 0;
        status = xsdk_present_begin(&front_buffer, FRAME_WAIT_MS);
        if (!NT_SUCCESS(status)) {
            xsdk_log_write("Frame begin failed: 0x%08X", (unsigned)status);
            break;
        }

        /* The actual Flixel-compatible sprite renderer is a later port milestone. */
        xsdk_gpu_resolve(front_buffer, width, height, CLEAR_ARGB);
        xsdk_present_end();
    }

    xsdk_present_close();

    status = xsdk_gpu_close();
    if (!NT_SUCCESS(status))
        xsdk_log_write("GPU shutdown failed: 0x%08X", (unsigned)status);

    xsdk_log_write("Indie Cross X360: platform shutdown");
    return 0;
}
