#include "icx360_assets.h"
#include "icx360_atlas.h"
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

static void test_atlas_and_animation(void)
{
    static const char xml[] =
        "<?xml version=\"1.0\"?>"
        "<TextureAtlas imagePath=\"hero.png\">"
        "<!-- atlas comment -->"
        "<SubTexture name=\"idle0000\" x=\"10\" y=\"20\" width=\"30\" height=\"40\" frameX=\"-2\" frameY=\"-3\" frameWidth=\"34\" frameHeight=\"44\"/>"
        "<SubTexture name='idle0001' x='40' y='20' width='31' height='40'/>"
        "<SubTexture name=\"singLEFT0000\" x=\"0\" y=\"0\" width=\"12\" height=\"12\"/>"
        "</TextureAtlas>";
    ICX360_AtlasFrame frames[8];
    uint16_t indices[8];
    ICX360_Animation animation;
    size_t count = 0;

    assert(icx360_atlas_parse(xml, sizeof(xml) - 1, frames, 8, &count));
    assert(count == 3);
    assert(strcmp(frames[0].name, "idle0000") == 0);
    assert(frames[0].x == 10 && frames[0].y == 20);
    assert(frames[0].frame_x == -2 && frames[0].frame_y == -3);
    assert(frames[0].frame_width == 34 && frames[0].frame_height == 44);
    assert(frames[1].frame_width == 31 && frames[1].frame_height == 40);

    assert(icx360_animation_from_prefix(
        &animation, frames, count, "idle", indices, 8, 100, 1));
    assert(animation.frame_count == 2);
    assert(icx360_animation_current(&animation, frames, count) == &frames[0]);
    icx360_animation_update(&animation, 100);
    assert(icx360_animation_current(&animation, frames, count) == &frames[1]);
    icx360_animation_update(&animation, 100);
    assert(icx360_animation_current(&animation, frames, count) == &frames[0]);

    assert(icx360_animation_from_prefix(
        &animation, frames, count, "singLEFT", indices, 8, 50, 0));
    icx360_animation_update(&animation, 500);
    assert(animation.finished);
    assert(icx360_animation_current(&animation, frames, count) == &frames[2]);
}

int main(void)
{
    test_input_edges();
    test_menu_and_analog();
    test_asset_paths();
    test_atlas_and_animation();
    puts("ICX360 host tests: PASS");
    return 0;
}
