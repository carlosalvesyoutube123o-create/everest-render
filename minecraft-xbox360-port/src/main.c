/*
 * Minecraft Bedrock → Xbox 360 project bring-up probe.
 *
 * This is NOT Minecraft. It verifies only that an xsdk title can initialise
 * the display, clear a frame, poll the controller, and exit cleanly.
 */

#include <stdbool.h>
#include <stdint.h>

#include "xsdk/gpu.h"
#include "xsdk/kernel.h"
#include "xsdk/log.h"
#include "xsdk/present.h"
#include "xsdk/splash.h"

enum {
    SPLASH_MS = 1200,
    FRAME_BUFFERS = 2,
    SWAP_INTERVAL = 1,
    BEGIN_TIMEOUT_MS = 5000,
    CLEAR_ARGB = 0xFF14243A,
};

static uint32_t passed;
static uint32_t failed;

static void check(const char *name, bool ok)
{
    xsdk_log_write("%s: %s", ok ? "PASS" : "FAIL", name);
    passed += ok ? 1u : 0u;
    failed += ok ? 0u : 1u;
}

static void run_title(void)
{
    for (;;) {
        INPUT_STATE input = {0};
        if (XamInputGetState(0, 0, &input) == ERROR_SUCCESS &&
            (input.gamepad.buttons & INPUT_GAMEPAD_BACK) != 0) {
            break;
        }

        uint32_t address = 0;
        const NTSTATUS status =
            xsdk_present_begin(&address, BEGIN_TIMEOUT_MS);
        if (!NT_SUCCESS(status)) {
            xsdk_log_write("probe: xsdk_present_begin failed: 0x%08X",
                           (unsigned)status);
            check("display frame begin", false);
            break;
        }

        xsdk_gpu_resolve(address, 1280, 720, CLEAR_ARGB);
        xsdk_present_end();
        check("display frame submitted", true);
        break; /* One diagnostic frame is sufficient for bring-up. */
    }
}

int main(void)
{
    xsdk_log_write("Minecraft port probe: diagnostic only; not the game");

    const NTSTATUS splash_status = xsdk_splash_show(SPLASH_MS);
    if (!NT_SUCCESS(splash_status)) {
        xsdk_log_write("probe: splash unavailable: 0x%08X",
                       (unsigned)splash_status);
    }

    NTSTATUS status = xsdk_gpu_open();
    if (!NT_SUCCESS(status)) {
        xsdk_log_write("probe: xsdk_gpu_open failed: 0x%08X",
                       (unsigned)status);
        return 1;
    }

    uint32_t width = 0;
    uint32_t height = 0;
    status = xsdk_present_open(XSDK_DISPLAY_720P, FRAME_BUFFERS,
                               SWAP_INTERVAL, &width, &height);
    if (!NT_SUCCESS(status)) {
        xsdk_log_write("probe: xsdk_present_open failed: 0x%08X",
                       (unsigned)status);
        (void)xsdk_gpu_close();
        return 1;
    }

    check("720p display opened", width == 1280 && height == 720);
    xsdk_log_write("probe: display is %ux%u", (unsigned)width,
                   (unsigned)height);

    run_title();

    xsdk_present_close();
    status = xsdk_gpu_close();
    check("GPU closed cleanly", NT_SUCCESS(status));

    xsdk_log_write("probe: %u passed, %u failed",
                   (unsigned)passed, (unsigned)failed);
    return failed == 0 ? 0 : 1;
}
