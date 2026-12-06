#include "icx360_assets.h"
#include "icx360_catalog.h"
#include "icx360_audio.h"
#include "icx360_chart.h"
#include "icx360_atlas.h"
#include "icx360_battle.h"
#include "icx360_camera.h"
#include "icx360_dodge.h"
#include "icx360_script.h"
#include "icx360_save.h"
#include "icx360_input.h"
#include "icx360_hud.h"
#include "icx360_ogg.h"
#include "icx360_rhythm.h"
#include "icx360_session.h"
#include "icx360_character_transform.h"
#include "icx360_sprite_validation.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static void test_sprite_input_validation(void)
{
    assert(icx360_sprite_draw_values_valid(10.0f, 20.0f, 32.0f, 48.0f,
        1.0f, 1.0f, 1.0f, 1.0f));
    assert(!icx360_sprite_draw_values_valid(NAN, 20.0f, 32.0f, 48.0f,
        1.0f, 1.0f, 1.0f, 1.0f));
    assert(!icx360_sprite_draw_values_valid(10.0f, 20.0f, INFINITY, 48.0f,
        1.0f, 1.0f, 1.0f, 1.0f));
    assert(!icx360_sprite_draw_values_valid(10.0f, 20.0f, 32.0f, 0.0f,
        1.0f, 1.0f, 1.0f, 1.0f));
    assert(!icx360_sprite_draw_values_valid(10.0f, 20.0f, 32.0f, 48.0f,
        1.0f, NAN, 1.0f, 1.0f));
    assert(icx360_sprite_atlas_values_valid(10.0f, 20.0f, 1.5f,
        1.0f, 1.0f, 1.0f, 1.0f));
    assert(!icx360_sprite_atlas_values_valid(10.0f, 20.0f, 0.0f,
        1.0f, 1.0f, 1.0f, 1.0f));
    assert(!icx360_sprite_atlas_values_valid(10.0f, INFINITY, 1.5f,
        1.0f, 1.0f, 1.0f, 1.0f));
    assert(!icx360_sprite_atlas_values_valid(10.0f, 20.0f, 1.5f,
        1.0f, 1.0f, 1.0f, NAN));
}

static unsigned hud_pixel_count;
static void count_hud_pixel(void *ctx, float x, float y, float w, float h,
                            float r, float g, float b, float a)
{
    (void)ctx; (void)x; (void)y; (void)w; (void)h;
    (void)r; (void)g; (void)b; (void)a;
    ++hud_pixel_count;
}


static void test_hud(void)
{
    ICX360_Rhythm rhythm = {0};
    rhythm.score = 12345; rhythm.combo = 27; rhythm.misses = 3;
    rhythm.accuracy_milli = 987; rhythm.last_judgement = ICX360_JUDGE_SICK;
    hud_pixel_count = 0;
    icx360_hud_draw(&rhythm, 1280, count_hud_pixel, NULL);
    assert(hud_pixel_count > 100);
    hud_pixel_count = 0;
    icx360_hud_draw(NULL, 1280, count_hud_pixel, NULL);
    assert(hud_pixel_count == 0);
}

static void test_catalog(void)
{
    static const char manifest[] =
        "# Indie Cross song list\r\n"
        "Tutorial|data/tutorial/tutorial.json|songs/tutorial/Inst.ogg|songs/tutorial/Voices.ogg\n"
        "No Vocals|data/no-vocals/no-vocals.json|songs/no-vocals/Inst.ogg|\n";
    ICX360_Catalog catalog;
    const ICX360_CatalogEntry *entry;
    assert(icx360_catalog_parse(&catalog, manifest, sizeof(manifest)-1));
    assert(catalog.count == 2 && catalog.selected == 0);
    entry = icx360_catalog_selected(&catalog);
    assert(entry != NULL && strcmp(entry->name, "Tutorial") == 0);
    assert(strcmp(entry->vocals, "songs/tutorial/Voices.ogg") == 0);
    icx360_catalog_move(&catalog, -1);
    entry = icx360_catalog_selected(&catalog);
    assert(entry != NULL && strcmp(entry->name, "No Vocals") == 0);
    assert(entry->vocals[0] == '\0');
    icx360_catalog_move(&catalog, 1);
    assert(strcmp(icx360_catalog_selected(&catalog)->name, "Tutorial") == 0);
    assert(!icx360_catalog_parse(&catalog,
        "Broken|../escape.json|songs/a.ogg|\n", 39));
    assert(!icx360_catalog_parse(&catalog, "Bad|chart.json|", 15));
}

static void test_input_edges(void)
{
    ICX360_Input input = {0};

    icx360_input_update(&input, 0x4000u | 0x1000u | 0x8000u | 0x2000u, 0, 0);
    assert(input.lane_pressed[0]);
    assert(input.lane_pressed[1]);
    assert(input.lane_pressed[2]);
    assert(input.lane_pressed[3]);
    assert(input.lane_held[0] && input.lane_held[1] &&
           input.lane_held[2] && input.lane_held[3]);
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
    assert(!input.lane_held[0] && !input.lane_held[1] &&
           !input.lane_held[2] && !input.lane_held[3]);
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
    assert(input.left_pressed);
    assert(input.up_pressed);
    assert(!input.down_pressed && !input.right_pressed);

    icx360_input_update(&input, 0, -20000, 20000);
    assert(!input.left_pressed && !input.up_pressed);
    icx360_input_update(&input, 0, 0, 0);
    icx360_input_update(&input, 0, -20000, 20000);
    assert(input.left_pressed && input.up_pressed);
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
        "<SubTexture name=\"singLEFT-alt0000\" x=\"12\" y=\"0\" width=\"12\" height=\"12\"/>"
        "</TextureAtlas>";
    ICX360_AtlasFrame frames[8];
    uint16_t indices[8];
    ICX360_Animation animation;
    size_t count = 0;

    assert(icx360_atlas_parse(xml, sizeof(xml) - 1, frames, 8, &count));
    assert(count == 4);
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
    /* Very large frame deltas must wrap correctly without uint32 overflow. */
    icx360_animation_update(&animation, UINT32_MAX);
    {
        uint64_t total_steps = (uint64_t)UINT32_MAX / 100u;
        uint16_t expected = (uint16_t)(total_steps % 2u);
        assert(animation.current_frame == expected);
    }

    /* Similar-looking malformed tag names must not be parsed as SubTexture. */
    {
        static const char malformed[] =
            "<TextureAtlas><SubTexturX name=\"bad\" x=\"0\" y=\"0\" width=\"1\" height=\"1\"/></TextureAtlas>";
        size_t malformed_count = 0;
        assert(!icx360_atlas_parse(
            malformed, sizeof(malformed) - 1, frames, 8, &malformed_count));
        assert(malformed_count == 0);
    }

    assert(icx360_animation_from_prefix(
        &animation, frames, count, "singLEFT", indices, 8, 50, 0));
    assert(animation.frame_count == 1);
    icx360_animation_update(&animation, 500);
    assert(animation.finished);
    assert(icx360_animation_current(&animation, frames, count) == &frames[2]);
    assert(icx360_animation_from_prefix(
        &animation, frames, count, "singLEFT-alt", indices, 8, 50, 0));
    assert(animation.frame_count == 1);
    assert(icx360_animation_current(&animation, frames, count) == &frames[3]);
}


static void test_rhythm_init_is_transactional(void)
{
    ICX360_Note notes[] = {
        { .time_ms = 100, .lane = 0, .state = ICX360_NOTE_MISSED,
          .presentation_started = 1, .hold_ticks = 7 },
        { .time_ms = 90, .lane = 1, .state = ICX360_NOTE_HOLDING,
          .presentation_started = 1, .hold_ticks = 9 }
    };
    ICX360_Rhythm game;
    memset(&game, 0x5A, sizeof(game));

    assert(!icx360_rhythm_init(&game, notes, 2));
    assert(notes[0].state == ICX360_NOTE_MISSED);
    assert(notes[0].presentation_started == 1 && notes[0].hold_ticks == 7);
    assert(notes[1].state == ICX360_NOTE_HOLDING);
    assert(notes[1].presentation_started == 1 && notes[1].hold_ticks == 9);
    assert(((const unsigned char *)&game)[0] == 0x5A);
}

static void test_rhythm_judgement(void)
{
    ICX360_Note notes[] = {
        { .time_ms = 1000, .lane = 0 },
        { .time_ms = 1200, .lane = 1 },
        { .time_ms = 1400, .lane = 2 },
        { .time_ms = 1600, .lane = 3 }
    };
    ICX360_Rhythm game;
    uint8_t pressed[4] = {0, 0, 0, 0};

    notes[0].presentation_started = 1;
    assert(icx360_rhythm_init(&game, notes, 4));
    assert(notes[0].presentation_started == 0);
    assert(game.accuracy_milli == 1000 && game.health_milli == 500);
    icx360_rhythm_update(&game, 1000, pressed);
    pressed[0] = 1;
    icx360_rhythm_update(&game, 0, pressed);
    assert(game.hits == 1 && game.combo == 1 && game.score == 350);
    assert(game.health_milli == 550); /* sick: +0.1 source health */
    assert(game.last_judgement == ICX360_JUDGE_SICK);
    assert(game.accuracy_milli == 1000);
    assert(game.hit_serial == 1 && game.last_hit_lane == 0);
    assert(game.last_hit_kind == ICX360_NOTE_NORMAL);
    assert(game.last_hit_source_type == 0);

    pressed[0] = 0;
    icx360_rhythm_update(&game, 367, pressed); /* late past the 166 ms window */
    assert(game.misses == 1 && game.combo == 0);
    assert(game.miss_serial == 1 && game.last_miss_lane == 1);
    assert(game.last_miss_kind == ICX360_NOTE_NORMAL);
    assert(game.score == 340 && game.health_milli == 470 && game.vocals_muted);

    icx360_rhythm_pause(&game, 1);
    icx360_rhythm_update(&game, 500, pressed);
    assert(game.song_time_ms == 1367);
    icx360_rhythm_pause(&game, 0);
    icx360_rhythm_update(&game, 33, pressed);
    pressed[2] = 1;
    icx360_rhythm_update(&game, 0, pressed);
    assert(game.hits == 2 && game.last_judgement == ICX360_JUDGE_SICK);

    for (size_t i = 0; i < 4; ++i)
        notes[i].presentation_started = 1;
    icx360_rhythm_reset(&game);
    for (size_t i = 0; i < 4; ++i)
        assert(notes[i].presentation_started == 0);
    assert(game.score == 0 && game.combo == 0 && game.misses == 0);
    assert(game.song_time_ms == 0 && icx360_rhythm_remaining(&game) == 4);
    assert(game.accuracy_milli == 1000 && game.health_milli == 500);
    assert(game.hit_serial == 0);
    assert(game.last_hit_lane == 0);
    assert(game.miss_serial == 0 && game.last_miss_lane == 0);
    assert(game.last_hit_kind == ICX360_NOTE_NORMAL);
    assert(game.last_hit_source_type == ICX360_SOURCE_NOTE_STANDARD);
}


static void test_judgement_popup_lifetime(void)
{
    ICX360_Note notes[] = {{ .time_ms = 5000, .lane = 0 }};
    ICX360_Rhythm game;
    uint8_t pressed[4] = {1, 0, 0, 0};
    assert(icx360_rhythm_init(&game, notes, 1));
    icx360_rhythm_update(&game, 5000, pressed);
    assert(game.last_judgement == ICX360_JUDGE_SICK);
    assert(game.judgement_timer_ms == 700);
    pressed[0] = 0;
    icx360_rhythm_update(&game, 500, pressed);
    assert(game.judgement_timer_ms == 200);
    icx360_rhythm_update(&game, 200, pressed);
    assert(game.last_judgement == ICX360_JUDGE_SICK);
    assert(game.judgement_timer_ms == 0);
    icx360_rhythm_update(&game, 100, pressed);
    assert(game.judgement_timer_ms == 0);
}

