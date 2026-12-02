#include "icx360_audio_xsdk.h"

#include "xsdk/audio.h"

#include <string.h>

static int device_open;

int icx360_audio_device_open(void)
{
    NTSTATUS status;
    if (device_open) return 1;
    status = xsdk_audio_open(0);
    if (!NT_SUCCESS(status)) return 0;
    device_open = 1;
    return 1;
}

int icx360_audio_device_pump(ICX360_AudioMixer *mixer, uint32_t timeout_ms)
{
    NTSTATUS status;
    float *frame = NULL;
    if (!device_open || mixer == NULL) return 0;
    status = xsdk_audio_next_frame(timeout_ms, &frame);
    if (!NT_SUCCESS(status) || frame == NULL) return 0;
    icx360_audio_mix_frame(mixer, frame);
    xsdk_audio_queue_frame();
    return 1;
}

void icx360_audio_device_close(void)
{
    if (!device_open) return;
    (void)xsdk_audio_close();
    device_open = 0;
}
