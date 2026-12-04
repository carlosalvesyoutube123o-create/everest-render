#include "icx360_input.h"

enum {
    BTN_DPAD_UP    = 0x0001,
    BTN_DPAD_DOWN  = 0x0002,
    BTN_DPAD_LEFT  = 0x0004,
    BTN_DPAD_RIGHT = 0x0008,
    BTN_START      = 0x0010,
    BTN_BACK       = 0x0020,
    BTN_RIGHT_THUMB = 0x0080,
    BTN_LEFT_SHOULDER = 0x0100,
    BTN_RIGHT_SHOULDER = 0x0200,
    BTN_A          = 0x1000,
    BTN_B          = 0x2000,
    BTN_X          = 0x4000,
    BTN_Y          = 0x8000,
    STICK_DEADZONE = 16000
};

static bool pressed(bool now, bool before)
{
    return now && !before;
}

static bool released(bool now, bool before)
{
    return !now && before;
}

void icx360_input_update(
    ICX360_Input *out,
    uint16_t buttons,
    int16_t thumb_lx,
    int16_t thumb_ly
)
{
    static uint8_t previous_lanes;
    static uint8_t previous_navigation;
    static bool previous_confirm;
    static bool previous_cancel;
    static bool previous_pause;
    static bool previous_reset;
    static bool previous_exit;
    static bool previous_dodge;
    static bool previous_attack;

    bool left;
    bool down;
    bool up;
    bool right;
    bool lanes[4];
    uint8_t lane_mask = 0;
    uint8_t navigation_mask = 0;

    if (out == 0)
        return;

    left = (buttons & BTN_DPAD_LEFT) != 0 || thumb_lx < -STICK_DEADZONE;
    down = (buttons & BTN_DPAD_DOWN) != 0 || thumb_ly < -STICK_DEADZONE;
    up = (buttons & BTN_DPAD_UP) != 0 || thumb_ly > STICK_DEADZONE;
    right = (buttons & BTN_DPAD_RIGHT) != 0 || thumb_lx > STICK_DEADZONE;

    lanes[0] = left || (buttons & BTN_X) != 0;
    lanes[1] = down || (buttons & BTN_A) != 0;
    lanes[2] = up || (buttons & BTN_Y) != 0;
    lanes[3] = right || (buttons & BTN_B) != 0;

    for (unsigned i = 0; i < 4; ++i) {
        if (lanes[i])
            lane_mask |= (uint8_t)(1u << i);
        out->lane_held[i] = lanes[i];
        out->lane_pressed[i] = pressed(lanes[i], (previous_lanes & (1u << i)) != 0);
        out->lane_released[i] = released(lanes[i], (previous_lanes & (1u << i)) != 0);
    }

    out->left = left;
    out->down = down;
    out->up = up;
    out->right = right;

    if (left) navigation_mask |= 1u << 0;
    if (down) navigation_mask |= 1u << 1;
    if (up) navigation_mask |= 1u << 2;
    if (right) navigation_mask |= 1u << 3;
    out->left_pressed = pressed(left, (previous_navigation & (1u << 0)) != 0);
    out->down_pressed = pressed(down, (previous_navigation & (1u << 1)) != 0);
    out->up_pressed = pressed(up, (previous_navigation & (1u << 2)) != 0);
    out->right_pressed = pressed(right, (previous_navigation & (1u << 3)) != 0);
    previous_navigation = navigation_mask;

    {
        const bool confirm = (buttons & BTN_A) != 0;
        const bool cancel = (buttons & BTN_B) != 0;
        const bool pause = (buttons & BTN_START) != 0;
        const bool reset = (buttons & BTN_LEFT_SHOULDER) != 0;
        const bool exit = (buttons & BTN_BACK) != 0;

        out->confirm_pressed = pressed(confirm, previous_confirm);
        out->cancel_pressed = pressed(cancel, previous_cancel);
        out->pause_pressed = pressed(pause, previous_pause);
        out->reset_pressed = pressed(reset, previous_reset);
        out->exit_pressed = pressed(exit, previous_exit);

        const bool dodge = (buttons & BTN_RIGHT_SHOULDER) != 0;
        const bool attack = (buttons & BTN_RIGHT_THUMB) != 0;
        out->dodge_pressed = pressed(dodge, previous_dodge);
        out->attack_pressed = pressed(attack, previous_attack);
        previous_dodge = dodge;
        previous_attack = attack;

        previous_confirm = confirm;
        previous_cancel = cancel;
        previous_pause = pause;
        previous_reset = reset;
        previous_exit = exit;
    }

    previous_lanes = lane_mask;
}