static void test_sustain_notes(void)
{
    ICX360_Note notes[] = {
        { .time_ms = 1000, .sustain_ms = 200, .lane = 0 },
        { .time_ms = 1400, .sustain_ms = 200, .lane = 1 }
    };
    ICX360_Rhythm game;
    uint8_t pressed[4] = {0, 0, 0, 0};
    uint8_t held[4] = {0, 0, 0, 0};

    assert(icx360_rhythm_init(&game, notes, 2));
    icx360_rhythm_update_input(&game, 1000, pressed, held);
    pressed[0] = 1;
    held[0] = 1;
    icx360_rhythm_update_input(&game, 0, pressed, held);
    assert(notes[0].state == ICX360_NOTE_HOLDING);
    assert(game.hits == 1 && icx360_rhythm_remaining(&game) == 2);

    pressed[0] = 0;
    icx360_rhythm_update_input(&game, 100, pressed, held);
    assert(notes[0].state == ICX360_NOTE_HOLDING);
    icx360_rhythm_update_input(&game, 100, pressed, held);
    assert(notes[0].state == ICX360_NOTE_HIT);
    assert(game.misses == 0 && icx360_rhythm_remaining(&game) == 1);

    icx360_rhythm_update_input(&game, 300, pressed, held);
    pressed[1] = 1;
    held[1] = 1;
    icx360_rhythm_update_input(&game, 0, pressed, held);
    assert(notes[1].state == ICX360_NOTE_HOLDING);
    pressed[1] = 0;
    held[1] = 0;
    icx360_rhythm_update_input(&game, 50, pressed, held);
    assert(notes[1].state == ICX360_NOTE_MISSED);
    /* Dropping a sustain costs 0.2 source health and a miss, but the source
       does not reset the combo for it. */
    assert(game.misses == 1 && game.combo == 2);
    assert(game.health_milli == 425); /* second head was a "bad" hit (100 ms) */
    assert(icx360_rhythm_remaining(&game) == 0);
    assert(game.accuracy_milli == 500); /* (sick 1000 + bad 500) / 3 */
}

static void test_sustain_heal_ticks(void)
{
    ICX360_Note notes[] = {
        { .time_ms = 1000, .sustain_ms = 400, .lane = 0 }
    };
    ICX360_Rhythm game;
    uint8_t pressed[4] = {1, 0, 0, 0};
    uint8_t held[4] = {1, 0, 0, 0};

    assert(icx360_rhythm_init(&game, notes, 1));
    icx360_rhythm_set_hold_tick(&game, 100);
    icx360_rhythm_update_input(&game, 1000, pressed, held);
    pressed[0] = 0;
    assert(notes[0].state == ICX360_NOTE_HOLDING);
    assert(game.health_milli == 550); /* sick head: +0.1 source */
    icx360_rhythm_update_input(&game, 200, pressed, held);
    assert(notes[0].hold_ticks == 2 && game.health_milli == 565); /* 2 x 7.5 */
    icx360_rhythm_update_input(&game, 300, pressed, held);
    /* 4 pieces total = 30 milli, plus the +5 completion bonus. */
    assert(notes[0].state == ICX360_NOTE_HIT && notes[0].hold_ticks == 4);
    assert(game.health_milli == 585);

    /* Releasing before the sustain ends must not credit the release frame. */
    notes[0].state = ICX360_NOTE_PENDING;
    assert(icx360_rhythm_init(&game, notes, 1));
    icx360_rhythm_set_hold_tick(&game, 100);
    pressed[0] = 1;
    icx360_rhythm_update_input(&game, 1000, pressed, held);
    pressed[0] = 0;
    assert(notes[0].state == ICX360_NOTE_HOLDING);
    held[0] = 0;
    icx360_rhythm_update_input(&game, 100, pressed, held);
    assert(notes[0].state == ICX360_NOTE_MISSED);
    assert(notes[0].hold_ticks == 0);
    assert(game.health_milli == 450); /* head hit +50, dropped hold -100 */
    held[0] = 1;

    /* Disabled heal (source canheal == false) credits nothing. */
    notes[0].state = ICX360_NOTE_PENDING;
    assert(icx360_rhythm_init(&game, notes, 1));
    icx360_rhythm_set_hold_tick(&game, 100);
    game.hold_heal_disabled = 1;
    pressed[0] = 1;
    icx360_rhythm_update_input(&game, 1000, pressed, held);
    pressed[0] = 0;
    icx360_rhythm_update_input(&game, 400, pressed, held);
    assert(game.health_milli == 555);

    /* A retry starts with source canheal=true; a previous song-script
       Set Healing 0 must not leak into the next attempt. */
    game.hazard_mode = ICX360_HAZARD_LETHAL;
    icx360_rhythm_reset(&game);
    assert(!game.hold_heal_disabled);
    assert(game.hold_tick_ms == 100);
    assert(game.hazard_mode == ICX360_HAZARD_LETHAL);
}

static void test_original_chart_import(void)
{
    static const char json[] =
        "{\"song\":{\"bpm\":150,\"speed\":3.5,\"player1\":\"bf\",\"player2\":\"sans\",\"player3\":null,\"stage\":\"stage\",\"noteStyle\":\"normal\",\"notes\":["
        "{\"mustHitSection\":true,\"sectionNotes\":[[1000,0,0],[1200,3,250],[1400,4,0],[1500,1,0,\"Hurt Note\"],[1600,8,0]]},"
        "{\"mustHitSection\":false,\"sectionNotes\":[[1800,4,100],[1700,7,0],[1900,2,0]]}"
        "]}}";
    ICX360_Note notes[8];
    ICX360_ChartInfo info;
    size_t count = 0;

    assert(icx360_chart_parse(json, sizeof(json) - 1, 8, notes, 8, &count, &info));
    assert(count == 8);
    assert(info.section_count == 2 && info.initial_bpm == 150.0f);
    assert(info.scroll_speed == 3.5f);
    assert(strcmp(info.player1, "bf") == 0);
    assert(strcmp(info.player2, "sans") == 0);
    assert(info.player3[0] == '\0');
    assert(strcmp(info.stage, "stage") == 0);
    assert(strcmp(info.note_style, "normal") == 0);
    assert(info.data_jump == 8);
    assert(notes[0].time_ms == 1000 && notes[0].lane == 0);
    assert(notes[1].time_ms == 1200 && notes[1].lane == 3);
    assert(notes[2].time_ms == 1400 && notes[2].owner == ICX360_NOTE_OWNER_OPPONENT);
    assert(notes[3].time_ms == 1500 && notes[3].lane == 1);
    assert(notes[3].kind == ICX360_NOTE_HURT);
    assert(notes[4].time_ms == 1600 && notes[4].lane == 0);
    assert(notes[4].source_note_type == 1); /* blue bone */
    assert(notes[5].time_ms == 1700 && notes[5].lane == 3);
    assert(notes[6].time_ms == 1800 && notes[6].lane == 0);
    assert(notes[7].time_ms == 1900 && notes[7].owner == ICX360_NOTE_OWNER_OPPONENT);
    assert(notes[1].sustain_ms == 250 && notes[6].sustain_ms == 100);

    /* Third-character IDs are retained for chart-driven atlas selection. */
    {
        static const char third_character_chart[] =
            "{\"song\":{\"bpm\":120,\"player3\":\"cuphead\","
            "\"notes\":[{\"sectionNotes\":[]}]}}";
        ICX360_ChartInfo third_info;
        size_t third_count = 0;
        assert(icx360_chart_parse(third_character_chart,
            sizeof(third_character_chart) - 1, 8,
            notes, 8, &third_count, &third_info));
        assert(third_count == 0);
        assert(strcmp(third_info.player3, "cuphead") == 0);
    }

    /* Unknown encoded source note IDs must not degrade into standard notes. */
    {
        static const char unknown_note_type[] =
            "{\"song\":{\"notes\":[{\"sectionNotes\":[[1000,112,0]]}]}}";
        size_t rejected_count = 99;
        assert(!icx360_chart_parse(unknown_note_type,
            sizeof(unknown_note_type) - 1, 8, notes, 8,
            &rejected_count, &info));
        assert(rejected_count == 0);
    }

    /* JSON containers must reject missing separators, duplicate commas,
       trailing commas and non-string object keys. */
    {
        static const char malformed[][48] = {
            "{\"song\" {\"notes\":[]}}",
            "{\"song\":{\"notes\":[,]}}",
            "{\"song\":{\"notes\":[],}}",
            "{song:{\"notes\":[]}}",
            "{\"song\":{\"bpm\":01,\"notes\":[]}}",
            "{\"song\":{\"bpm\":NaN,\"notes\":[]}}",
            "{\"song\":{\"stage\":\"bad\\q\",\"notes\":[]}}",
            "{\"song\":{\"stage\":\"bad\\uZZZZ\",\"notes\":[]}}"
        };
        size_t malformed_i;
        for (malformed_i = 0; malformed_i < 8; ++malformed_i) {
            size_t rejected_count = 0;
            assert(!icx360_chart_parse(malformed[malformed_i],
                strlen(malformed[malformed_i]), 8, notes, 8,
                &rejected_count, &info));
        }
    }

    /* Excessively nested input must fail cleanly instead of exhausting
       the game thread's stack. */
    {
        char deeply_nested[320];
        size_t pos = 0, depth_i, rejected_count = 0;
        const char prefix[] = "{\"song\":{\"notes\":[],\"deep\":";
        memcpy(deeply_nested + pos, prefix, sizeof(prefix) - 1);
        pos += sizeof(prefix) - 1;
        for (depth_i = 0; depth_i < 140; ++depth_i)
            deeply_nested[pos++] = '[';
        for (depth_i = 0; depth_i < 140; ++depth_i)
            deeply_nested[pos++] = ']';
        deeply_nested[pos++] = '}';
        deeply_nested[pos++] = '}';
        assert(!icx360_chart_parse(deeply_nested, pos, 8, notes, 8,
            &rejected_count, &info));
    }

    /* A valid JSON prefix with trailing non-JSON bytes must be rejected. */
    {
        static const char trailing[] = "{\"song\":{\"notes\":[]}}garbage";
        size_t rejected_count = 99;
        assert(!icx360_chart_parse(trailing, sizeof(trailing) - 1,
            8, notes, 8, &rejected_count, &info));
        assert(rejected_count == 0);
    }
}



static void test_bonedoggle_chart_encoding(void)
{
    static const char json[] =
        "{\"song\":{\"bpm\":120,\"notes\":["
        "{\"mustHitSection\":true,\"sectionNotes\":["
        "[1000,0,0],[1100,12,0],[1200,16,0],[1300,20,0]]},"
        "{\"mustHitSection\":false,\"sectionNotes\":["
        "[1400,4,0],[1500,8,0],[1600,12,0]]}"
        "]}}";
    ICX360_Note notes[8];
    ICX360_ChartInfo info;
    size_t count = 0;

    assert(icx360_chart_parse(json, sizeof(json) - 1, 12, notes, 8, &count, &info));
    assert(info.data_jump == 12);
    assert(count == 7);
    assert(notes[0].time_ms == 1000 && notes[0].lane == 0);
    assert(notes[0].owner == ICX360_NOTE_OWNER_PLAYER);
    assert(notes[1].time_ms == 1100 && notes[1].lane == 0);
    assert(notes[1].source_note_type == 1);
    assert(notes[2].time_ms == 1200 && notes[2].owner == ICX360_NOTE_OWNER_OPPONENT);
    assert(notes[3].time_ms == 1300 && notes[3].owner == ICX360_NOTE_OWNER_PLAYER3);
    assert(notes[4].time_ms == 1400 && notes[4].lane == 0);
    assert(notes[4].owner == ICX360_NOTE_OWNER_PLAYER);
    assert(notes[5].time_ms == 1500 && notes[5].owner == ICX360_NOTE_OWNER_PLAYER3);
    assert(notes[6].time_ms == 1600 && notes[6].owner == ICX360_NOTE_OWNER_OPPONENT);
    assert(notes[4].source_note_type == 0);
    assert(notes[6].source_note_type == 1);
}

