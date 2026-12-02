#ifndef ICX360_TEST_XSDK_PRESENT_H
#define ICX360_TEST_XSDK_PRESENT_H
#include <stdint.h>
#include "gpu.h"
#define XSDK_DISPLAY_720P 0
NTSTATUS xsdk_present_open(int display, unsigned buffers, unsigned swap_interval,
    uint32_t *width, uint32_t *height);
NTSTATUS xsdk_present_begin(uint32_t *front_buffer, uint32_t timeout_ms);
void xsdk_present_end(void);
void xsdk_present_close(void);
#endif
