#include "icx360_assets.h"
#include "icx360_input.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static void test_input_edges(void)
{
    ICX360_Input input = {0};

    icx360_input_update(&input, 0x4000u | 0x1000u | 0x8000u | 0x2000u, 0, 0);
    assert(input.lane_pressed[0]);
    assert(input.lane_pressed[1]);
    assert(input.lane_pressed[2]);
    assert(input.lane_pressed[3]);
    assert(input.confirm_pressed);

    icx360_input_update(&input, 0x4000u | 0x1000u | 0x8000u | 0x2000u, 0, 0);
    assert(!input.lane_pressed[0]);
    assert(!input.lane_pressed[1]);
    assert(!input.lane_pressed[2]);
    assert(!input.lane_pressed[3]);
    assert(!input.confirm_pressed);

    icx360_input_update(&input, 0, 0, 0);
    assert(input.lane_released[0]);
    assert(input.lane_released[1]);
    assert(input.lane_released[2]);
    assert(input.lane_released[3]);
}

static void test_menu_and_analog(void)
{
    ICX360_Input input = {0};

    icx360_input_update(&input, 0x0010u | 0x0020u | 0x0100u, -20000, 20000);
    assert(input.pause_pressed);
    assert(input.exit_pressed);
    assert(input.reset_pressed);
    assert(input.left);
    assert(input.up);
}

static void test_asset_paths(void)
{
    char path[512];

    assert(icx360_asset_resolve(path, sizeof(path), NULL, "images/menuBG.png"));
    assert(strcmp(path, "game:\\assets\\images\\menuBG.png") == 0);

    assert(icx360_asset_resolve(path, sizeof(path), "songs", "tutorial/Inst.ogg"));
    assert(strcmp(path,
        "game:\\libraries\\songs\\assets\\songs\\tutorial\\Inst.ogg") == 0);

    assert(!icx360_asset_resolve(path, sizeof(path), "songs", "../outside.bin"));
    assert(!icx360_asset_resolve(path, sizeof(path), "songs", "folder//file.png"));
    assert(!icx360_asset_resolve(path, sizeof(path), "bad:name", "file.png"));
}

int main(void)
{
    test_input_edges();
    test_menu_and_analog();
    test_asset_paths();
    puts("ICX360 host tests: PASS");
    return 0;
}