static void test_all_indie_cross_source_note_ids(void)
{
    /* Indie Cross uses data_jump=8 for regular songs: each source note ID
       occupies one block of eight raw lane values. */
    static const char json[] =
        "{\"song\":{\"bpm\":120,\"notes\":["
        "{\"mustHitSection\":true,\"sectionNotes\":["
        "[100,0,0],[200,8,0],[300,16,0],[400,24,0],"
        "[500,32,0],[600,40,0],[700,48,0],[800,56,0],"
        "[900,64,0],[1000,72,0],[1100,80,0],[1200,88,0],"
        "[1300,96,0],[1400,104,0]]}]}}";
    ICX360_Note notes[16];
    ICX360_ChartInfo info;
    size_t count = 0;

    assert(icx360_chart_parse(json, sizeof(json) - 1, 8, notes, 16, &count, &info));
    assert(count == 14);
    for (size_t i = 0; i < count; ++i) {
        assert(notes[i].lane == 0);
        assert(notes[i].source_note_type == i);
    }
    assert(notes[1].source_note_type == ICX360_SOURCE_NOTE_BLUE_BONES);
    assert(notes[5].source_note_type == ICX360_SOURCE_NOTE_PARRY);
    assert(notes[8].source_note_type == ICX360_SOURCE_NOTE_NIGHTMARE_RUN);
    assert(notes[11].source_note_type == ICX360_SOURCE_NOTE_BLUE_BOUNCE);
    assert(notes[12].source_note_type == ICX360_SOURCE_NOTE_ORANGE_BOUNCE);
    assert(notes[13].source_note_type == ICX360_SOURCE_NOTE_DEVIL_FIRE);

    /* Bonedoggle uses data_jump=12; the same 14 source IDs must survive. */
    static const char bonedoggle_json[] =
        "{\"song\":{\"bpm\":120,\"notes\":["
        "{\"mustHitSection\":true,\"sectionNotes\":["
        "[100,0,0],[200,12,0],[300,24,0],[400,36,0],"
        "[500,48,0],[600,60,0],[700,72,0],[800,84,0],"
        "[900,96,0],[1000,108,0],[1100,120,0],[1200,132,0],"
        "[1300,144,0],[1400,156,0]]}]}}";
    assert(icx360_chart_parse(bonedoggle_json, sizeof(bonedoggle_json) - 1,
                              12, notes, 16, &count, &info));
    assert(count == 14 && info.data_jump == 12);
    for (size_t i = 0; i < count; ++i) {
        assert(notes[i].lane == 0);
        assert(notes[i].source_note_type == i);
    }
}

static void test_nonplayer_notes_do_not_score(void)
{
    ICX360_Note notes[] = {
        { .time_ms = 100, .lane = 0, .owner = ICX360_NOTE_OWNER_OPPONENT },
        { .time_ms = 200, .lane = 1, .owner = ICX360_NOTE_OWNER_PLAYER3 },
        { .time_ms = 300, .lane = 2, .owner = ICX360_NOTE_OWNER_PLAYER }
    };
    ICX360_Rhythm game;
    const uint8_t no_press[4] = {0,0,0,0};

    assert(icx360_rhythm_init(&game, notes, 3));
    assert(icx360_rhythm_remaining(&game) == 1);
    icx360_rhythm_update(&game, 100, no_press);
    assert(notes[0].state == ICX360_NOTE_PENDING); /* visible through its hit window */
    assert(notes[1].state == ICX360_NOTE_PENDING);
    assert(game.misses == 0 && icx360_rhythm_remaining(&game) == 1);
    icx360_rhythm_update(&game, 100, no_press);
    assert(notes[0].state == ICX360_NOTE_PENDING);
    assert(notes[1].state == ICX360_NOTE_PENDING);
    icx360_rhythm_update(&game, 36, no_press);
    assert(notes[0].state == ICX360_NOTE_HIT);
    assert(notes[1].state == ICX360_NOTE_PENDING);
    assert(game.misses == 0 && icx360_rhythm_remaining(&game) == 1);
    icx360_rhythm_update(&game, 99, no_press);
    assert(notes[1].state == ICX360_NOTE_PENDING);
    icx360_rhythm_update(&game, 1, no_press);
    assert(notes[1].state == ICX360_NOTE_HIT);
    assert(game.misses == 0 && icx360_rhythm_remaining(&game) == 1);
}

static void test_hurt_note_penalty(void)
{
    ICX360_Note notes[] = {
        { .time_ms = 100, .lane = 2, .kind = ICX360_NOTE_HURT }
    };
    ICX360_Rhythm game;
    uint8_t pressed[4] = {0, 0, 1, 0};
    assert(icx360_rhythm_init(&game, notes, 1));
    icx360_rhythm_update(&game, 100, (const uint8_t[4]){0,0,0,0});
    icx360_rhythm_update(&game, 0, pressed);
    assert(notes[0].state == ICX360_NOTE_MISSED);
    assert(game.hits == 0 && game.misses == 1 && game.combo == 0);
    assert(game.health_milli == 300);
    assert(game.last_judgement == ICX360_JUDGE_MISS);
    assert(game.miss_serial == 1 && game.last_miss_lane == 2);
    assert(game.last_miss_kind == ICX360_NOTE_HURT);
    assert(game.hit_serial == 0); /* Hurt Notes are penalties, not character hits. */
}

static void test_special_note_animation_events(void)
{
    ICX360_Note notes[] = {
        { .time_ms = 100, .lane = 1, .kind = ICX360_NOTE_ALT_ANIMATION, .source_note_type = 6 },
        { .time_ms = 200, .lane = 2, .kind = ICX360_NOTE_NO_ANIMATION }
    };
    ICX360_Rhythm game;
    uint8_t pressed[4] = {0,0,0,0};
    assert(icx360_rhythm_init(&game, notes, 2));
    icx360_rhythm_update(&game, 100, pressed);
    pressed[1] = 1;
    icx360_rhythm_update(&game, 0, pressed);
    assert(game.hit_serial == 1);
    assert(game.last_hit_lane == 1);
    assert(game.last_hit_kind == ICX360_NOTE_ALT_ANIMATION);
    assert(game.last_hit_source_type == 6);
    pressed[1] = 0; pressed[2] = 1;
    icx360_rhythm_update(&game, 100, pressed);
    assert(game.hit_serial == 2);
    assert(game.last_hit_lane == 2);
    assert(game.last_hit_kind == ICX360_NOTE_NO_ANIMATION);
}

static void test_indie_cross_mechanic_events(void)
{
    ICX360_Note notes[] = {
        { .time_ms = 100, .lane = 0, .source_note_type = ICX360_SOURCE_NOTE_PARRY },
        { .time_ms = 200, .lane = 1, .source_note_type = ICX360_SOURCE_NOTE_INK },
        { .time_ms = 300, .lane = 2, .source_note_type = ICX360_SOURCE_NOTE_BLUE_BONES },
        { .time_ms = 400, .lane = 3, .source_note_type = ICX360_SOURCE_NOTE_ORANGE_BONES }
    };
    ICX360_Rhythm game;
    uint8_t pressed[4] = {0,0,0,0};
    assert(icx360_rhythm_init(&game, notes, 4));

    icx360_rhythm_update(&game, 100, pressed);
    pressed[0] = 1;
    icx360_rhythm_update(&game, 0, pressed);
    assert(game.last_mechanic_event == ICX360_MECHANIC_PARRY);
    assert(game.last_mechanic_source_type == ICX360_SOURCE_NOTE_PARRY);
    assert(game.last_mechanic_was_hit && game.parry_count == 1);
    assert(game.mechanic_event_serial == 1);

    pressed[0] = 0; pressed[1] = 1;
    icx360_rhythm_update(&game, 100, pressed);
    assert(game.last_mechanic_event == ICX360_MECHANIC_INK);
    assert(game.ink_progress == 1 && game.mechanic_event_serial == 2);

    /* Blue bones are hazardous on contact; the engine emits an event rather
       than guessing a difficulty-specific health penalty here. */
    pressed[1] = 0; pressed[2] = 1;
    icx360_rhythm_update(&game, 100, pressed);
    assert(game.last_mechanic_event == ICX360_MECHANIC_HAZARD);
    assert(game.last_mechanic_was_hit && game.mechanic_event_serial == 3);
    assert(game.big_hit_serial == 1 && game.hits == 1);

    /* Orange bones punish a miss, not a successful dodge. */
    pressed[2] = 0;
    icx360_rhythm_update(&game, 267, pressed);
    assert(game.last_mechanic_event == ICX360_MECHANIC_HAZARD);
    assert(!game.last_mechanic_was_hit);
    assert(game.last_mechanic_source_type == ICX360_SOURCE_NOTE_ORANGE_BONES);
    assert(game.mechanic_event_serial == 4);

    icx360_rhythm_reset(&game);
    assert(game.mechanic_event_serial == 0);
    assert(game.last_mechanic_event == ICX360_MECHANIC_NONE);
    assert(game.parry_count == 0 && game.ink_progress == 0);
}

static void test_hazard_rules(void)
{
    ICX360_Note notes[] = {
        { .time_ms = 100, .lane = 0, .source_note_type = ICX360_SOURCE_NOTE_BLUE_BONES },
        { .time_ms = 300, .lane = 1, .source_note_type = ICX360_SOURCE_NOTE_INK },
        { .time_ms = 500, .lane = 2, .source_note_type = ICX360_SOURCE_NOTE_DEVIL_FIRE },
        { .time_ms = 700, .lane = 3, .source_note_type = ICX360_SOURCE_NOTE_ORANGE_BONES },
        { .time_ms = 900, .lane = 0, .source_note_type = ICX360_SOURCE_NOTE_FLASH },
        { .time_ms = 1100, .lane = 1, .source_note_type = ICX360_SOURCE_NOTE_BLUE_BOUNCE }
    };
    ICX360_Rhythm game;
    const uint8_t none[4] = {0,0,0,0};
    uint8_t press[4] = {0,0,0,0};

    /* Dodging avoid-notes and ignoring ink never costs a miss. */
    assert(icx360_rhythm_init(&game, notes, 3));
    icx360_rhythm_update(&game, 1000, none);
    assert(game.misses == 0 && game.combo == 0 && game.health_milli == 500);
    assert(game.big_hit_serial == 0 && icx360_rhythm_remaining(&game) == 0);

    /* Touching blue bones costs 0.8 source health (400) and earns nothing. */
    assert(icx360_rhythm_init(&game, notes, 3));
    icx360_rhythm_update(&game, 100, none);
    press[0] = 1;
    icx360_rhythm_update(&game, 0, press);
    assert(game.health_milli == 500 - ICX360_BIG_HIT_HEALTH_MILLI);
    assert(game.hits == 0 && game.score == 0 && game.combo == 0);
    assert(game.vocals_muted && game.miss_serial == 1); /* miss animation */

    /* Devil fire contact is -0.4 and ignores the lethal setting. */
    assert(icx360_rhythm_init(&game, notes + 2, 1));
    game.hazard_mode = ICX360_HAZARD_LETHAL;
    icx360_rhythm_update(&game, 500, none);
    press[0] = 0; press[2] = 1;
    icx360_rhythm_update(&game, 0, press);
    assert(game.health_milli == 500 - ICX360_FIRE_HEALTH_MILLI && !game.game_over);
    press[2] = 0;

    /* Missing orange bones is a big hit but not a combo-breaking miss. */
    assert(icx360_rhythm_init(&game, notes + 3, 1));
    icx360_rhythm_update(&game, 867, none);
    assert(game.misses == 0 && game.big_hit_serial == 1);
    assert(game.health_milli == 500 - ICX360_BIG_HIT_HEALTH_MILLI);
    /* Lethal mode (source mechanicType 0) kills on any big hit. */
    assert(icx360_rhythm_init(&game, notes + 3, 1));
    game.hazard_mode = ICX360_HAZARD_LETHAL;
    icx360_rhythm_update(&game, 867, none);
    assert(game.game_over && game.health_milli == 0);
    /* Disabled mechanics convert orange bones into a normal note. */
    assert(icx360_rhythm_init(&game, notes + 3, 1));
    game.hazard_mode = ICX360_HAZARD_DISABLED;
    icx360_rhythm_update(&game, 867, none);
    assert(game.misses == 1 && game.big_hit_serial == 0 &&
           game.health_milli == 500 - ICX360_MISS_HEALTH_MILLI);

    /* Disabled mechanics remove flash notes, except in Nightmare songs. */
    assert(icx360_rhythm_init(&game, notes + 4, 1));
    game.hazard_mode = ICX360_HAZARD_DISABLED;
    icx360_rhythm_update(&game, 1200, none);
    assert(game.mechanic_event_serial == 0 && game.misses == 0);
    assert(icx360_rhythm_init(&game, notes + 4, 1));
    game.hazard_mode = ICX360_HAZARD_DISABLED;
    game.nightmare_song = 1;
    icx360_rhythm_update(&game, 1200, none);
    assert(game.mechanic_event_serial == 1 && !game.last_mechanic_was_hit);
    assert(game.misses == 0 && game.vocals_muted); /* flash sequence, no miss */

    /* Blue bounce (11): contact is a big hit, but late is a NORMAL miss. */
    assert(icx360_rhythm_init(&game, notes + 5, 1));
    icx360_rhythm_update(&game, 1267, none);
    assert(game.misses == 1 && game.big_hit_serial == 0);
}

