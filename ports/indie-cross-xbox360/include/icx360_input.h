#ifndef ICX360_INPUT_H
#define ICX360_INPUT_H

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    bool left;
    bool down;
    bool up;
    bool right;
    bool left_pressed;
    bool down_pressed;
    bool up_pressed;
    bool right_pressed;

    bool lane_pressed[4];
    bool lane_held[4];
    bool lane_released[4];

    bool confirm_pressed;
    bool cancel_pressed;
    bool pause_pressed;
    bool reset_pressed;
    bool exit_pressed;
    bool dodge_pressed;  /* RB: dodge prompt (source SPACE) */
    bool attack_pressed; /* R3: attack slot (source attack left/right) */
} ICX360_Input;

/*
 * Maps the Xbox 360 gamepad to Indie Cross' four-lane rhythm input.
 * Lane order is LEFT, DOWN, UP, RIGHT.
 * D-pad and the left stick provide navigation; X/A/Y/B are the lanes.
 */
void icx360_input_update(
    ICX360_Input *out,
    uint16_t buttons,
    int16_t thumb_lx,
    int16_t thumb_ly
);

#endif
