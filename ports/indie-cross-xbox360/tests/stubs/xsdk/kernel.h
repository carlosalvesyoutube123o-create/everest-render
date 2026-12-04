#ifndef ICX360_TEST_XSDK_KERNEL_H
#define ICX360_TEST_XSDK_KERNEL_H
#include <stdint.h>
#include "gpu.h"
#define ERROR_SUCCESS 0
typedef struct {
    uint16_t buttons;
    int16_t thumb_lx;
    int16_t thumb_ly;
} ICX360_TEST_GAMEPAD;
typedef struct { ICX360_TEST_GAMEPAD gamepad; } INPUT_STATE;
int XamInputGetState(unsigned user_index, unsigned flags, INPUT_STATE *state);
#endif