static void test_judgement_windows_and_ink(void)
{
    ICX360_Note notes[] = {
        { .time_ms = 1000, .lane = 0 },
        { .time_ms = 2000, .lane = 1 },
        { .time_ms = 3000, .lane = 2, .source_note_type = ICX360_SOURCE_NOTE_INK },
        { .time_ms = 4000, .lane = 3 }
    };
    ICX360_Rhythm game;
    const uint8_t none[4] = {0,0,0,0};
    uint8_t press[4] = {0,0,0,0};

    /* 150 ms late is a "shit": -300, -0.2 health, a miss, combo restarts at 1. */
    assert(icx360_rhythm_init(&game, notes, 4));
    icx360_rhythm_update(&game, 1150, none);
    press[0] = 1;
    icx360_rhythm_update(&game, 0, press);
    assert(game.last_judgement == ICX360_JUDGE_SHIT && game.score == -300);
    assert(game.misses == 1 && game.combo == 1 && game.health_milli == 400);
    press[0] = 0;

    /* 120 ms early is "bad": score 0, -0.06 health. */
    icx360_rhythm_update(&game, 730, none);
    press[1] = 1;
    icx360_rhythm_update(&game, 0, press);
    assert(game.last_judgement == ICX360_JUDGE_BAD && game.score == -300);
    assert(game.health_milli == 370);
    press[1] = 0;

    /* Ink notes only accept the narrow +/-33 ms window and award no score. */
    icx360_rhythm_update(&game, 1000, none);   /* song time 2880... */
    assert(game.song_time_ms == 2880);
    press[2] = 1;
    icx360_rhythm_update(&game, 0, press);     /* 120 ms early: too wide */
    assert(game.ink_progress == 0);
    icx360_rhythm_update(&game, 100, press);   /* 20 ms early: inside */
    assert(game.ink_progress == 1 && game.mechanic_event_serial == 1);
    assert(game.vocals_muted && game.hits == 1);
    press[2] = 0;

    /* The ink counter resets 3.2 s after the last ink hit. */
    icx360_rhythm_update(&game, ICX360_INK_RESET_MS - 1, none);
    assert(game.ink_progress == 1);
    icx360_rhythm_update(&game, 1, none);
    assert(game.ink_progress == 0);

    /* A normal hit un-mutes the vocals. */
    assert(icx360_rhythm_init(&game, notes + 3, 1));
    game.vocals_muted = 1;
    icx360_rhythm_update(&game, 4000, none);
    press[3] = 1;
    icx360_rhythm_update(&game, 0, press);
    assert(game.hits == 1 && !game.vocals_muted);
}

static void test_ink_death_and_parry_card(void)
{
    ICX360_Note notes[7];
    ICX360_Rhythm game;
    uint8_t press[4] = {0,0,0,0};
    for (unsigned i = 0; i < 6; ++i)
        notes[i] = (ICX360_Note){ .time_ms = 100u * (i + 1), .lane = 0,
            .source_note_type = ICX360_SOURCE_NOTE_INK };
    notes[6] = (ICX360_Note){ .time_ms = 800, .lane = 1,
        .source_note_type = ICX360_SOURCE_NOTE_PARRY };
    assert(icx360_rhythm_init(&game, notes, 7));
    icx360_rhythm_update(&game, 100, press);
    press[0] = 1;
    for (unsigned i = 0; i < 5; ++i) {
        icx360_rhythm_update(&game, 0, press);
        assert(game.ink_progress == i + 1 && !game.game_over);
        press[0] = 0;
        icx360_rhythm_update(&game, 100, press);
        press[0] = 1;
    }
    /* The sixth ink hit inside the window kills regardless of the mode. */
    icx360_rhythm_update(&game, 0, press);
    assert(game.game_over && game.health_milli == 0);

    assert(icx360_rhythm_init(&game, notes + 6, 1));
    icx360_rhythm_update(&game, 800, (const uint8_t[4]){0,0,0,0});
    press[0] = 0; press[1] = 1;
    icx360_rhythm_update(&game, 0, press);
    assert(game.card_ready && game.parry_count == 1 && game.hits == 1);
    assert(game.health_milli == 600); /* extra heal on a sick parry: +0.2 */
}

static void test_health_game_over(void)
{
    ICX360_Note notes[] = {
        { .time_ms=100, .lane=0 }, { .time_ms=300, .lane=1 },
        { .time_ms=500, .lane=2 }, { .time_ms=700, .lane=3 },
        { .time_ms=900, .lane=0 }, { .time_ms=1100, .lane=1 },
        { .time_ms=1300, .lane=2 }
    };
    ICX360_Rhythm game;
    const uint8_t no_press[4] = {0,0,0,0};
    assert(icx360_rhythm_init(&game, notes, 7));
    /* Each late normal note costs 0.16 source health (80), so seven misses
       are needed to empty the 500 starting health. */
    for (unsigned i=0; i<7; ++i)
        icx360_rhythm_update(&game, i==0 ? 267 : 200, no_press);
    assert(game.misses==7 && game.health_milli==0 && game.game_over);
    assert(game.miss_serial == 7);
    icx360_rhythm_update(&game, 1000, no_press);
    assert(game.song_time_ms==1467);
    icx360_rhythm_reset(&game);
    assert(game.health_milli==500 && !game.game_over);
    assert(game.miss_serial == 0);
}

static void test_session_flow(void)
{
    ICX360_Note notes[] = {
        { .time_ms = 100, .lane = 0 },
        { .time_ms = 200, .lane = 1 }
    };
    ICX360_Song song = {0};
    ICX360_AudioMixer mixer;
    ICX360_Session session;
    ICX360_Input input = {0};

    icx360_audio_mixer_init(&mixer);
    song.loaded = 1;
    song.notes = notes;
    song.note_count = 2;
    assert(icx360_rhythm_init(&song.rhythm, notes, 2));
    song.started = 1;
    assert(icx360_session_init(&session, &song, &mixer));
    assert(session.state == ICX360_SESSION_READY);

    session.state = ICX360_SESSION_PLAYING;
    song.started = 1;
    mixer.mixed_frames = 4800;
    input.lane_pressed[0] = true;
    input.lane_held[0] = true;
    icx360_session_update(&session, &input);
    assert(song.rhythm.hits == 1);
    assert(session.state == ICX360_SESSION_PLAYING);

    memset(&input, 0, sizeof(input));
    input.pause_pressed = true;
    icx360_session_update(&session, &input);
    assert(session.state == ICX360_SESSION_PAUSED && song.paused);

    memset(&input, 0, sizeof(input));
    input.confirm_pressed = true;
    icx360_session_update(&session, &input);
    assert(session.state == ICX360_SESSION_PLAYING && !song.paused);

    mixer.mixed_frames = 9600;
    memset(&input, 0, sizeof(input));
    input.lane_pressed[1] = true;
    input.lane_held[1] = true;
    icx360_session_update(&session, &input);
    assert(song.rhythm.hits == 2);
    /* Exhausting chart notes must not cut off the instrumental outro. */
    assert(session.state == ICX360_SESSION_PLAYING);
    assert(song.started && !song.paused);
    song.instrumental_eof = 1; /* synthetic test song has no PCM ring */
    icx360_session_update(&session, &input);
    assert(session.state == ICX360_SESSION_RESULTS);
    assert(!song.started && !song.paused);

    /* Session-level integration: a chart Dodge event is dispatched on the
       song clock and RB input reaches the active dodge mechanic. */
    memset(&song, 0, sizeof(song));
    memset(&session, 0, sizeof(session));
    memset(&input, 0, sizeof(input));
    song.loaded = 1;
    song.notes = notes;
    song.note_count = 2;
    assert(icx360_rhythm_init(&song.rhythm, notes, 2));
    song.timeline.initial_bpm = 120.0f;
    song.timeline.event_count = 1;
    song.timeline.events[0].time_ms = 0;
    strcpy(song.timeline.events[0].name, "Dodge");
    strcpy(song.timeline.events[0].value1, "sans");
    strcpy(song.timeline.events[0].value2, "");
    assert(icx360_session_init(&session, &song, &mixer));
    session.state = ICX360_SESSION_PLAYING;
    song.started = 1;
    mixer.mixed_frames = 0;
    input.dodge_pressed = true;
    icx360_session_update(&session, &input);
    assert(session.dodge.active && session.dodge.pressed &&
           session.dodge.dodge_count == 1);
}

static void test_ogg_stream_api(void)
{
    ICX360_OggStream stream = {0};
    float pcm[ICX360_OGG_STREAM_MAX_FRAMES * 2u];
    assert(!icx360_ogg_stream_open(&stream, "/definitely/not/a/real/song.ogg"));
    assert(stream.decoder == NULL);
    assert(icx360_ogg_stream_read(&stream, pcm, 1) == 0);
    assert(icx360_ogg_stream_read(&stream, pcm, ICX360_OGG_STREAM_MAX_FRAMES + 1u) == 0);
    icx360_ogg_stream_close(&stream);
}


static void test_pcm_ring_buffer(void)
{
    float storage[8]; /* four stereo frames, three usable */
    float input[10] = {
        0.1f, -0.1f, 0.2f, -0.2f, 0.3f, -0.3f,
        0.4f, -0.4f, 0.5f, -0.5f
    };
    float output[10] = {0};
    ICX360_PcmRing ring;

    assert(icx360_pcm_ring_init(&ring, storage, 4));
    assert(icx360_pcm_ring_free(&ring) == 3);
    assert(icx360_pcm_ring_write(&ring, input, 3) == 3);
    assert(icx360_pcm_ring_available(&ring) == 3);
    assert(icx360_pcm_ring_free(&ring) == 0);
    assert(icx360_pcm_ring_write(&ring, input + 6, 1) == 0);

    assert(icx360_pcm_ring_read(&ring, output, 2) == 2);
    assert(output[0] == 0.1f && output[1] == -0.1f);
    assert(output[2] == 0.2f && output[3] == -0.2f);

    /* Wrap the write cursor, then read across the physical end. */
    assert(icx360_pcm_ring_write(&ring, input + 6, 2) == 2);
    assert(icx360_pcm_ring_available(&ring) == 3);
    assert(icx360_pcm_ring_read(&ring, output, 3) == 3);
    assert(output[0] == 0.3f && output[1] == -0.3f);
    assert(output[2] == 0.4f && output[3] == -0.4f);
    assert(output[4] == 0.5f && output[5] == -0.5f);

    assert(icx360_pcm_ring_read(&ring, output, 1) == 0);
    assert(ring.underrun_frames == 1);
    icx360_pcm_ring_mark_eof(&ring);
    assert(icx360_pcm_ring_drained(&ring));
    assert(icx360_pcm_ring_write(&ring, input, 1) == 0);
    icx360_pcm_ring_clear(&ring);
    assert(!ring.eof && ring.underrun_frames == 0);
    assert(icx360_pcm_ring_free(&ring) == 3);
}

static void test_streaming_audio_voice(void)
{
    float storage[16] = {0};
    float pcm[12] = {
        0.25f, -0.25f, 0.5f, -0.5f, 0.75f, -0.75f,
        0.1f, -0.1f, 0.1f, -0.1f, 0.1f, -0.1f
    };
    float output[ICX360_AUDIO_FRAME_FLOATS];
    ICX360_PcmRing ring;
    ICX360_AudioMixer mixer;

    assert(icx360_pcm_ring_init(&ring, storage, 8));
    assert(icx360_pcm_ring_write(&ring, pcm, 6) == 6);
    icx360_pcm_ring_mark_eof(&ring);
    icx360_audio_mixer_init(&mixer);
    assert(icx360_audio_stream_voice_set(&mixer, 0, &ring, 48000, 1.0f));
    icx360_audio_voice_play(&mixer, 0, 1);
    icx360_audio_mix_frame(&mixer, output);
    assert(output[0] == 0.25f);
    assert(output[1] == 0.5f);
    assert(output[2] == 0.75f);
    assert(!mixer.voices[0].playing);
    assert(ring.underrun_frames == 0); /* EOF silence is not an underrun. */
}

static void test_audio_mixer(void)
{
    float samples[600];
    float output[ICX360_AUDIO_FRAME_FLOATS];
    ICX360_AudioMixer mixer;
    for (size_t i = 0; i < 300; ++i) {
        samples[i * 2] = 0.25f;
        samples[i * 2 + 1] = -0.125f;
    }
    icx360_audio_mixer_init(&mixer);
    assert(icx360_audio_voice_set(&mixer, 0, samples, 300, 48000, 1.0f, 0));
    icx360_audio_voice_play(&mixer, 0, 1);
    icx360_audio_mix_frame(&mixer, output);
    assert(output[0] == 0.25f);
    assert(output[ICX360_AUDIO_FRAME_SAMPLES] == -0.125f);
    assert(output[2u * ICX360_AUDIO_FRAME_SAMPLES] > 0.0f);
    assert(output[3u * ICX360_AUDIO_FRAME_SAMPLES] == 0.0f);
    assert(output[4u * ICX360_AUDIO_FRAME_SAMPLES] > 0.0f);
    assert(output[5u * ICX360_AUDIO_FRAME_SAMPLES] < 0.0f);
    assert(icx360_audio_time_ms(&mixer) == 5);
    icx360_audio_voice_pause(&mixer, 0, 1);
    icx360_audio_mix_frame(&mixer, output);
    assert(output[0] == 0.0f);
    icx360_audio_voice_play(&mixer, 0, 1);
    icx360_audio_voice_stop(&mixer, 0);
    assert(!mixer.voices[0].playing);

    /* Non-finite decoded samples are silenced before reaching the device. */
    samples[0] = NAN;
    samples[1] = INFINITY;
    assert(icx360_audio_voice_set(&mixer, 1, samples, 300, 48000, 1.0f, 0));
    icx360_audio_voice_play(&mixer, 1, 1);
    icx360_audio_mix_frame(&mixer, output);
    for (size_t i = 0; i < ICX360_AUDIO_FRAME_FLOATS; ++i)
        assert(isfinite(output[i]));
    assert(output[0] == 0.0f && output[ICX360_AUDIO_FRAME_SAMPLES] == 0.0f);
}

static void test_timeline_rejects_invalid_tempo_metadata(void)
{
    ICX360_Timeline timeline;
    const char *bad_change =
        "{\"song\":{\"bpm\":120,\"notes\":[{\"changeBPM\":\"true\",\"bpm\":150}]}}";
    const char *missing_bpm =
        "{\"song\":{\"bpm\":120,\"notes\":[{\"changeBPM\":true}]}}";
    const char *zero_steps =
        "{\"song\":{\"bpm\":120,\"notes\":[{\"lengthInSteps\":0}]}}";
    const char *fractional_steps =
        "{\"song\":{\"bpm\":120,\"notes\":[{\"lengthInSteps\":1.5}]}}";
    assert(!icx360_chart_parse_timeline(bad_change, strlen(bad_change), &timeline));
    assert(timeline.bpm_count == 0 && timeline.event_count == 0);
    assert(!icx360_chart_parse_timeline(missing_bpm, strlen(missing_bpm), &timeline));
    assert(timeline.bpm_count == 0 && timeline.event_count == 0);
    assert(!icx360_chart_parse_timeline(zero_steps, strlen(zero_steps), &timeline));
    assert(timeline.bpm_count == 0 && timeline.event_count == 0);
    assert(!icx360_chart_parse_timeline(fractional_steps, strlen(fractional_steps), &timeline));
    assert(timeline.bpm_count == 0 && timeline.event_count == 0);
}

static void test_timeline_rejects_oversized_event_text(void)
{
    ICX360_Timeline timeline;
    char json[512];
    size_t p = 0;
    p += (size_t)snprintf(json + p, sizeof(json) - p,
        "{\"song\":{\"bpm\":120,\"notes\":[],\"events\":[[0,[[\"");
    memset(json + p, 'N', sizeof(timeline.events[0].name));
    p += sizeof(timeline.events[0].name);
    p += (size_t)snprintf(json + p, sizeof(json) - p,
        "\",\"v\"]]]}}");
    assert(!icx360_chart_parse_timeline(json, p, &timeline));
    assert(timeline.event_count == 0 && timeline.bpm_count == 0);

    p = 0;
    p += (size_t)snprintf(json + p, sizeof(json) - p,
        "{\"song\":{\"bpm\":120,\"notes\":[],\"events\":[[0,[[\"Dodge\",\"");
    memset(json + p, 'V', sizeof(timeline.events[0].value1));
    p += sizeof(timeline.events[0].value1);
    p += (size_t)snprintf(json + p, sizeof(json) - p, "\"]]]}}");
    assert(!icx360_chart_parse_timeline(json, p, &timeline));
    assert(timeline.event_count == 0 && timeline.bpm_count == 0);
}

static void test_timeline_rejects_malformed_event_metadata(void)
{
    ICX360_Timeline timeline;
    const char *wrong_events_type =
        "{\"song\":{\"bpm\":120,\"notes\":[],\"events\":{}}}";
    const char *missing_event_time =
        "{\"song\":{\"bpm\":120,\"notes\":[],\"events\":[[]]}}";
    const char *bad_event_time =
        "{\"song\":{\"bpm\":120,\"notes\":[],\"events\":[[\"late\",[]]]}}";
    const char *wrong_event_list =
        "{\"song\":{\"bpm\":120,\"notes\":[],\"events\":[[0,{}]]}}";
    const char *missing_event_name =
        "{\"song\":{\"bpm\":120,\"notes\":[],\"events\":[[0,[[1,\"sans\"]]]]}}";
    const char *extra_group_field =
        "{\"song\":{\"bpm\":120,\"notes\":[],\"events\":[[0,[],1]]}}";
    const char *object_event_value =
        "{\"song\":{\"bpm\":120,\"notes\":[],\"events\":[[0,[[\"Dodge\",{}]]]]}}";
    const char *extra_event_value =
        "{\"song\":{\"bpm\":120,\"notes\":[],\"events\":[[0,[[\"Dodge\",1,2,3]]]]}}";
    assert(!icx360_chart_parse_timeline(wrong_events_type, strlen(wrong_events_type), &timeline));
    assert(timeline.event_count == 0 && timeline.bpm_count == 0);
    assert(!icx360_chart_parse_timeline(missing_event_time, strlen(missing_event_time), &timeline));
    assert(timeline.event_count == 0 && timeline.bpm_count == 0);
    assert(!icx360_chart_parse_timeline(bad_event_time, strlen(bad_event_time), &timeline));
    assert(timeline.event_count == 0 && timeline.bpm_count == 0);
    assert(!icx360_chart_parse_timeline(wrong_event_list, strlen(wrong_event_list), &timeline));
    assert(timeline.event_count == 0 && timeline.bpm_count == 0);
    assert(!icx360_chart_parse_timeline(missing_event_name, strlen(missing_event_name), &timeline));
    assert(timeline.event_count == 0 && timeline.bpm_count == 0);
    assert(!icx360_chart_parse_timeline(extra_group_field, strlen(extra_group_field), &timeline));
    assert(timeline.event_count == 0 && timeline.bpm_count == 0);
    assert(!icx360_chart_parse_timeline(object_event_value, strlen(object_event_value), &timeline));
    assert(timeline.event_count == 0 && timeline.bpm_count == 0);
    assert(!icx360_chart_parse_timeline(extra_event_value, strlen(extra_event_value), &timeline));
    assert(timeline.event_count == 0 && timeline.bpm_count == 0);
}

static void test_timeline_capacity_is_not_silently_truncated(void)
{
    ICX360_Timeline timeline;
    char json[60000];
    size_t pos = 0, i;
    const char prefix[] = "{\"song\":{\"bpm\":120,\"notes\":[],\"events\":[";
    const char event[] = "[0,[[\"Dodge\",\"sans\",\"\"]]]";
    memcpy(json + pos, prefix, sizeof(prefix) - 1);
    pos += sizeof(prefix) - 1;
    for (i = 0; i < ICX360_TIMELINE_MAX_EVENTS + 1; ++i) {
        if (i != 0) json[pos++] = ',';
        memcpy(json + pos, event, sizeof(event) - 1);
        pos += sizeof(event) - 1;
    }
    json[pos++] = ']';
    json[pos++] = '}';
    json[pos++] = '}';
    json[pos] = '\0';
    assert(!icx360_chart_parse_timeline(json, pos, &timeline));
    assert(timeline.event_count == 0 && timeline.bpm_count == 0);
}

static void test_timeline_bpm_events_and_speed(void)
{
    static const char json[] =
        "{\"song\":{\"bpm\":120,\"speed\":2,\"notes\":["
        "{\"lengthInSteps\":16,\"mustHitSection\":true,\"sectionNotes\":[]},"
        "{\"lengthInSteps\":16,\"changeBPM\":true,\"bpm\":60,\"sectionNotes\":[]},"
        "{\"lengthInSteps\":16,\"sectionNotes\":[]}],"
        "\"events\":[[9000,[[\"Change Scroll Speed\",\"2\",\"0\"]]],"
        "[3000,[[\"Change Scroll Speed\",\"1.5\",\"2\"],[\"Camera Zoom\",0.9,null]]]]}}";
    ICX360_Timeline tl;

    assert(icx360_chart_parse_timeline(json, sizeof(json) - 1, &tl));
    /* 16 steps at 120 BPM = 2000 ms, so the tempo change lands at 2000 ms. */
    assert(tl.initial_bpm == 120.0f && tl.bpm_count == 1);
    assert(tl.bpm[0].time_ms == 2000 && tl.bpm[0].bpm == 60.0f);
    assert(icx360_timeline_bpm_at(&tl, 1999) == 120.0f);
    assert(icx360_timeline_bpm_at(&tl, 2000) == 60.0f);
    /* 2000 ms @120 = 4 beats, then 1000 ms @60 = 1 beat. */
    assert(icx360_timeline_beat_at(&tl, 3000) > 4.999 &&
           icx360_timeline_beat_at(&tl, 3000) < 5.001);

    assert(tl.event_count == 3);
    assert(tl.events[0].time_ms == 3000 && tl.events[2].time_ms == 9000);
    assert(strcmp(tl.events[1].name, "Camera Zoom") == 0);
    assert(strcmp(tl.events[1].value1, "0.9") == 0 && tl.events[1].value2[0] == '\0');
    assert(icx360_timeline_first_event_at_or_after(&tl, 3001) == 2);

    /* Base 2.0: unchanged, tween midpoint (2 -> 3 over 2 s), settled, snap. */
    assert(icx360_timeline_scroll_speed_at(&tl, 2.0f, 2999) == 2.0f);
    assert(icx360_timeline_scroll_speed_at(&tl, 2.0f, 4000) == 2.5f);
    assert(icx360_timeline_scroll_speed_at(&tl, 2.0f, 6000) == 3.0f);
    assert(icx360_timeline_scroll_speed_at(&tl, 2.0f, 9000) == 4.0f);

    assert(!icx360_chart_parse_timeline("{\"song\":{}}", 12, &tl));

    /* Equal-time chart commands must retain their JSON source order. */
    {
        static const char simultaneous[] =
            "{\"song\":{\"bpm\":120,\"notes\":[],\"events\":["
            "[1000,[[\"Add Camera Zoom\",\"0.1\",\"\"]]],"
            "[1000,[[\"Bump Rate\",\"2\",\"\"]]]"
            "]}}";
        assert(icx360_chart_parse_timeline(simultaneous,
            sizeof(simultaneous) - 1, &tl));
        assert(tl.event_count == 2);
        assert(tl.events[0].time_ms == tl.events[1].time_ms);
        assert(strcmp(tl.events[0].name, "Add Camera Zoom") == 0);
        assert(strcmp(tl.events[1].name, "Bump Rate") == 0);
    }

    /* Invalid/non-finite scroll multipliers cannot poison render speed. */
    memset(&tl, 0, sizeof(tl));
    tl.event_count = 4;
    for (size_t i = 0; i < tl.event_count; ++i) {
        tl.events[i].time_ms = (uint32_t)((i + 1) * 100);
        strcpy(tl.events[i].name, "Change Scroll Speed");
    }
    strcpy(tl.events[0].value1, "nan");
    strcpy(tl.events[0].value2, "1");
    strcpy(tl.events[1].value1, "inf");
    strcpy(tl.events[1].value2, "1");
    strcpy(tl.events[2].value1, "not-a-number");
    strcpy(tl.events[2].value2, "1");
    strcpy(tl.events[3].value1, "2");
    strcpy(tl.events[3].value2, "nan"); /* malformed duration snaps */
    assert(icx360_timeline_scroll_speed_at(&tl, 2.0f, 1000) == 4.0f);

    /* Extreme step counts saturate instead of overflowing uint32_t time. */
    assert(icx360_timeline_time_at_step(&tl, 0) == 0);
    assert(icx360_timeline_time_at_step(&tl, 2147483647) == UINT32_MAX);
}

static void test_camera_beats_and_events(void)
{
    ICX360_Timeline tl;
    ICX360_Camera cam;
    memset(&tl, 0, sizeof(tl));
    tl.initial_bpm = 120.0f; /* one beat every 500 ms */
    tl.event_count = 3;
    tl.events[0].time_ms = 3000;
    strcpy(tl.events[0].name, "Add Camera Zoom");
    strcpy(tl.events[0].value1, "0.1");
    tl.events[1].time_ms = 5000;
    strcpy(tl.events[1].name, "Set Camera Zoom");
    strcpy(tl.events[1].value1, "0.8");
    tl.events[2].time_ms = 5500;
    strcpy(tl.events[2].name, "Bump Rate");
    strcpy(tl.events[2].value1, "2");

    icx360_camera_init(&cam, 1.0f);
    icx360_camera_update(&cam, &tl, 1);
    icx360_camera_update(&cam, &tl, 1900);
    assert(cam.zoom < 1.001f);                 /* no bump before beat 4 */
    icx360_camera_update(&cam, &tl, 2000);     /* beat 4 -> bump */
    assert(cam.zoom > 1.01f && cam.hud_zoom > 1.02f);
    icx360_camera_update(&cam, &tl, 2900);     /* decayed back toward base */
    assert(cam.zoom < 1.002f);
    icx360_camera_update(&cam, &tl, 3001);     /* chart event fires once */
    assert(cam.zoom > 1.09f && cam.next_event == 1);
    icx360_camera_update(&cam, &tl, 5000);
    assert(cam.base_zoom == 0.8f && cam.next_event == 2);
    icx360_camera_update(&cam, &tl, 5500);
    assert(cam.bump_every_beats == 2 && cam.next_event == 3);
    icx360_camera_update(&cam, &tl, 6000); /* new rate bumps on beat 12 */
    assert(cam.zoom > cam.base_zoom);

    /* Rewinding playback restores stage defaults and replays script events;
       chart zoom/bump changes from the previous pass must not leak into retry. */
    icx360_camera_update(&cam, &tl, 10);
    assert(cam.next_event == 0);
    assert(cam.base_zoom == 1.0f && cam.zoom == 1.0f);
    assert(cam.hud_zoom == 1.0f && cam.bump_every_beats == 4);

    /* Explicit reset also restores the original stage camera configuration. */
    icx360_camera_update(&cam, &tl, 5500);
    assert(cam.base_zoom == 0.8f && cam.bump_every_beats == 2);
    icx360_camera_reset(&cam);
    assert(cam.base_zoom == 1.0f && cam.bump_every_beats == 4);

    /* Non-finite defaults and malformed chart zoom values must never poison
       the camera transform or reach the renderer. */
    icx360_camera_init(&cam, NAN);
    assert(cam.base_zoom == 1.0f && cam.zoom == 1.0f);
    /* Isolate the malformed events: replaying the earlier valid zoom events
       would legitimately change base_zoom before these rejection checks. */
    memset(&tl.events, 0, sizeof(tl.events));
    tl.event_count = 2;
    tl.events[0].time_ms = 6500;
    strcpy(tl.events[0].name, "Add Camera Zoom");
    strcpy(tl.events[0].value1, "NaN");
    strcpy(tl.events[0].value2, "1e9999");
    tl.events[1].time_ms = 7000;
    strcpy(tl.events[1].name, "Set Camera Zoom");
    strcpy(tl.events[1].value1, "inf");
    icx360_camera_update(&cam, &tl, 7000);
    assert(isfinite(cam.zoom) && isfinite(cam.hud_zoom));
    assert(cam.base_zoom == 1.0f);

    /* Bump Rate accepts only complete, bounded positive integers. */
    memset(&tl.events, 0, sizeof(tl.events));
    tl.event_count = 3;
    tl.events[0].time_ms = 100;
    strcpy(tl.events[0].name, "Bump Rate");
    strcpy(tl.events[0].value1, "12oops");
    tl.events[1].time_ms = 200;
    strcpy(tl.events[1].name, "Bump Rate");
    strcpy(tl.events[1].value1, "999999999999999999999");
    tl.events[2].time_ms = 300;
    strcpy(tl.events[2].name, "Bump Rate");
    strcpy(tl.events[2].value1, "3");
    icx360_camera_init(&cam, 1.0f);
    icx360_camera_update(&cam, &tl, 300);
    assert(cam.bump_every_beats == 3);
}

static void test_dodge_attacks(void)
{
    ICX360_Note notes[1] = {{ .time_ms = 99999, .lane = 0 }};
    ICX360_Rhythm game;
    ICX360_Dodge d;
    assert(icx360_rhythm_init(&game, notes, 1));
    d.mug_can_hit = 1;
    icx360_dodge_reset(&d);
    assert(d.mug_can_hit == 0 && d.hud_enabled && d.can_pause);
    assert(d.resolve_in_ms == -1 && d.clear_in_ms == -1);

    /* Reject invalid event enums and non-finite/out-of-range beat lengths. */
    assert(!icx360_dodge_trigger(&d, &game, (ICX360_DodgeType)99, 0, 500.0f));
    assert(!icx360_dodge_trigger(&d, &game, ICX360_DODGE_SANS,
                                 (ICX360_DodgeSpecial)99, 500.0f));
    assert(!icx360_dodge_trigger(&d, &game, ICX360_DODGE_SANS, 0, NAN));
    assert(!icx360_dodge_trigger(&d, &game, ICX360_DODGE_SANS, 0, INFINITY));
    assert(!icx360_dodge_trigger(&d, &game, ICX360_DODGE_SANS, 0, 0.0f));
    assert(!d.active);

    /* Sans alarm: waits two beats (crochet 500 ms -> 1000 ms). */
    assert(icx360_dodge_trigger(&d, &game, ICX360_DODGE_SANS, 0, 500.0f));
    assert(d.active && d.can_press && !d.can_pause && d.resolve_in_ms == 1000);
    assert(!icx360_dodge_trigger(&d, &game, ICX360_DODGE_SANS, 0, 500.0f));
    icx360_dodge_press(&d, &game);
    assert(d.pressed && d.dodge_count == 1 && !d.can_press);
    icx360_dodge_update(&d, &game, 1000);
    assert(d.last_outcome == ICX360_DODGE_OUTCOME_DODGED && game.health_milli == 500);
    assert(d.active && d.can_pause);
    icx360_dodge_update(&d, &game, ICX360_DODGE_CLEAR_AFTER_MS);
    assert(!d.active);

    /* Not pressing costs 1.0 source health (500) -> exactly dead from 500. */
    assert(icx360_dodge_trigger(&d, &game, ICX360_DODGE_ORANGE, 0, 500.0f));
    icx360_dodge_update(&d, &game, 1000);
    assert(d.last_outcome == ICX360_DODGE_OUTCOME_HIT && game.game_over);

    /* Blue: standing still is safe, pressing is the penalty (-0.5 health). */
    assert(icx360_rhythm_init(&game, notes, 1));
    icx360_dodge_reset(&d);
    assert(icx360_dodge_trigger(&d, &game, ICX360_DODGE_BLUE, 0, 500.0f));
    icx360_dodge_update(&d, &game, 1000);
    assert(d.last_outcome == ICX360_DODGE_OUTCOME_AVOIDED && game.health_milli == 500);
    icx360_dodge_update(&d, &game, ICX360_DODGE_CLEAR_AFTER_MS);
    game.health_milli = 900;
    assert(icx360_dodge_trigger(&d, &game, ICX360_DODGE_BLUE, 0, 500.0f));
    icx360_dodge_press(&d, &game);
    assert(game.health_milli == 400 && d.last_outcome == ICX360_DODGE_OUTCOME_BLUE_PRESSED);
    icx360_dodge_update(&d, &game, 1000);
    assert(game.health_milli == 400); /* no second penalty at resolution */
    icx360_dodge_update(&d, &game, ICX360_DODGE_CLEAR_AFTER_MS);

    /* Cuphead default is a hadoken (-1.4 = 700), chaser always -0.1 and
       cannot be dodged, roundabout is -0.6. */
    game.health_milli = 1000;
    assert(icx360_dodge_trigger(&d, &game, ICX360_DODGE_CUPHEAD, 0, 500.0f));
    assert(d.special == ICX360_DODGE_SPECIAL_HADOKEN && d.resolve_in_ms == 700);
    icx360_dodge_update(&d, &game, 700);
    assert(game.health_milli == 300);
    icx360_dodge_update(&d, &game, ICX360_DODGE_CLEAR_AFTER_MS);
    game.health_milli = 1000;
    assert(icx360_dodge_trigger(&d, &game, ICX360_DODGE_CUPHEAD,
                                ICX360_DODGE_SPECIAL_CHASER, 500.0f));
    assert(d.resolve_in_ms == 2200);
    icx360_dodge_press(&d, &game);
    icx360_dodge_update(&d, &game, 2200);
    assert(game.health_milli == 950);
    icx360_dodge_update(&d, &game, ICX360_DODGE_CLEAR_AFTER_MS);
    game.health_milli = 1000;
    assert(icx360_dodge_trigger(&d, &game, ICX360_DODGE_CUPHEAD,
                                ICX360_DODGE_SPECIAL_ROUNDABOUT, 500.0f));
    assert(d.resolve_in_ms == 900);
    icx360_dodge_update(&d, &game, 900);
    assert(game.health_milli == 700 && !d.can_pause); /* roundabout keeps pause off */
    /* RB_BACK may interrupt a running event. */
    assert(icx360_dodge_trigger(&d, &game, ICX360_DODGE_CUPHEAD,
                                ICX360_DODGE_SPECIAL_RB_BACK, 500.0f));

    /* Lethal mode: any failed dodge is death; disabled mode never starts one. */
    assert(icx360_rhythm_init(&game, notes, 1));
    icx360_dodge_reset(&d);
    game.hazard_mode = ICX360_HAZARD_LETHAL;
    assert(icx360_dodge_trigger(&d, &game, ICX360_DODGE_SANS, 0, 500.0f));
    icx360_dodge_update(&d, &game, 1000);
    assert(game.game_over);
    assert(icx360_rhythm_init(&game, notes, 1));
    icx360_dodge_reset(&d);
    game.hazard_mode = ICX360_HAZARD_DISABLED;
    assert(!icx360_dodge_trigger(&d, &game, ICX360_DODGE_SANS, 0, 500.0f));
    /* Nightmare songs retain their selected encounter mechanics even when
       the global mechanic setting is disabled. */
    game.nightmare_song = 1;
    assert(icx360_dodge_trigger(&d, &game, ICX360_DODGE_SANS, 0, 500.0f));

    /* Knockout: with Mugman on stage a missed hadoken is lethal. */
    assert(icx360_rhythm_init(&game, notes, 1));
    icx360_dodge_reset(&d);
    d.mug_can_hit = 1;
    assert(icx360_dodge_trigger(&d, &game, ICX360_DODGE_CUPHEAD, 0, 500.0f));
    icx360_dodge_update(&d, &game, 700);
    assert(game.game_over);
}

static void test_dodge_input_when_hud_hidden(void)
{
    ICX360_Note notes[1] = {{ .time_ms = 99999, .lane = 0 }};
    ICX360_Rhythm rhythm;
    ICX360_Dodge dodge;
    assert(icx360_rhythm_init(&rhythm, notes, 1));
    icx360_dodge_reset(&dodge);
    assert(icx360_dodge_trigger(&dodge, &rhythm, ICX360_DODGE_SANS, 0, 500.0f));
    dodge.hud_enabled = 0; /* source script hides the prompt, not the mechanic */
    icx360_dodge_press(&dodge, &rhythm);
    assert(dodge.pressed && dodge.dodge_count == 1 && !dodge.can_press);
}

static void test_script_events_and_dispatch(void)
{
    ICX360_Timeline tl;
    ICX360_Note notes[1] = {{ .time_ms = 99999, .lane = 0 }};
    ICX360_Rhythm game;
    ICX360_Dodge d;
    size_t cursor = 0;
    unsigned dodges = 0, blues = 0;

    memset(&tl, 0, sizeof(tl));
    tl.initial_bpm = 120.0f; /* 125 ms per step */
    assert(icx360_timeline_time_at_step(&tl, 4) == 500);
    assert(icx360_script_apply(&tl, "bad-time") == 18);
    for (size_t i = 0; i < tl.event_count; ++i) {
        if (strcmp(tl.events[i].name, "Dodge") == 0) {
            ++dodges;
            if (strcmp(tl.events[i].value1, "blue") == 0) ++blues;
        }
    }
    assert(dodges == 18 && blues == 9);          /* strictly alternating */
    assert(icx360_script_apply(&tl, "no-such-song") == 0);
    /* Script insertion is atomic when the fixed event array lacks room. */
    memset(&tl, 0, sizeof(tl));
    tl.initial_bpm = 120.0f;
    tl.event_count = ICX360_TIMELINE_MAX_EVENTS - 17;
    assert(icx360_script_apply(&tl, "bad-time") == 0);
    assert(tl.event_count == ICX360_TIMELINE_MAX_EVENTS - 17);
    memset(&tl, 0, sizeof(tl));
    tl.initial_bpm = 120.0f;
    tl.event_count = ICX360_TIMELINE_MAX_EVENTS;
    assert(icx360_script_apply(&tl, "bad-time") == 0);
    assert(tl.event_count == ICX360_TIMELINE_MAX_EVENTS);

    /* Restore a real script timeline after the capacity-failure fixtures. */
    memset(&tl, 0, sizeof(tl));
    tl.initial_bpm = 120.0f;
    assert(icx360_script_apply(&tl, "bad-time") == 18);

    /* Equal-time scripted commands must retain their upstream source order. */
    memset(&tl, 0, sizeof(tl));
    tl.initial_bpm = 120.0f;
    assert(icx360_script_apply(&tl, "burning-in-hell") > 0);
    {
        size_t pair = SIZE_MAX;
        for (size_t i = 0; i + 1 < tl.event_count; ++i) {
            if (tl.events[i].time_ms == tl.events[i + 1].time_ms &&
                tl.events[i].time_ms == icx360_timeline_time_at_step(&tl, 1664)) {
                pair = i;
                break;
            }
        }
        assert(pair != SIZE_MAX);
        assert(strcmp(tl.events[pair].name, "Add Camera Zoom") == 0);
        assert(strcmp(tl.events[pair + 1].name, "Bump Rate") == 0);
    }
    memset(&tl, 0, sizeof(tl));
    tl.initial_bpm = 120.0f;
    assert(icx360_script_apply(&tl, "bad-time") == 18);

    /* The first scripted bad-time event is a blue dodge at step 32 (4000 ms). */
    assert(icx360_rhythm_init(&game, notes, 1));
    icx360_dodge_reset(&d);
    icx360_dodge_dispatch_events(&d, &game, &tl, &cursor, 3999);
    assert(!d.active);
    icx360_dodge_dispatch_events(&d, &game, &tl, &cursor, 4000);
    assert(d.active && d.type == ICX360_DODGE_BLUE);

    /* Per-song Cuphead scripts disable sustain healing at exact step times;
       spending a charged card restores healing through battle state. */
    memset(&tl, 0, sizeof(tl));
    tl.initial_bpm = 120.0f;
    tl.event_count = 3;
    tl.events[0].time_ms = 100;
    strcpy(tl.events[0].name, "Set Healing");
    strcpy(tl.events[0].value1, "0");
    tl.events[1].time_ms = 200;
    strcpy(tl.events[1].name, "Set Healing");
    strcpy(tl.events[1].value1, "1");
    tl.events[2].time_ms = 300;
    strcpy(tl.events[2].name, "Set Healing");
    strcpy(tl.events[2].value1, "0");
    {
        size_t script_cursor = 0;
        memset(&game, 0, sizeof(game));
        icx360_script_dispatch_rhythm(&game, &tl, &script_cursor, 99);
        assert(!game.hold_heal_disabled && script_cursor == 0);
        icx360_script_dispatch_rhythm(&game, &tl, &script_cursor, 100);
        assert(game.hold_heal_disabled && script_cursor == 1);
        icx360_script_dispatch_rhythm(&game, &tl, &script_cursor, 250);
        assert(!game.hold_heal_disabled && script_cursor == 2);
        icx360_script_dispatch_rhythm(&game, &tl, &script_cursor, 300);
        assert(game.hold_heal_disabled && script_cursor == 3);
    }
    memset(&tl, 0, sizeof(tl));
    tl.initial_bpm = 120.0f;
    assert(icx360_script_apply(&tl, "devils-gambit") >= 21);
    {
        unsigned healing_events = 0;
        for (size_t i = 0; i < tl.event_count; ++i)
            if (strcmp(tl.events[i].name, "Set Healing") == 0)
                ++healing_events;
        assert(healing_events == 5);
    }
    /* Tempo changes feed through the step conversion: 16 steps at 120 BPM
       are 2000 ms, then the tempo halves so a step takes 250 ms. */
    memset(&tl, 0, sizeof(tl));
    tl.initial_bpm = 120.0f;
    tl.bpm_count = 1;
    tl.bpm[0] = (ICX360_BpmPoint){ 2000, 60.0f };
    assert(icx360_timeline_time_at_step(&tl, 16) == 2000);
    assert(icx360_timeline_time_at_step(&tl, 20) == 3000);
}

static void test_hall_karma(void)
{
    ICX360_Note notes[1] = {{ .time_ms = 99999, .lane = 0 }};
    ICX360_Rhythm game;
    const uint8_t none[4] = {0,0,0,0};
    assert(icx360_rhythm_init(&game, notes, 1));
    game.kr_enabled = 1;
    icx360_rhythm_update(&game, 10, none);
    assert(game.kr_micro == 500000);             /* kr tracks full health */
    icx360_rhythm_apply_damage(&game, 400, 0);   /* health 100, kr stays 500 */
    icx360_rhythm_update(&game, 1000, none);
    assert(game.kr_micro < 500000 && game.kr_micro > 400000); /* drains ~91/s */
    /* Dropping to zero spends karma instead of dying. */
    icx360_rhythm_apply_damage(&game, 100, 0);
    assert(!game.game_over && game.health_milli == 10);
    /* Lethal scripted damage ignores karma. */
    game.hazard_mode = ICX360_HAZARD_LETHAL;
    icx360_rhythm_apply_damage(&game, 1, 1);
    assert(game.game_over);
    /* Outside the hall, zero health is immediate death. */
    assert(icx360_rhythm_init(&game, notes, 1));
    icx360_rhythm_apply_damage(&game, 500, 0);
    assert(game.game_over);
}

static void test_save_profile(void)
{
    ICX360_Save save, loaded;
    uint8_t blob[ICX360_SAVE_BLOB_MAX];
    char key[ICX360_SAVE_KEY_MAX];
    size_t n;
    const char *path = "/tmp/icx360-test-save.bin";

    icx360_save_defaults(&save);
    assert(save.freeplay_locked[0] && save.secret_chars_locked[7]);
    assert(icx360_save_format_key(key, sizeof(key), "bad-time", ICX360_DIFFICULTY_HARD));
    assert(strcmp(key, "bad-time-hard") == 0);
    assert(icx360_save_format_key(key, sizeof(key), "bad-time", ICX360_DIFFICULTY_NORMAL));
    assert(strcmp(key, "bad-time") == 0);
    assert(!icx360_save_format_key(key, sizeof(key), "bad-time", (ICX360_Difficulty)99));
    assert(!icx360_save_format_key(key, sizeof(key), "../bad-time", ICX360_DIFFICULTY_NORMAL));
    assert(!icx360_save_format_key(key, sizeof(key), "Bad-Time", ICX360_DIFFICULTY_NORMAL));

    {
        char id[32];
        ICX360_Difficulty diff;
        assert(icx360_save_parse_chart_path("data/knockout/knockout-hard.json", id, sizeof(id), &diff));
        assert(strcmp(id, "knockout") == 0 && diff == ICX360_DIFFICULTY_HARD);
        assert(icx360_save_parse_chart_path("data/last-reel/last-reel.json", id, sizeof(id), &diff));
        assert(strcmp(id, "last-reel") == 0 && diff == ICX360_DIFFICULTY_NORMAL);
        assert(icx360_save_parse_chart_path("a/bonedoggle/bonedoggle-easy.json", id, sizeof(id), &diff));
        assert(strcmp(id, "bonedoggle") == 0 && diff == ICX360_DIFFICULTY_EASY);
        assert(!icx360_save_parse_chart_path("noslash.json", id, sizeof(id), &diff));
    }

    /* Best score and best combo are tracked independently; botplay is ignored. */
    assert(icx360_save_record_song(&save, "knockout", ICX360_DIFFICULTY_HARD, 5000, 2, 0));
    assert(!icx360_save_record_song(&save, "knockout", ICX360_DIFFICULTY_HARD, 4000, 1, 0));
    assert(icx360_save_record_song(&save, "knockout", ICX360_DIFFICULTY_HARD, 4500, 4, 0));
    assert(icx360_save_get_score(&save, "knockout", ICX360_DIFFICULTY_HARD) == 5000);
    assert(icx360_save_get_combo_rank(&save, "knockout", ICX360_DIFFICULTY_HARD) == 4);
    assert(!icx360_save_record_song(&save, "knockout", ICX360_DIFFICULTY_EASY, 9999, 4, 1));
    assert(!icx360_save_record_song(&save, "knockout", ICX360_DIFFICULTY_EASY, -1, 4, 0));
    assert(!icx360_save_record_song(&save, "knockout", (ICX360_Difficulty)99, 9999, 4, 0));
    assert(!icx360_save_record_song(&save, "../knockout", ICX360_DIFFICULTY_NORMAL, 9999, 4, 0));
    assert(icx360_save_get_score(&save, "knockout", ICX360_DIFFICULTY_EASY) == 0);

    /* Unlock rules from PlayState.endSong()/checkHiddenChars(). */
    icx360_save_on_song_complete(&save, "last-reel", ICX360_DIFFICULTY_HARD);
    assert(save.freeplay_locked[0] && !save.weeks_beat[2]); /* hard last-reel: no week */
    icx360_save_on_song_complete(&save, "last-reel", ICX360_DIFFICULTY_NORMAL);
    assert(save.weeks_beat[2] && !save.freeplay_locked[0] && !save.freeplay_locked[1]);
    icx360_save_on_song_complete(&save, "knockout", ICX360_DIFFICULTY_HARD);
    assert(save.weeks_beat[0] && save.weeks_beat_hard[0] && !save.weeks_beat_hard[2]);
    icx360_save_on_song_start(&save, "ritual", "devilFull");
    icx360_save_on_song_start(&save, "bad-to-the-bone", "bendyDA");
    icx360_save_on_song_start(&save, "bonedoggle", "sammy");
    assert(!save.secret_chars_locked[0] && !save.secret_chars_locked[1] &&
           !save.secret_chars_locked[2] && !save.secret_chars_locked[3] &&
           !save.secret_chars_locked[4] && save.secret_chars_locked[5]);
    assert(!save.freeplay_locked[2]); /* secrets 0..4 found */
    save.hazard_mode = ICX360_HAZARD_LETHAL;

    /* Reject impossible lock flags and duplicate profile keys instead of
       persisting state that could unlock content or corrupt score lookup. */
    {
        ICX360_Save invalid = save;
        invalid.freeplay_locked[0] = 2;
        assert(icx360_save_serialize(&invalid, blob, sizeof(blob)) == 0);
        invalid = save;
        invalid.entry_count = 2;
        invalid.entries[1] = invalid.entries[0];
        assert(icx360_save_serialize(&invalid, blob, sizeof(blob)) == 0);
        invalid = save;
        invalid.secret_chars_locked[0] = 2;
        assert(icx360_save_serialize(&invalid, blob, sizeof(blob)) == 0);
        invalid = save;
        invalid.entries[0].score = -1;
        assert(icx360_save_serialize(&invalid, blob, sizeof(blob)) == 0);
    }

    /* Round trip, tamper detection and atomic file replacement. */
    n = icx360_save_serialize(&save, blob, sizeof(blob));
    assert(n > 0 && icx360_save_deserialize(&loaded, blob, n));
    assert(loaded.entry_count == 1 && loaded.hazard_mode == ICX360_HAZARD_LETHAL);
    assert(icx360_save_get_score(&loaded, "knockout", ICX360_DIFFICULTY_HARD) == 5000);
    assert(loaded.weeks_beat[0] && !loaded.freeplay_locked[2]);
    blob[n - 10] ^= 0x01;
    assert(!icx360_save_deserialize(&loaded, blob, n));
    assert(loaded.freeplay_locked[0] && loaded.entry_count == 0); /* defaults */
    blob[n - 10] ^= 0x01;
    assert(!icx360_save_deserialize(&loaded, blob, n - 1));
    assert(icx360_save_write_file(&save, path));
    save.hazard_mode = ICX360_HAZARD_DISABLED;
    assert(icx360_save_write_file(&save, path)); /* replacement keeps a valid profile */
    assert(icx360_save_read_file(&loaded, path) && loaded.entry_count == 1 &&
           loaded.hazard_mode == ICX360_HAZARD_DISABLED);
    /* Simulate power loss after the old profile was moved to its backup. */
    assert(rename(path, "/tmp/icx360-test-save.bin.bak") == 0);
    assert(icx360_save_read_file(&loaded, path) &&
           loaded.hazard_mode == ICX360_HAZARD_DISABLED);
    /* A truncated/corrupt primary must also fall back to the backup. */
    {
        static const uint8_t broken_profile[] = { 0x49, 0x43, 0x58, 0x53 };
        FILE *broken = fopen(path, "wb");
        assert(broken != NULL);
        assert(fwrite(broken_profile, 1, sizeof(broken_profile), broken) ==
               sizeof(broken_profile));
        assert(fclose(broken) == 0);
        assert(icx360_save_read_file(&loaded, path) &&
               loaded.hazard_mode == ICX360_HAZARD_DISABLED);
    }
    remove(path);
    remove("/tmp/icx360-test-save.bin.tmp");
    remove("/tmp/icx360-test-save.bin.bak");
    assert(!icx360_save_read_file(&loaded, path));
    assert(loaded.freeplay_locked[1]); /* missing file -> defaults */
}

static void test_combo_rank(void)
{
    ICX360_Rhythm m;
    memset(&m, 0, sizeof(m));
    m.score = 10000;
    assert(icx360_rhythm_final_score(&m) == 10000);
    m.hazard_mode = ICX360_HAZARD_LETHAL;
    assert(icx360_rhythm_final_score(&m) == 12500);
    m.hazard_mode = ICX360_HAZARD_DISABLED;
    assert(icx360_rhythm_final_score(&m) == 7500);

    ICX360_Rhythm g;
    memset(&g, 0, sizeof(g));
    assert(icx360_rhythm_combo_rank(&g) == 4);          /* MFC */
    g.goods = 1; assert(icx360_rhythm_combo_rank(&g) == 3); /* GFC */
    g.bads = 1; assert(icx360_rhythm_combo_rank(&g) == 2);  /* FC */
    g.misses = 9; assert(icx360_rhythm_combo_rank(&g) == 1); /* SDCB */
    g.misses = 10; assert(icx360_rhythm_combo_rank(&g) == 0); /* Clear */
}

static void test_battle_state(void)
{
    ICX360_Rhythm rhythm;
    ICX360_Battle b;
    memset(&rhythm, 0, sizeof(rhythm));
    icx360_battle_reset(&b);

    /* Ink overlay follows the source opacity table and fades after 2 s. */
    rhythm.ink_progress = 1;
    icx360_battle_update(&b, &rhythm, 0);
    assert(b.ink_overlay > 0.29f && b.ink_overlay < 0.31f);
    rhythm.ink_progress = 5;
    icx360_battle_update(&b, &rhythm, 0);
    assert(b.ink_overlay == 1.0f);
    rhythm.ink_timer_ms = 2600; /* halfway through the 1.2 s fade */
    icx360_battle_update(&b, &rhythm, 0);
    assert(b.ink_overlay > 0.49f && b.ink_overlay < 0.51f);
    rhythm.hazard_mode = ICX360_HAZARD_LETHAL;
    rhythm.ink_timer_ms = 0; rhythm.ink_progress = 1;
    icx360_battle_update(&b, &rhythm, 0);
    assert(b.ink_overlay == 1.0f);
    rhythm.hazard_mode = ICX360_HAZARD_PENALTY;

    assert(icx360_battle_vocals_gain(&rhythm) == 1.0f);
    rhythm.vocals_muted = 1;
    assert(icx360_battle_vocals_gain(&rhythm) == 0.0f);

    /* Cuphead songs gain 1.75 meter per sick; 115 sicks fill 200. */
    icx360_battle_reset(&b);
    memset(&rhythm, 0, sizeof(rhythm));
    rhythm.card_gain_enabled = 1;
    rhythm.sicks = 114;
    icx360_battle_update(&b, &rhythm, 0);
    assert(b.cards == 0 && b.card_meter_milli == 199500u);
    rhythm.sicks = 115;
    icx360_battle_update(&b, &rhythm, 0);
    assert(b.cards == ICX360_CARD_MAX && b.card_meter_milli == 200000u);
    assert(rhythm.card_ready);
    assert(icx360_battle_spend_card(&b, &rhythm));
    assert(b.cards == 0 && b.card_meter_milli == 0 && !rhythm.card_ready);
    assert(b.attack_serial == 1 && rhythm.hold_heal_disabled == 0);

    /* Other songs do not receive this sick-based meter gain. */
    icx360_battle_reset(&b);
    memset(&rhythm, 0, sizeof(rhythm));
    rhythm.sicks = 200;
    icx360_battle_update(&b, &rhythm, 0);
    assert(b.cards == 0 && b.card_meter_milli == 0);

    /* A parry hit fills the single attack slot once; it can be spent. */
    for (unsigned i = 0; i < 3; ++i) {
        rhythm.mechanic_event_serial = 1 + i;
        rhythm.last_mechanic_event = ICX360_MECHANIC_PARRY;
        rhythm.last_mechanic_was_hit = 1;
        icx360_battle_update(&b, &rhythm, 0);
    }
    assert(b.cards == ICX360_CARD_MAX && b.parry_total == 3);
    rhythm.card_ready = 1;
    rhythm.hold_heal_disabled = 1;
    assert(icx360_battle_spend_card(&b, &rhythm) && b.cards == 0 &&
           rhythm.card_ready == 0);
    assert(b.attack_serial == 1 && rhythm.hold_heal_disabled == 0);
    assert(!icx360_battle_spend_card(&b, &rhythm));

    /* Missing a flash note starts the flash; hitting one does not. */
    rhythm.mechanic_event_serial = 20;
    rhythm.last_mechanic_event = ICX360_MECHANIC_FLASH;
    rhythm.last_mechanic_was_hit = 1;
    icx360_battle_update(&b, &rhythm, 0);
    assert(b.flash_ms == 0);
    rhythm.mechanic_event_serial = 21;
    rhythm.last_mechanic_was_hit = 0;
    icx360_battle_update(&b, &rhythm, 0);
    assert(b.flash_ms == ICX360_FLASH_MS);

    /* Devil fire contact burns; hazards flash; a rhythm reset resyncs. */
    rhythm.mechanic_event_serial = 22;
    rhythm.last_mechanic_event = ICX360_MECHANIC_DEVIL_FIRE;
    rhythm.last_mechanic_was_hit = 1;
    icx360_battle_update(&b, &rhythm, 0);
    assert(b.burn_ms == ICX360_BURN_MS);
    rhythm.mechanic_event_serial = 1;
    rhythm.last_mechanic_event = ICX360_MECHANIC_HAZARD;
    icx360_battle_update(&b, &rhythm, 0);
    assert(b.hazard_flash_ms == ICX360_HAZARD_FLASH_MS);
}

static void test_character_transform_validation(void)
{
    assert(icx360_character_transform_valid(0.0f, 0.0f, 1.0f));
    assert(icx360_character_transform_valid(-320.5f, 240.25f, 0.5f));
    assert(!icx360_character_transform_valid(0.0f, 0.0f, 0.0f));
    assert(!icx360_character_transform_valid(0.0f, 0.0f, -1.0f));
    assert(!icx360_character_transform_valid(INFINITY, 0.0f, 1.0f));
    assert(!icx360_character_transform_valid(0.0f, NAN, 1.0f));
    assert(!icx360_character_transform_valid(0.0f, 0.0f, INFINITY));
}

int main(void)
{
    test_sprite_input_validation();
    test_character_transform_validation();
    test_hud();
    test_catalog();
    test_input_edges();
    test_menu_and_analog();
    test_asset_paths();
    test_atlas_and_animation();
    test_rhythm_init_is_transactional();
    test_rhythm_judgement();
    test_judgement_popup_lifetime();
    test_sustain_notes();
    test_original_chart_import();
    test_sustain_heal_ticks();
    test_timeline_rejects_invalid_tempo_metadata();
    test_timeline_rejects_malformed_event_metadata();
    test_timeline_rejects_oversized_event_text();
    test_timeline_capacity_is_not_silently_truncated();
    test_timeline_bpm_events_and_speed();
    test_camera_beats_and_events();
    test_bonedoggle_chart_encoding();
    test_all_indie_cross_source_note_ids();
    test_nonplayer_notes_do_not_score();
    test_hurt_note_penalty();
    test_special_note_animation_events();
    test_indie_cross_mechanic_events();
    test_hazard_rules();
    test_judgement_windows_and_ink();
    test_ink_death_and_parry_card();
    test_dodge_attacks();
    test_dodge_input_when_hud_hidden();
    test_script_events_and_dispatch();
    test_hall_karma();
    test_save_profile();
    test_combo_rank();
    test_battle_state();
    test_health_game_over();
    test_audio_mixer();
    test_pcm_ring_buffer();
    test_streaming_audio_voice();
    test_ogg_stream_api();
    test_session_flow();
    puts("ICX360 host tests: PASS");
    return 0;
}
