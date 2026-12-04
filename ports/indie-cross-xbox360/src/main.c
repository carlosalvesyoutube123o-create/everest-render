#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "icx360_camera.h"
#include "icx360_assets.h"
#include "icx360_audio.h"
#include "icx360_character.h"
#include "icx360_catalog.h"
#include "icx360_audio_xsdk.h"
#include "icx360_input.h"
#include "icx360_hud.h"
#include "icx360_save.h"
#include "icx360_session.h"
#include "icx360_script.h"
#include "icx360_texture.h"
#include "icx360_sprite.h"
#include "xsdk/gpu.h"
#include "xsdk/kernel.h"
#include "xsdk/log.h"
#include "xsdk/present.h"

#ifndef ICX360_CHARACTER_LIBRARY
#define ICX360_CHARACTER_LIBRARY "preload"
#endif
#ifndef ICX360_CHARACTER_XML
#define ICX360_CHARACTER_XML ""
#endif
#ifndef ICX360_CHARACTER_TEXTURE
#define ICX360_CHARACTER_TEXTURE ""
#endif
#ifndef ICX360_CHARACTER_ANIMATION
#define ICX360_CHARACTER_ANIMATION "BF idle dance instance "
#endif
#ifndef ICX360_PLAYER_BFWINTER_XML
#define ICX360_PLAYER_BFWINTER_XML "images/characters/BoyFriend_Assets_CHRISTMAS_VARIANT.xml"
#endif
#ifndef ICX360_PLAYER_BFWINTER_TEXTURE
#define ICX360_PLAYER_BFWINTER_TEXTURE "images/characters/BoyFriend_Assets_CHRISTMAS_VARIANT.icxrgba"
#endif
#ifndef ICX360_PLAYER_BFSANS_XML
#define ICX360_PLAYER_BFSANS_XML "images/characters/BoyFriend_SansWT.xml"
#endif
#ifndef ICX360_PLAYER_BFSANS_TEXTURE
#define ICX360_PLAYER_BFSANS_TEXTURE "images/characters/BoyFriend_SansWT.icxrgba"
#endif
#ifndef ICX360_PLAYER_BFNIGHTMARE_XML
#define ICX360_PLAYER_BFNIGHTMARE_XML "images/characters/BoyFriend_NM.xml"
#endif
#ifndef ICX360_PLAYER_BFNIGHTMARE_TEXTURE
#define ICX360_PLAYER_BFNIGHTMARE_TEXTURE "images/characters/BoyFriend_NM.icxrgba"
#endif
#ifndef ICX360_OPPONENT_XML
#define ICX360_OPPONENT_XML ""
#endif
#ifndef ICX360_OPPONENT_TEXTURE
#define ICX360_OPPONENT_TEXTURE ""
#endif
#ifndef ICX360_OPPONENT_ANIMATION
#define ICX360_OPPONENT_ANIMATION "idle"
#endif
#ifndef ICX360_PLAYER3_XML
#define ICX360_PLAYER3_XML ""
#endif
#ifndef ICX360_PLAYER3_TEXTURE
#define ICX360_PLAYER3_TEXTURE ""
#endif
#ifndef ICX360_PLAYER3_ANIMATION
#define ICX360_PLAYER3_ANIMATION "idle"
#endif
#ifndef ICX360_CHARACTER_LEFT_ANIMATION
#define ICX360_CHARACTER_LEFT_ANIMATION "BF NOTE LEFT instance "
#endif
#ifndef ICX360_CHARACTER_DOWN_ANIMATION
#define ICX360_CHARACTER_DOWN_ANIMATION "BF NOTE DOWN instance "
#endif
#ifndef ICX360_CHARACTER_UP_ANIMATION
#define ICX360_CHARACTER_UP_ANIMATION "BF NOTE UP instance "
#endif
#ifndef ICX360_CHARACTER_RIGHT_ANIMATION
#define ICX360_CHARACTER_RIGHT_ANIMATION "BF NOTE RIGHT instance "
#endif
#ifndef ICX360_CHARACTER_ALT_LEFT_ANIMATION
#define ICX360_CHARACTER_ALT_LEFT_ANIMATION "singLEFT-alt"
#endif
#ifndef ICX360_CHARACTER_ALT_DOWN_ANIMATION
#define ICX360_CHARACTER_ALT_DOWN_ANIMATION "singDOWN-alt"
#endif
#ifndef ICX360_CHARACTER_ALT_UP_ANIMATION
#define ICX360_CHARACTER_ALT_UP_ANIMATION "singUP-alt"
#endif
#ifndef ICX360_CHARACTER_ALT_RIGHT_ANIMATION
#define ICX360_CHARACTER_ALT_RIGHT_ANIMATION "singRIGHT-alt"
#endif
#ifndef ICX360_OPPONENT_LEFT_ANIMATION
#define ICX360_OPPONENT_LEFT_ANIMATION "singLEFT"
#endif
#ifndef ICX360_OPPONENT_DOWN_ANIMATION
#define ICX360_OPPONENT_DOWN_ANIMATION "singDOWN"
#endif
#ifndef ICX360_OPPONENT_UP_ANIMATION
#define ICX360_OPPONENT_UP_ANIMATION "singUP"
#endif
#ifndef ICX360_OPPONENT_RIGHT_ANIMATION
#define ICX360_OPPONENT_RIGHT_ANIMATION "singRIGHT"
#endif
#ifndef ICX360_PLAYER3_LEFT_ANIMATION
#define ICX360_PLAYER3_LEFT_ANIMATION "singLEFT"
#endif
#ifndef ICX360_PLAYER3_DOWN_ANIMATION
#define ICX360_PLAYER3_DOWN_ANIMATION "singDOWN"
#endif
#ifndef ICX360_PLAYER3_UP_ANIMATION
#define ICX360_PLAYER3_UP_ANIMATION "singUP"
#endif
#ifndef ICX360_PLAYER3_RIGHT_ANIMATION
#define ICX360_PLAYER3_RIGHT_ANIMATION "singRIGHT"
#endif
#ifndef ICX360_CHART_LIBRARY
#define ICX360_CHART_LIBRARY ""
#endif
#ifndef ICX360_CHART_PATH
#define ICX360_CHART_PATH ""
#endif
#ifndef ICX360_AUDIO_LIBRARY
#define ICX360_AUDIO_LIBRARY ""
#endif
#ifndef ICX360_INST_PATH
#define ICX360_INST_PATH ""
#endif
#ifndef ICX360_VOICES_PATH
#define ICX360_VOICES_PATH ""
#endif
#ifndef ICX360_CATALOG_LIBRARY
#define ICX360_CATALOG_LIBRARY "preload"
#endif
#ifndef ICX360_CATALOG_PATH
#define ICX360_CATALOG_PATH ""
#endif

typedef struct {
    const char *chart_id;
    const char *xml;
    const char *texture;
    const char *idle;
    const char *lanes[4];
} ICX360_CharacterProfile;

static const ICX360_CharacterProfile opponent_profiles[] = {
    {
        "papyrus",
        "images/characters/Papyrus.xml",
        "images/characters/Papyrus.icxrgba",
        "Idle instance ",
        { NULL, NULL, NULL, NULL }
    },
    {
        "sans",
        "images/characters/Sans.xml",
        "images/characters/Sans.icxrgba",
        "Sans FNF instance ",
        { "Left instance ", "Down instance ", "Up instance ", "Right instance " }
    },
    {
        "cuphead",
        "images/characters/Cuphead_Remastered.xml",
        "images/characters/Cuphead_Remastered.icxrgba",
        "Cuphead_standing instance ",
        { "Left instance ", "Down instance ", "Up instance ", "Right instance " }
    },
    {
        "cupheadNightmare",
        "images/characters/Nightmare_Cuphead.xml",
        "images/characters/Nightmare_Cuphead.icxrgba",
        "Idle instance ",
        { "Left instance ", "Down  instance ", "Up instance ", "Right instance " }
    },
    {
        "sammy",
        "images/characters/SammyRemastered.xml",
        "images/characters/SammyRemastered.icxrgba",
        "Sammy Idle instance ",
        { "Left instance ", "down instance ", "Up instance ", "Right instance " }
    },
    {
        "bendyNightmare",
        "images/characters/Bendy_remastered.xml",
        "images/characters/Bendy_remastered.icxrgba",
        "Bendy Idle instance ",
        { "Left instance ", "bendydown instance ", "Up instance ", "B-Right instance " }
    },
    {
        "bendo",
        "images/characters/Bendy_remastered.xml",
        "images/characters/Bendy_remastered.icxrgba",
        "Bendy Idle instance ",
        { "Left instance ", "bendydown instance ", "Up instance ", "B-Right instance " }
    }
};

enum {
    DISPLAY_BUFFERS = 2,
    SWAP_INTERVAL = 1,
    FRAME_WAIT_MS = 5000,
    AUDIO_WAIT_MS = 20,
    CLEAR_ARGB = 0xFF080B12,
    LANE_WIDTH = 76,
    LANE_GAP = 18,
    RECEPTOR_SIZE = 30
};

static ICX360_AudioMixer audio_mixer;
static ICX360_Song song;
static ICX360_Camera camera;
/* Profile path is an XSDK-drive assumption and has not been verified on
   hardware; a failed load or save never blocks play. */
#define ICX360_PROFILE_PATH "game:\\icx360_profile.sav"
static ICX360_Save profile;
static bool profile_loaded;
static bool results_recorded;
static char current_song_id[32];
static ICX360_Difficulty current_difficulty = ICX360_DIFFICULTY_NORMAL;
static ICX360_Session session;
static ICX360_Input input;
static ICX360_SpriteRenderer sprite_renderer;
static ICX360_Character player_character;
static ICX360_Character opponent_character;
static ICX360_Character player3_character;
static bool opponent_ready;
static bool player3_ready;
static const char *current_opponent_xml;
static const char *current_player3_xml;
static const char *opponent_idle_animation;
static const char *player3_idle_animation;
static const char *opponent_lane_animations[4];
static const char *player3_lane_animations[4];
static ICX360_Catalog song_catalog;
static bool character_ready;
static const char *current_player_xml;
static const char *player_idle_animation;
static uint64_t last_character_time_ms;
static uint32_t last_character_hit_serial;
static uint32_t last_character_miss_serial;
static uint32_t last_battle_attack_serial;
static XsdkTexture white_texture;
static bool renderer_ready;
static bool texture_ready;

typedef struct {
    XsdkTexture texture;
    uint32_t width, height;
    float x, y, scale;
    uint8_t centered;
} ICX360_StageLayer;

static ICX360_StageLayer stage_layers[3];
static size_t stage_layer_count;

static void stage_unload(void)
{
    for (size_t i = 0; i < stage_layer_count; ++i)
        icx360_texture_unload(&stage_layers[i].texture);
    memset(stage_layers, 0, sizeof(stage_layers));
    stage_layer_count = 0;
}

static int stage_read_dimensions(
    const char *library, const char *path, uint32_t *width, uint32_t *height)
{
    uint8_t header[12];
    FILE *file = icx360_asset_open(library, path, "rb");
    if (file == NULL) return 0;
    if (fread(header, 1, sizeof(header), file) != sizeof(header) ||
        memcmp(header, "ICXR", 4) != 0) {
        fclose(file);
        return 0;
    }
    fclose(file);
    *width = (uint32_t)header[4] | ((uint32_t)header[5] << 8) |
        ((uint32_t)header[6] << 16) | ((uint32_t)header[7] << 24);
    *height = (uint32_t)header[8] | ((uint32_t)header[9] << 8) |
        ((uint32_t)header[10] << 16) | ((uint32_t)header[11] << 24);
    return *width > 0 && *height > 0 && *width <= 4096 && *height <= 4096;
}

static void stage_add_layer_at(
    const char *library, const char *path, float x, float y,
    float scale, int centered)
{
    ICX360_StageLayer *layer;
    uint32_t width, height;
    if (stage_layer_count >= sizeof(stage_layers) / sizeof(stage_layers[0]) ||
        !renderer_ready || path == NULL || path[0] == '\0' || scale <= 0.0f ||
        !stage_read_dimensions(library, path, &width, &height))
        return;
    layer = &stage_layers[stage_layer_count];
    if (!icx360_texture_load(&layer->texture, library, path))
        return;
    layer->width = width;
    layer->height = height;
    layer->x = x;
    layer->y = y;
    layer->scale = scale;
    layer->centered = centered != 0;
    ++stage_layer_count;
}

static void stage_add_layer(
    const char *library, const char *path, float x, float y, float scale)
{
    stage_add_layer_at(library, path, x, y, scale, 1);
}

/* First-pass static stage layers using the exact source library/path IDs.
   Song-specific animated actors and parallax tweens remain separate work. */
static void configure_stage_for_song(void)
{
    const char *stage;
    float base_zoom = 0.9f;
    stage_unload();
    if (!song.loaded) return;
    stage = song.chart_info.stage;
    if (strcmp(stage, "field") == 0) {
        base_zoom = 0.61f;
        if (strcmp(current_song_id, "knockout") == 0) {
            stage_add_layer("cup", "images/angry/CH-RN-00.icxrgba", 0, 0, 2.8f);
            stage_add_layer("cup", "images/angry/CH-RN-01.icxrgba", -75, 0, 2.8f);
            stage_add_layer("cup", "images/angry/CH-RN-02.icxrgba", -100, -200, 3.6f);
        } else {
            stage_add_layer("cup", "images/BG-00.icxrgba", 0, 0, 2.8f);
            stage_add_layer("cup", "images/BG-01.icxrgba", -75, 0, 2.8f);
            stage_add_layer("cup", "images/Foreground.icxrgba", -100, -200, 3.6f);
        }
    } else if (strcmp(stage, "hall") == 0) {
        base_zoom = 0.9f;
        stage_add_layer("sans",
            strcmp(current_song_id, "burning-in-hell") == 0
                ? "images/halldark.icxrgba" : "images/hall.icxrgba",
            -300, 0, 1.5f);
    } else if (strcmp(stage, "factory") == 0) {
        base_zoom = strcmp(current_song_id, "nightmare-run") == 0 ? 0.45f :
            strcmp(current_song_id, "despair") == 0 ? 0.65f :
            strcmp(current_song_id, "ritual") == 0 ? 0.375f :
            strcmp(current_song_id, "imminent-demise") == 0 ? 0.55f :
            strcmp(current_song_id, "freaky-machine") == 0 ? 0.85f : 0.65f;
        if (strcmp(current_song_id, "ritual") == 0)
            stage_add_layer("bendy", "images/SammyS.icxrgba", 0, 0, 1.0f);
        else if (strcmp(current_song_id, "imminent-demise") == 0) {
            stage_add_layer("bendy", "images/first/BG01.icxrgba", -300, 0, 1.0f);
            stage_add_layer("bendy", "images/first/Boi.icxrgba", -875, 50, 1.0f);
        } else if (strcmp(current_song_id, "despair") == 0) {
            stage_add_layer("bendy", "images/inky depths.icxrgba", -220, 200, 2.0f);
            stage_add_layer("bendy", "images/nightmareBendy_foreground.icxrgba", 0, 450, 2.8f);
        } else if (strcmp(current_song_id, "freaky-machine") == 0)
            stage_add_layer_at("shared", "images/bonusSongs/dabg.icxrgba", -500, 50, 1.6f, 0);
    } else if (strcmp(stage, "devilHall") == 0) {
        base_zoom = strcmp(current_song_id, "devils-gambit") == 0 ? 0.65f : 0.45f;
        if (strcmp(current_song_id, "devils-gambit") == 0)
            stage_add_layer("cup", "images/nightmarecupbg.icxrgba", 0, 0, 2.0f);
        else
            stage_add_layer("shared", "images/bonusSongs/devil.icxrgba", 0, 0, 2.0f);
    } else if (strcmp(stage, "papyrus") == 0) {
        base_zoom = 0.85f;
        stage_add_layer("shared", "images/bonusSongs/Papyrus_BG.icxrgba", 0, 0, 1.2f);
    } else if (strcmp(stage, "theVoid") == 0) {
        base_zoom = 0.575f;
    } else {
        base_zoom = 0.9f;
        stage_add_layer_at("shared", "images/stageback.icxrgba", -600, -200, 1.0f, 0);
        stage_add_layer_at("shared", "images/stagefront.icxrgba", -650, 600, 1.1f, 0);
        stage_add_layer_at("shared", "images/stagecurtains.icxrgba", -500, -300, 0.9f, 0);
    }
    icx360_camera_init(&camera, base_zoom);
}

static void draw_stage_background(uint32_t width, uint32_t height)
{
    const float sx = (float)width / 1280.0f;
    const float sy = (float)height / 720.0f;
    if (!renderer_ready || width == 0 || height == 0) return;
    for (size_t i = 0; i < stage_layer_count; ++i) {
        const ICX360_StageLayer *layer = &stage_layers[i];
        const float zoom = camera.zoom > 0.1f ? camera.zoom : 1.0f;
        const float w = (float)layer->width * layer->scale * sx * zoom;
        const float h = (float)layer->height * layer->scale * sy * zoom;
        const float center_x = layer->centered
            ? (1280.0f - (float)layer->width * layer->scale) * 0.5f : 0.0f;
        const float center_y = layer->centered
            ? (720.0f - (float)layer->height * layer->scale) * 0.5f : 0.0f;
        const float source_x = (layer->x + center_x) * sx;
        const float source_y = (layer->y + center_y) * sy;
        const float x = (float)width * 0.5f +
            (source_x - (float)width * 0.5f) * zoom;
        const float y = (float)height * 0.5f +
            (source_y - (float)height * 0.5f) * zoom;
        icx360_sprite_renderer_draw(&sprite_renderer, &layer->texture,
            x, y, w, h, 1.0f, 1.0f, 1.0f, 1.0f);
    }
}

static bool configured_song(void)
{
    return ICX360_CHART_PATH[0] != '\0' &&
           ICX360_INST_PATH[0] != '\0';
}

static int graphics_open(uint32_t width, uint32_t height)
{
    static const uint8_t white_pixel[4] = {255, 255, 255, 255};
    if (!icx360_sprite_renderer_init(&sprite_renderer, width, height))
        return 0;
    renderer_ready = true;
    if (!NT_SUCCESS(xsdk_texture_create(
            &white_texture, XSDK_FORMAT_R8G8B8A8, 1, 1, 1, true))) {
        return 0;
    }
    texture_ready = true;
    xsdk_texture_upload(&white_texture, 0, white_pixel, 4);
    return 1;
}

static void draw_rect(float x, float y, float width, float height,
                      float r, float g, float b, float a)
{
    if (renderer_ready && texture_ready)
        icx360_sprite_renderer_draw(
            &sprite_renderer, &white_texture,
            x, y, width, height, r, g, b, a
        );
}

static void draw_hud_pixel(void *context, float x, float y, float w, float h,
                            float r, float g, float b, float a)
{
    (void)context;
    draw_rect(x, y, w, h, r, g, b, a);
}

static void configure_player_character_for_song(void)
{
    const char *xml = ICX360_CHARACTER_XML;
    const char *texture = ICX360_CHARACTER_TEXTURE;

    if (!song.loaded)
        return;
    if (strcmp(song.chart_info.player1, "bfwinter") == 0) {
        xml = ICX360_PLAYER_BFWINTER_XML;
        texture = ICX360_PLAYER_BFWINTER_TEXTURE;
    } else if (strcmp(song.chart_info.player1, "bfSans") == 0) {
        xml = ICX360_PLAYER_BFSANS_XML;
        texture = ICX360_PLAYER_BFSANS_TEXTURE;
    } else if (strcmp(song.chart_info.player1, "bfnightmareCup") == 0) {
        xml = ICX360_PLAYER_BFNIGHTMARE_XML;
        texture = ICX360_PLAYER_BFNIGHTMARE_TEXTURE;
    }

    player_idle_animation = ICX360_CHARACTER_ANIMATION;
    if (character_ready && current_player_xml != NULL &&
        strcmp(current_player_xml, xml) == 0) {
        /* A new song may reuse the same atlas, but never the previous song's
           last sing/miss pose. Re-enter the configured idle state at start. */
        (void)icx360_character_set_animation(
            &player_character, player_idle_animation, 100, 1);
        last_character_time_ms = song.rhythm.song_time_ms;
        return;
    }
    if (character_ready) {
        icx360_character_unload(&player_character);
        character_ready = false;
    }
    if (xml[0] != '\0' && texture[0] != '\0' &&
        icx360_character_load(&player_character, ICX360_CHARACTER_LIBRARY,
            xml, texture, ICX360_CHARACTER_ANIMATION, 120.0f, 260.0f, 1.0f)) {
        character_ready = true;
        current_player_xml = xml;
        (void)icx360_character_set_animation(
            &player_character, player_idle_animation, 100, 1);
        last_character_time_ms = song.rhythm.song_time_ms;
        xsdk_log_write("Player atlas selected for chart character ID: %s",
            song.chart_info.player1);
        return;
    }

    if (strcmp(xml, ICX360_CHARACTER_XML) != 0 &&
        ICX360_CHARACTER_XML[0] != '\0' &&
        ICX360_CHARACTER_TEXTURE[0] != '\0' &&
        icx360_character_load(&player_character, ICX360_CHARACTER_LIBRARY,
            ICX360_CHARACTER_XML, ICX360_CHARACTER_TEXTURE,
            ICX360_CHARACTER_ANIMATION, 120.0f, 260.0f, 1.0f)) {
        character_ready = true;
        current_player_xml = ICX360_CHARACTER_XML;
        (void)icx360_character_set_animation(
            &player_character, player_idle_animation, 100, 1);
        last_character_time_ms = song.rhythm.song_time_ms;
        xsdk_log_write("Player variant unavailable; using default Boyfriend atlas.");
    } else {
        current_player_xml = NULL;
        player_idle_animation = NULL;
        xsdk_log_write("Player atlas unavailable for chart character ID: %s",
            song.chart_info.player1);
    }
}

static void configure_opponent_character_for_song(void)
{
    const ICX360_CharacterProfile *profile = NULL;
    const char *xml = ICX360_OPPONENT_XML;
    const char *texture = ICX360_OPPONENT_TEXTURE;
    const char *idle = ICX360_OPPONENT_ANIMATION;
    static const char *custom_lanes[4] = {
        ICX360_OPPONENT_LEFT_ANIMATION,
        ICX360_OPPONENT_DOWN_ANIMATION,
        ICX360_OPPONENT_UP_ANIMATION,
        ICX360_OPPONENT_RIGHT_ANIMATION
    };
    const char *const *lanes = custom_lanes;

    if (!song.loaded)
        return;
    for (size_t i = 0; i < sizeof(opponent_profiles) / sizeof(opponent_profiles[0]); ++i) {
        if (strcmp(song.chart_info.player2, opponent_profiles[i].chart_id) == 0) {
            profile = &opponent_profiles[i];
            break;
        }
    }
    if (profile != NULL) {
        xml = profile->xml;
        texture = profile->texture;
        idle = profile->idle;
        lanes = profile->lanes;
    }

    if (xml == NULL || texture == NULL || xml[0] == '\0' || texture[0] == '\0') {
        if (opponent_ready) {
            icx360_character_unload(&opponent_character);
            opponent_ready = false;
        }
        current_opponent_xml = NULL;
        return;
    }
    if (opponent_ready && current_opponent_xml != NULL &&
        strcmp(current_opponent_xml, xml) == 0) {
        opponent_idle_animation = idle;
        for (unsigned lane = 0; lane < 4; ++lane)
            opponent_lane_animations[lane] = lanes[lane];
        /* Same atlas can serve consecutive songs; discard the previous
           opponent's final sing/hit pose and restore this song's idle. */
        (void)icx360_character_set_animation(
            &opponent_character, idle, 100, 1);
        return;
    }
    if (opponent_ready) {
        icx360_character_unload(&opponent_character);
        opponent_ready = false;
    }
    if (icx360_character_load(&opponent_character, ICX360_CHARACTER_LIBRARY,
            xml, texture, idle, 790.0f, 260.0f, 1.0f)) {
        opponent_ready = true;
        current_opponent_xml = xml;
        opponent_idle_animation = idle;
        for (unsigned lane = 0; lane < 4; ++lane)
            opponent_lane_animations[lane] = lanes[lane];
        xsdk_log_write("Opponent atlas selected for chart character ID: %s",
            song.chart_info.player2);
    } else if (profile != NULL && ICX360_OPPONENT_XML[0] != '\0' &&
               ICX360_OPPONENT_TEXTURE[0] != '\0' &&
               icx360_character_load(&opponent_character, ICX360_CHARACTER_LIBRARY,
                    ICX360_OPPONENT_XML, ICX360_OPPONENT_TEXTURE,
                    ICX360_OPPONENT_ANIMATION, 790.0f, 260.0f, 1.0f)) {
        opponent_ready = true;
        current_opponent_xml = ICX360_OPPONENT_XML;
        opponent_idle_animation = ICX360_OPPONENT_ANIMATION;
        for (unsigned lane = 0; lane < 4; ++lane)
            opponent_lane_animations[lane] = custom_lanes[lane];
        xsdk_log_write("Opponent variant unavailable; using configured fallback.");
    } else {
        current_opponent_xml = NULL;
        xsdk_log_write("No compatible opponent atlas for chart character ID: %s",
            song.chart_info.player2);
    }
}

static void configure_player3_character_for_song(void)
{
    const ICX360_CharacterProfile *profile = NULL;
    const char *xml = ICX360_PLAYER3_XML;
    const char *texture = ICX360_PLAYER3_TEXTURE;
    const char *idle = ICX360_PLAYER3_ANIMATION;
    static const char *custom_lanes[4] = {
        ICX360_PLAYER3_LEFT_ANIMATION,
        ICX360_PLAYER3_DOWN_ANIMATION,
        ICX360_PLAYER3_UP_ANIMATION,
        ICX360_PLAYER3_RIGHT_ANIMATION
    };
    const char *const *lanes = custom_lanes;

    if (!song.loaded)
        return;
    for (size_t i = 0; i < sizeof(opponent_profiles) / sizeof(opponent_profiles[0]); ++i) {
        if (song.chart_info.player3[0] != '\0' &&
            strcmp(song.chart_info.player3, opponent_profiles[i].chart_id) == 0) {
            profile = &opponent_profiles[i];
            break;
        }
    }
    if (profile != NULL) {
        xml = profile->xml;
        texture = profile->texture;
        idle = profile->idle;
        lanes = profile->lanes;
    }
    if (xml == NULL || texture == NULL || xml[0] == '\0' || texture[0] == '\0') {
        if (player3_ready) {
            icx360_character_unload(&player3_character);
            player3_ready = false;
        }
        current_player3_xml = NULL;
        return;
    }
    if (player3_ready && current_player3_xml != NULL &&
        strcmp(current_player3_xml, xml) == 0) {
        player3_idle_animation = idle;
        for (unsigned lane = 0; lane < 4; ++lane)
            player3_lane_animations[lane] = lanes[lane];
        /* Keep the third character in the new song's idle state too. */
        (void)icx360_character_set_animation(
            &player3_character, idle, 100, 1);
        return;
    }
    if (player3_ready) {
        icx360_character_unload(&player3_character);
        player3_ready = false;
    }
    if (icx360_character_load(&player3_character, ICX360_CHARACTER_LIBRARY,
            xml, texture, idle, 790.0f, 390.0f, 0.8f)) {
        player3_ready = true;
        current_player3_xml = xml;
        player3_idle_animation = idle;
        for (unsigned lane = 0; lane < 4; ++lane)
            player3_lane_animations[lane] = lanes[lane];
        xsdk_log_write("Third-character atlas selected for chart character ID: %s",
            song.chart_info.player3);
    } else {
        current_player3_xml = NULL;
        xsdk_log_write("No compatible third-character atlas for chart character ID: %s",
            song.chart_info.player3);
    }
}

static void play_chart_lane_animation(
    ICX360_Character *character,
    const char *idle_animation,
    const char *const lane_animations[4],
    const char *const alt_animations[4],
    unsigned lane,
    uint8_t note_kind
)
{
    int started = 0;

    if (character == NULL || !character->loaded || lane >= 4 ||
        note_kind == ICX360_NOTE_NO_ANIMATION)
        return;

    if (note_kind == ICX360_NOTE_ALT_ANIMATION &&
        alt_animations != NULL && alt_animations[lane] != NULL)
        started = icx360_character_set_animation(
            character, alt_animations[lane], 100, 0);
    if (!started && lane_animations != NULL && lane_animations[lane] != NULL)
        started = icx360_character_set_animation(
            character, lane_animations[lane], 100, 0);
    if (!started && idle_animation != NULL)
        (void)icx360_character_set_animation(character, idle_animation, 100, 1);
}

static void draw_character_with_camera(
    ICX360_Character *character, uint32_t width, uint32_t height)
{
    float old_x, old_y, old_scale;
    float zoom;
    if (character == NULL || !character->loaded || width == 0 || height == 0)
        return;
    zoom = camera.zoom > 0.1f ? camera.zoom : 1.0f;
    old_x = character->x;
    old_y = character->y;
    old_scale = character->scale;
    character->x = (float)width * 0.5f + (old_x - (float)width * 0.5f) * zoom;
    character->y = (float)height * 0.5f + (old_y - (float)height * 0.5f) * zoom;
    character->scale = old_scale * zoom;
    icx360_character_draw(character, &sprite_renderer);
    character->x = old_x;
    character->y = old_y;
    character->scale = old_scale;
}

static void draw_gameplay(uint32_t width, uint32_t height)
{
    /* HUD zoom from beat bumps / "Add Camera Zoom" events scales the note field. */
    const float hud_zoom = camera.hud_zoom > 0.5f ? camera.hud_zoom : 1.0f;
    const float lane_width = (float)LANE_WIDTH * hud_zoom;
    const float gap = (float)LANE_GAP * hud_zoom;
    const float total = lane_width * 4.0f + gap * 3.0f;
    const float start_x = ((float)width - total) * 0.5f;
    const float receptor_y = (float)height * 0.78f;
    const float base_speed = song.loaded && song.chart_info.scroll_speed > 0.0f
        ? song.chart_info.scroll_speed : 2.5f;
    const float chart_speed = song.loaded
        ? icx360_timeline_scroll_speed_at(
            &song.timeline, base_speed, song.rhythm.song_time_ms)
        : base_speed;
    const float pixels_per_ms = 0.088f * chart_speed;
    const float note_width = lane_width * 0.72f;
    const float note_inset = (lane_width - note_width) * 0.5f;
    const float colors[4][3] = {
        {0.20f, 0.72f, 1.00f},
        {0.35f, 1.00f, 0.55f},
        {1.00f, 0.78f, 0.20f},
        {1.00f, 0.35f, 0.48f}
    };
    const int64_t song_time = song.loaded ? song.rhythm.song_time_ms : 0;

    for (unsigned lane = 0; lane < 4; ++lane) {
        const float x = start_x + lane * (lane_width + gap);
        draw_rect(x, 0.0f, lane_width, (float)height,
                  0.10f, 0.13f, 0.19f, 0.24f);
        draw_rect(x, receptor_y, lane_width, 3.0f,
                  colors[lane][0], colors[lane][1], colors[lane][2], 0.45f);
        draw_rect(x + (lane_width - RECEPTOR_SIZE) * 0.5f,
                  receptor_y - RECEPTOR_SIZE * 0.5f,
                  RECEPTOR_SIZE, RECEPTOR_SIZE,
                  colors[lane][0], colors[lane][1], colors[lane][2], 0.95f);
    }

    if (!song.loaded || song.notes == NULL)
        return;

    for (size_t i = 0; i < song.note_count; ++i) {
        const ICX360_Note *note = &song.notes[i];
        int64_t delta;
        float x, y, sustain_height;
        if (note->state != ICX360_NOTE_PENDING &&
            note->state != ICX360_NOTE_HOLDING)
            continue;
        /* Note.hx removes these source note IDs entirely when mechanics are
           disabled outside Nightmare songs; do not leave ghost notes visible. */
        if (song.rhythm.hazard_mode == ICX360_HAZARD_DISABLED &&
            !song.rhythm.nightmare_song) {
            switch (note->source_note_type) {
            case ICX360_SOURCE_NOTE_BLUE_BONES:
            case ICX360_SOURCE_NOTE_INK:
            case ICX360_SOURCE_NOTE_DEATH_INK:
            case ICX360_SOURCE_NOTE_TRICKY:
            case ICX360_SOURCE_NOTE_FLASH:
            case ICX360_SOURCE_NOTE_TUNNEL_DEATH:
            case ICX360_SOURCE_NOTE_TUNNEL_INK:
            case ICX360_SOURCE_NOTE_DEVIL_FIRE:
                continue;
            default:
                break;
            }
        }
        delta = (int64_t)note->time_ms - song_time;
        if (delta < -180 || delta > 2100)
            continue;
        x = start_x + note->lane * (lane_width + gap) + note_inset;
        y = receptor_y - (float)delta * pixels_per_ms;
        sustain_height = (float)note->sustain_ms * pixels_per_ms;
        {
            float nr = colors[note->lane][0];
            float ng = colors[note->lane][1];
            float nb = colors[note->lane][2];
            float marker = 0.0f;
            uint8_t display_type = note->source_note_type;

            /* When mechanics are disabled, the source converts orange bones,
               parry and bounce variants to ordinary notes. Keep the drawing
               consistent with the effective gameplay type rather than the
               raw chart ID. Nightmare songs deliberately retain their types. */
            if (song.rhythm.hazard_mode == ICX360_HAZARD_DISABLED &&
                !song.rhythm.nightmare_song) {
                switch (display_type) {
                case ICX360_SOURCE_NOTE_ORANGE_BONES:
                case ICX360_SOURCE_NOTE_PARRY:
                case ICX360_SOURCE_NOTE_BLUE_BOUNCE:
                case ICX360_SOURCE_NOTE_ORANGE_BOUNCE:
                    display_type = ICX360_SOURCE_NOTE_STANDARD;
                    break;
                default:
                    break;
                }
            }

            /* Keep the source chart ownership visible: opponent and
               third-character notes are not player inputs, but they must
               remain distinguishable during their timing window. */
            if (note->owner == ICX360_NOTE_OWNER_OPPONENT) {
                nr = 1.0f; ng = 0.28f; nb = 0.24f;
            } else if (note->owner == ICX360_NOTE_OWNER_PLAYER3) {
                nr = 0.78f; ng = 0.42f; nb = 1.0f;
            }

            /* Source note types have distinct readable colors. Ownership
               colors remain dominant for opponent/player-three choreography. */
            if (note->owner == ICX360_NOTE_OWNER_PLAYER) {
                switch (display_type) {
                case ICX360_SOURCE_NOTE_BLUE_BONES:
                case ICX360_SOURCE_NOTE_BLUE_BOUNCE:
                    nr = 0.18f; ng = 0.55f; nb = 1.0f; marker = 5.0f; break;
                case ICX360_SOURCE_NOTE_ORANGE_BONES:
                case ICX360_SOURCE_NOTE_ORANGE_BOUNCE:
                    nr = 1.0f; ng = 0.43f; nb = 0.08f; marker = 5.0f; break;
                case ICX360_SOURCE_NOTE_INK:
                case ICX360_SOURCE_NOTE_TUNNEL_INK:
                    nr = 0.18f; ng = 0.92f; nb = 0.48f; marker = 5.0f; break;
                case ICX360_SOURCE_NOTE_DEATH_INK:
                case ICX360_SOURCE_NOTE_TUNNEL_DEATH:
                    nr = 0.72f; ng = 0.22f; nb = 0.92f; marker = 5.0f; break;
                case ICX360_SOURCE_NOTE_PARRY:
                    nr = 1.0f; ng = 0.48f; nb = 0.82f; marker = 5.0f; break;
                case ICX360_SOURCE_NOTE_TRICKY:
                    nr = 1.0f; ng = 0.86f; nb = 0.20f; marker = 5.0f; break;
                case ICX360_SOURCE_NOTE_FLASH:
                    nr = 0.94f; ng = 0.98f; nb = 1.0f; marker = 7.0f; break;
                case ICX360_SOURCE_NOTE_DEVIL_FIRE:
                    nr = 1.0f; ng = 0.20f; nb = 0.10f; marker = 5.0f; break;
                default:
                    break;
                }
            }

            if (sustain_height > 0.0f)
                draw_rect(x + note_width * 0.34f, y - sustain_height,
                          note_width * 0.32f, sustain_height,
                          nr, ng, nb, 0.62f);
            draw_rect(x, y - 11.0f, note_width, 22.0f,
                      nr, ng, nb, 1.0f);
            if (marker > 0.0f)
                draw_rect(x, y - 11.0f, note_width, marker,
                          1.0f, 1.0f, 1.0f, 0.95f);
        }
    }
}

int main(void)
{
    uint32_t width = 0;
    uint32_t height = 0;
    bool running = true;
    bool audio_ready = false;
    bool song_ready = false;
    bool catalog_ready = false;
    NTSTATUS status;

    memset(&input, 0, sizeof(input));
    icx360_audio_mixer_init(&audio_mixer);
    xsdk_log_write("Indie Cross X360: native runtime");

    status = xsdk_gpu_open();
    if (!NT_SUCCESS(status)) {
        xsdk_log_write("GPU initialization failed: 0x%08X", (unsigned)status);
        return 1;
    }

    status = xsdk_present_open(
        XSDK_DISPLAY_720P, DISPLAY_BUFFERS, SWAP_INTERVAL, &width, &height
    );
    if (!NT_SUCCESS(status)) {
        xsdk_log_write("Display initialization failed: 0x%08X", (unsigned)status);
        (void)xsdk_gpu_close();
        return 2;
    }

    if (!graphics_open(width, height))
        xsdk_log_write("Sprite graphics initialization failed; continuing with clear-only output");

    if (ICX360_CHARACTER_XML[0] != '\0' && ICX360_CHARACTER_TEXTURE[0] != '\0') {
        if (icx360_character_load(&player_character, ICX360_CHARACTER_LIBRARY,
                ICX360_CHARACTER_XML, ICX360_CHARACTER_TEXTURE,
                ICX360_CHARACTER_ANIMATION, 120.0f, 260.0f, 1.0f)) {
            character_ready = true;
            current_player_xml = ICX360_CHARACTER_XML;
            xsdk_log_write("Default Boyfriend atlas loaded.");
        } else {
            xsdk_log_write("Character atlas failed to load; continuing without character.");
        }
    }

    if (ICX360_OPPONENT_XML[0] != '\0' && ICX360_OPPONENT_TEXTURE[0] != '\0') {
        if (icx360_character_load(&opponent_character, ICX360_CHARACTER_LIBRARY,
                ICX360_OPPONENT_XML, ICX360_OPPONENT_TEXTURE,
                ICX360_OPPONENT_ANIMATION, 790.0f, 260.0f, 1.0f)) {
            opponent_ready = true;
            current_opponent_xml = ICX360_OPPONENT_XML;
            opponent_idle_animation = ICX360_OPPONENT_ANIMATION;
            opponent_lane_animations[0] = ICX360_OPPONENT_LEFT_ANIMATION;
            opponent_lane_animations[1] = ICX360_OPPONENT_DOWN_ANIMATION;
            opponent_lane_animations[2] = ICX360_OPPONENT_UP_ANIMATION;
            opponent_lane_animations[3] = ICX360_OPPONENT_RIGHT_ANIMATION;
            xsdk_log_write("Opponent character atlas loaded.");
        } else {
            xsdk_log_write("Opponent atlas failed to load.");
        }
    }

    if (ICX360_PLAYER3_XML[0] != '\0' && ICX360_PLAYER3_TEXTURE[0] != '\0') {
        if (icx360_character_load(&player3_character, ICX360_CHARACTER_LIBRARY,
                ICX360_PLAYER3_XML, ICX360_PLAYER3_TEXTURE,
                ICX360_PLAYER3_ANIMATION, 790.0f, 390.0f, 0.8f)) {
            player3_ready = true;
            current_player3_xml = ICX360_PLAYER3_XML;
            player3_idle_animation = ICX360_PLAYER3_ANIMATION;
            player3_lane_animations[0] = ICX360_PLAYER3_LEFT_ANIMATION;
            player3_lane_animations[1] = ICX360_PLAYER3_DOWN_ANIMATION;
            player3_lane_animations[2] = ICX360_PLAYER3_UP_ANIMATION;
            player3_lane_animations[3] = ICX360_PLAYER3_RIGHT_ANIMATION;
            xsdk_log_write("Player-three character atlas loaded.");
        } else {
            xsdk_log_write("Player-three atlas failed to load.");
        }
    }

    if (ICX360_CATALOG_PATH[0] != '\0') {
        if (icx360_catalog_load(&song_catalog, ICX360_CATALOG_LIBRARY, ICX360_CATALOG_PATH)) {
            catalog_ready = true;
            if (!profile_loaded) {
                (void)icx360_save_read_file(&profile, ICX360_PROFILE_PATH);
                profile_loaded = true;
            }
            if (icx360_audio_device_open()) {
                audio_ready = true;
                xsdk_log_write("Song catalog ready. D-pad selects; A starts; Back exits.");
            } else {
                xsdk_log_write("Catalog loaded but XSDK audio initialization failed.");
                catalog_ready = false;
            }
        } else {
            xsdk_log_write("Song catalog failed to load; check manifest path and entries.");
        }
    } else if (configured_song()) {
        const char *voices = ICX360_VOICES_PATH[0] != '\0'
            ? ICX360_VOICES_PATH : NULL;
        if (icx360_song_load(&song, ICX360_CHART_LIBRARY, ICX360_CHART_PATH,
                ICX360_AUDIO_LIBRARY, ICX360_INST_PATH, voices)) {
            if (!icx360_save_parse_chart_path(ICX360_CHART_PATH, current_song_id,
                    sizeof(current_song_id), &current_difficulty))
                current_song_id[0] = '\0';
            configure_player_character_for_song();
            configure_opponent_character_for_song();
            configure_player3_character_for_song();
            configure_stage_for_song();
            song_ready = true;
            if (icx360_audio_device_open()) {
                audio_ready = true;
                if (!icx360_session_init(&session, &song, &audio_mixer))
                    xsdk_log_write("Song loaded but session initialization failed");
                else
                    xsdk_log_write("Song ready. Press A to start; Start pauses; LB restarts.");
            } else {
                xsdk_log_write("Song loaded but XSDK audio initialization failed");
            }
        } else {
            xsdk_log_write("Configured song could not be loaded; check game assets paths");
        }
    } else {
        xsdk_log_write("No song configured. Set ICX360_CATALOG_PATH or chart/audio paths in CMake.");
    }

    xsdk_log_write("Display ready: %ux%u", (unsigned)width, (unsigned)height);
    xsdk_log_write("X/A/Y/B or D-pad: lanes; Back: exit");

    while (running) {
        INPUT_STATE raw = {0};
        if (XamInputGetState(0, 0, &raw) == ERROR_SUCCESS) {
            icx360_input_update(
                &input, raw.gamepad.buttons,
                raw.gamepad.thumb_lx, raw.gamepad.thumb_ly
            );
            if (input.exit_pressed)
                running = false;
            if (catalog_ready && !song_ready) {
                if (input.reset_pressed) {
                    profile.hazard_mode = (uint8_t)((profile.hazard_mode + 1u) % 3u);
                    if (!icx360_save_write_file(&profile, ICX360_PROFILE_PATH))
                        xsdk_log_write("Mechanic mode could not be saved.");
                }
                if (input.left_pressed || input.down_pressed)
                    icx360_catalog_move(&song_catalog, -1);
                else if (input.right_pressed || input.up_pressed)
                    icx360_catalog_move(&song_catalog, 1);
                if (input.confirm_pressed) {
                    const ICX360_CatalogEntry *entry = icx360_catalog_selected(&song_catalog);
                    if (entry != NULL && icx360_song_load(&song, ICX360_CATALOG_LIBRARY,
                            entry->chart, ICX360_AUDIO_LIBRARY, entry->instrumental,
                            entry->vocals[0] != '\0' ? entry->vocals : NULL) &&
                        icx360_session_init(&session, &song, &audio_mixer)) {
                        song_ready = true;
                        if (!profile_loaded) {
                            (void)icx360_save_read_file(&profile, ICX360_PROFILE_PATH);
                            profile_loaded = true;
                        }
                        if (!icx360_save_parse_chart_path(entry->chart, current_song_id,
                                sizeof(current_song_id), &current_difficulty))
                            current_song_id[0] = '\0';
                        song.rhythm.hazard_mode = profile.hazard_mode;
                        icx360_save_on_song_start(&profile, current_song_id,
                            song.chart_info.player2);
                        /* Secret-character unlocks happen when the song starts,
                           not only after a successful clear. Persist them now so
                           leaving or losing the song cannot discard the unlock. */
                        if (!icx360_save_write_file(&profile, ICX360_PROFILE_PATH))
                            xsdk_log_write("Profile unlock update could not be saved.");
                        results_recorded = false;
                        configure_player_character_for_song();
                        configure_opponent_character_for_song();
                        configure_player3_character_for_song();
                        configure_stage_for_song();
                        if (!icx360_session_start(&session)) {
                            xsdk_log_write("Selected song could not start.");
                            icx360_session_stop(&session);
                            stage_unload();
                            song_ready = false;
                        }
                    } else {
                        xsdk_log_write("Selected song failed to load; verify chart and OGG paths.");
                    }
                }
            } else if (song_ready && audio_ready) {
                if ((session.state == ICX360_SESSION_RESULTS ||
                     session.state == ICX360_SESSION_PAUSED ||
                     session.state == ICX360_SESSION_GAME_OVER) && input.cancel_pressed &&
                    catalog_ready) {
                    icx360_session_stop(&session);
                    stage_unload();
                    song_ready = false;
                } else {
                    icx360_session_update(&session, &input);
                    if (session.state == ICX360_SESSION_RESULTS && !results_recorded &&
                        current_song_id[0] != '\0') {
                        results_recorded = true;
                        (void)icx360_save_record_song(&profile, current_song_id,
                            current_difficulty, icx360_rhythm_final_score(&song.rhythm),
                            icx360_rhythm_combo_rank(&song.rhythm), 0);
                        icx360_save_on_song_complete(&profile, current_song_id,
                            current_difficulty);
                        if (!icx360_save_write_file(&profile, ICX360_PROFILE_PATH))
                            xsdk_log_write("Profile could not be saved.");
                    }
                }
            }
        }

        if (song_ready && song.loaded) {
            if (camera.base_zoom <= 0.0f) icx360_camera_init(&camera, 1.0f);
            if (session.state == ICX360_SESSION_PLAYING)
                icx360_camera_update(&camera, &song.timeline,
                                     song.rhythm.song_time_ms);
        } else {
            camera.base_zoom = 0.0f; camera.hud_zoom = 1.0f;
        }

        if ((character_ready || opponent_ready || player3_ready) &&
            song_ready && song.loaded) {
            const uint64_t now = song.rhythm.song_time_ms;
            /* Dispatch opponent/player-three choreography once, at the
               original chart timestamp, independently of local input. */
            for (size_t i = 0; i < song.note_count; ++i) {
                ICX360_Note *note = &song.notes[i];
                ICX360_Character *target = NULL;
                const char *idle = NULL;
                static const char *opponent_alt_lanes[4] = {
                    "singLEFT-alt", "singDOWN-alt", "singUP-alt", "singRIGHT-alt"
                };
                static const char *player3_alt_lanes[4] = {
                    "singLEFT-alt", "singDOWN-alt", "singUP-alt", "singRIGHT-alt"
                };
                const char *const *lanes = NULL;
                const char *const *alt_lanes = NULL;
                if (note->owner == ICX360_NOTE_OWNER_OPPONENT && opponent_ready) {
                    target = &opponent_character;
                    idle = opponent_idle_animation != NULL
                        ? opponent_idle_animation : ICX360_OPPONENT_ANIMATION;
                    lanes = opponent_lane_animations;
                    alt_lanes = opponent_alt_lanes;
                } else if (note->owner == ICX360_NOTE_OWNER_PLAYER3 && player3_ready) {
                    target = &player3_character;
                    idle = player3_idle_animation != NULL
                        ? player3_idle_animation : ICX360_PLAYER3_ANIMATION;
                    lanes = player3_lane_animations;
                    alt_lanes = player3_alt_lanes;
                }
                if (target == NULL || note->presentation_started ||
                    now < note->time_ms) continue;
                note->presentation_started = 1;
                play_chart_lane_animation(target, idle, lanes, alt_lanes,
                    note->lane, note->kind);
            }
            const uint64_t elapsed = now >= last_character_time_ms
                ? now - last_character_time_ms : 0;
            if (character_ready && elapsed > 0 && elapsed <= UINT32_MAX)
                icx360_character_update(&player_character, (uint32_t)elapsed);
            last_character_time_ms = now;
            if (opponent_ready) {
                icx360_character_update(&opponent_character, (uint32_t)(elapsed > UINT32_MAX ? UINT32_MAX : elapsed));
                if (opponent_character.animation.finished)
                    (void)icx360_character_set_animation(&opponent_character,
                        opponent_idle_animation != NULL ? opponent_idle_animation :
                        ICX360_OPPONENT_ANIMATION, 100, 1);
            }
            if (player3_ready) {
                icx360_character_update(&player3_character, (uint32_t)(elapsed > UINT32_MAX ? UINT32_MAX : elapsed));
                if (player3_character.animation.finished)
                    (void)icx360_character_set_animation(&player3_character,
                        player3_idle_animation != NULL ? player3_idle_animation :
                        ICX360_PLAYER3_ANIMATION, 100, 1);
            }
            if (character_ready && player_character.animation.finished)
                (void)icx360_character_set_animation(
                    &player_character, player_idle_animation != NULL ? player_idle_animation :
                    ICX360_CHARACTER_ANIMATION, 100, 1);
            if (session.battle.attack_serial == 0)
                last_battle_attack_serial = 0;
            if (opponent_ready && session.battle.attack_serial != 0 &&
                session.battle.attack_serial != last_battle_attack_serial) {
                last_battle_attack_serial = session.battle.attack_serial;
                /* The original useAttackSlot() plays Cuphead's hit reaction. */
                if (!icx360_character_set_animation(
                        &opponent_character, "hit", 100, 0))
                    (void)icx360_character_set_animation(
                        &opponent_character, "hit-alt", 100, 0);
            }
            if (character_ready && song.rhythm.hit_serial == 0)
                last_character_hit_serial = 0;
            if (character_ready && song.rhythm.miss_serial == 0)
                last_character_miss_serial = 0;
            if (character_ready && song.rhythm.miss_serial != 0 &&
                song.rhythm.miss_serial != last_character_miss_serial) {
                static const char *miss_prefixes[4] = {
                    "BF NOTE LEFT MISS instance ",
                    "BF NOTE DOWN MISS instance ",
                    "BF NOTE UP MISS instance ",
                    "BF NOTE RIGHT MISS instance "
                };
                const unsigned lane = song.rhythm.last_miss_lane;
                last_character_miss_serial = song.rhythm.miss_serial;
                if (lane < 4 && song.rhythm.last_miss_kind != ICX360_NOTE_NO_ANIMATION &&
                    !icx360_character_set_animation(
                        &player_character, miss_prefixes[lane], 100, 0))
                    (void)icx360_character_set_animation(
                        &player_character, player_idle_animation != NULL ? player_idle_animation :
                            ICX360_CHARACTER_ANIMATION, 100, 1);
            }
            if (character_ready && song.rhythm.hit_serial != 0 &&
                song.rhythm.hit_serial != last_character_hit_serial) {
                static const char *sing_prefixes[4] = {
                    ICX360_CHARACTER_LEFT_ANIMATION,
                    ICX360_CHARACTER_DOWN_ANIMATION,
                    ICX360_CHARACTER_UP_ANIMATION,
                    ICX360_CHARACTER_RIGHT_ANIMATION
                };
                static const char *alt_prefixes[4] = {
                    ICX360_CHARACTER_ALT_LEFT_ANIMATION,
                    ICX360_CHARACTER_ALT_DOWN_ANIMATION,
                    ICX360_CHARACTER_ALT_UP_ANIMATION,
                    ICX360_CHARACTER_ALT_RIGHT_ANIMATION
                };
                const unsigned lane = song.rhythm.last_hit_lane;
                last_character_hit_serial = song.rhythm.hit_serial;
                if (lane < 4 && song.rhythm.last_hit_kind != ICX360_NOTE_NO_ANIMATION) {
                    const char *prefix = song.rhythm.last_hit_kind == ICX360_NOTE_ALT_ANIMATION
                        ? alt_prefixes[lane] : sing_prefixes[lane];
                    if (!icx360_character_set_animation(
                            &player_character, prefix, 100, 0) &&
                        (song.rhythm.last_hit_kind == ICX360_NOTE_ALT_ANIMATION
                            ? !icx360_character_set_animation(
                                &player_character, sing_prefixes[lane], 100, 0)
                            : 1))
                        (void)icx360_character_set_animation(
                            &player_character, player_idle_animation != NULL ? player_idle_animation :
                            ICX360_CHARACTER_ANIMATION, 100, 1);
                }
            }
        }

        if (song_ready && audio_ready &&
            session.state == ICX360_SESSION_PLAYING) {
            /* Audio producer and consumer stay serialized on this thread. */
            (void)icx360_audio_device_pump(&audio_mixer, AUDIO_WAIT_MS);
        }

        {
            uint32_t front_buffer = 0;
            status = xsdk_present_begin(&front_buffer, FRAME_WAIT_MS);
            if (!NT_SUCCESS(status)) {
                xsdk_log_write("Frame begin failed: 0x%08X", (unsigned)status);
                break;
            }
            xsdk_gpu_resolve(front_buffer, width, height, CLEAR_ARGB);
            if (song_ready && song.loaded)
                draw_stage_background(width, height);
            /* Characters belong to the scene layer: draw them before notes,
               battle effects, HUD and modal screens so they cannot cover UI. */
            if (song_ready && opponent_ready)
                draw_character_with_camera(&opponent_character, width, height);
            if (song_ready && player3_ready)
                draw_character_with_camera(&player3_character, width, height);
            if (song_ready && character_ready)
                draw_character_with_camera(&player_character, width, height);

            if (catalog_ready && !song_ready) {
                const ICX360_CatalogEntry *entry = icx360_catalog_selected(&song_catalog);
                char index_text[24];
                draw_rect(0, 0, (float)width, (float)height, 0.025f,0.035f,0.07f,1.0f);
                icx360_hud_draw_text(draw_hud_pixel, NULL, "INDIE CROSS", 60.0f, 70.0f, 4.0f, 0.25f,0.85f,1.0f,1.0f);
                icx360_hud_draw_text(draw_hud_pixel, NULL, "SELECT SONG", 60.0f, 150.0f, 2.0f, 1.0f,1.0f,1.0f,1.0f);
                /* Show a five-song window so the catalog feels navigable
                   without requiring a separate menu scene. */
                if (song_catalog.count > 0) {
                    for (int row = -2; row <= 2; ++row) {
                        size_t index = song_catalog.selected;
                        if (row < 0) {
                            const size_t back = (size_t)(-row) % song_catalog.count;
                            index = (index + song_catalog.count - back) % song_catalog.count;
                        } else {
                            index = (index + (size_t)row) % song_catalog.count;
                        }
                        const ICX360_CatalogEntry *visible = &song_catalog.entries[index];
                        const float y = 190.0f + (float)(row + 2) * 34.0f;
                        const int selected = row == 0;
                        icx360_hud_draw_text(draw_hud_pixel, NULL, visible->name,
                            60.0f, y, selected ? 2.5f : 1.8f,
                            selected ? 0.35f : 0.55f,
                            selected ? 1.0f : 0.65f,
                            selected ? 0.6f : 0.78f, 1.0f);
                    }
                }
                (void)snprintf(index_text, sizeof(index_text), "%u / %u",
                    (unsigned)(song_catalog.selected+1), (unsigned)song_catalog.count);
                icx360_hud_draw_text(draw_hud_pixel, NULL, index_text, 60.0f, 365.0f, 2.0f, 0.8f,0.85f,0.95f,1.0f);
                if (entry != NULL) {
                    static const char *const rank_names[5] = {
                        "CLEAR", "SDCB", "FC", "GFC", "MFC"
                    };
                    char best_id[48];
                    ICX360_Difficulty best_diff = ICX360_DIFFICULTY_NORMAL;
                    char best_text[64];
                    if (icx360_save_parse_chart_path(entry->chart, best_id,
                            sizeof(best_id), &best_diff)) {
                        const int32_t best = icx360_save_get_score(&profile, best_id, best_diff);
                        const int rank = icx360_save_get_combo_rank(&profile, best_id, best_diff);
                        if (best > 0 && rank >= 0 && rank < 5)
                            (void)snprintf(best_text, sizeof(best_text),
                                "BEST %ld %s", (long)best, rank_names[rank]);
                        else
                            (void)snprintf(best_text, sizeof(best_text), "BEST NONE");
                        icx360_hud_draw_text(draw_hud_pixel, NULL, best_text,
                            60.0f, 405.0f, 2.0f, 1.0f,0.9f,0.4f,1.0f);
                    }
                }
                {
                    const char *mode = profile.hazard_mode == ICX360_HAZARD_LETHAL
                        ? "MODE LETHAL" : profile.hazard_mode == ICX360_HAZARD_DISABLED
                        ? "MODE OFF" : "MODE PENALTY";
                    icx360_hud_draw_text(draw_hud_pixel, NULL, mode, 60.0f, 440.0f,
                        2.0f, 1.0f,0.75f,0.35f,1.0f);
                }
                icx360_hud_draw_text(draw_hud_pixel, NULL, "LB CHANGE MODE", 60.0f, 475.0f, 2.0f, 0.85f,0.75f,1.0f,1.0f);
                icx360_hud_draw_text(draw_hud_pixel, NULL, "DPAD SELECT", 60.0f, 505.0f, 2.0f, 0.7f,0.75f,0.85f,1.0f);
                icx360_hud_draw_text(draw_hud_pixel, NULL, "A PLAY", 60.0f, 535.0f, 2.0f, 0.35f,1.0f,0.6f,1.0f);
                icx360_hud_draw_text(draw_hud_pixel, NULL, "BACK EXIT", 60.0f, 565.0f, 2.0f, 1.0f,0.6f,0.6f,1.0f);
            } else {
                draw_gameplay(width, height);
            }
            if (song_ready && song.loaded) {
                const ICX360_Battle *bt = &session.battle;
                /* Bendy ink screen, flash sequence, Devil-fire burn and hazard
                   hit feedback, all driven by the song-clock battle state. */
                if (bt->ink_overlay > 0.0f)
                    draw_rect(0, 0, (float)width, (float)height,
                        0.02f, 0.01f, 0.0f, 0.55f * bt->ink_overlay);
                if (bt->flash_ms > 0)
                    draw_rect(0, 0, (float)width, (float)height, 1.0f, 1.0f, 1.0f,
                        (float)bt->flash_ms / (float)ICX360_FLASH_MS);
                if (bt->burn_ms > 0)
                    draw_rect(0, 0, (float)width, (float)height, 1.0f, 0.35f, 0.05f,
                        0.35f * (float)bt->burn_ms / (float)ICX360_BURN_MS);
                if (bt->hazard_flash_ms > 0)
                    draw_rect(0, 0, (float)width, (float)height, 0.9f, 0.05f, 0.1f,
                        0.4f * (float)bt->hazard_flash_ms / (float)ICX360_HAZARD_FLASH_MS);
                if (bt->parry_flash_ms > 0)
                    draw_rect(0, 0, (float)width, (float)height, 1.0f, 0.4f, 0.7f,
                        0.3f * (float)bt->parry_flash_ms / (float)ICX360_PARRY_FLASH_MS);
                /* Cuphead's attack-slot meter: show charge progress and the
                   ready state so the player can time the RB/R3 attack input. */
                {
                    const float meter_x = 24.0f;
                    const float meter_y = (float)height - 54.0f;
                    const float meter_w = 190.0f;
                    const float fill = bt->cards != 0 ? 1.0f :
                        (float)bt->card_meter_milli / 200000.0f;
                    draw_rect(meter_x - 5.0f, meter_y - 19.0f,
                        meter_w + 10.0f, 46.0f, 0.02f, 0.02f, 0.04f, 0.78f);
                    draw_rect(meter_x, meter_y, meter_w, 12.0f,
                        0.18f, 0.18f, 0.22f, 0.95f);
                    if (fill > 0.0f)
                        draw_rect(meter_x, meter_y, meter_w * fill, 12.0f,
                            bt->cards != 0 ? 1.0f : 0.95f,
                            bt->cards != 0 ? 0.72f : 0.48f,
                            bt->cards != 0 ? 0.25f : 0.12f, 1.0f);
                    icx360_hud_draw_text(draw_hud_pixel, NULL,
                        bt->cards != 0 ? "CARD READY - RB" : "CARD METER",
                        meter_x, meter_y - 16.0f, 1.35f,
                        bt->cards != 0 ? 1.0f : 0.85f,
                        bt->cards != 0 ? 0.78f : 0.9f,
                        bt->cards != 0 ? 0.35f : 1.0f, 1.0f);
                }
                {
                    const ICX360_Dodge *dg = &session.dodge;
                    /* Script-specific dodge prompts and resolution feedback. */
                    if (dg->active && dg->hud_enabled) {
                        const int blue = dg->type == ICX360_DODGE_BLUE;
                        const char *prompt = blue ? "DONT MOVE" : "RB DODGE";
                        const char *detail = "SANS ATTACK";
                        float panel_x = ((float)width - 380.0f) * 0.5f;
                        if (dg->type == ICX360_DODGE_SAMMY) detail = "SAMMY AXE";
                        else if (dg->type == ICX360_DODGE_CUPHEAD) {
                            detail = dg->special == ICX360_DODGE_SPECIAL_CHASER
                                ? "CUPHEAD CHASER" : "CUPHEAD SHOT";
                        } else if (dg->type == ICX360_DODGE_ORANGE)
                            detail = "ORANGE BONE";
                        else if (blue) detail = "BLUE BONE";
                        if (dg->special == ICX360_DODGE_SPECIAL_ROUNDABOUT)
                            detail = "ROUNDABOUT";
                        else if (dg->special == ICX360_DODGE_SPECIAL_RB_BACK)
                            detail = "TURN BACK";
                        draw_rect(panel_x, 164.0f, 380.0f, 76.0f,
                            blue ? 0.08f : 0.12f, blue ? 0.30f : 0.12f,
                            blue ? 0.75f : 0.16f, 0.92f);
                        icx360_hud_draw_text(draw_hud_pixel, NULL, detail,
                            panel_x + 18.0f, 171.0f, 1.5f,
                            0.88f, 0.91f, 1.0f, 1.0f);
                        if (dg->can_press) {
                            icx360_hud_draw_text(draw_hud_pixel, NULL, prompt,
                                panel_x + 18.0f, 193.0f, 2.5f,
                                1.0f, 1.0f, 1.0f, 1.0f);
                            if (dg->resolve_in_ms > 0) {
                                float max_ms = 700.0f;
                                if (dg->type == ICX360_DODGE_SANS ||
                                    dg->type == ICX360_DODGE_BLUE ||
                                    dg->type == ICX360_DODGE_ORANGE) {
                                    const float bpm = icx360_timeline_bpm_at(
                                        &song.timeline, song.rhythm.song_time_ms);
                                    max_ms = bpm > 0.0f ? 120000.0f / bpm : 1000.0f;
                                } else if (dg->special == ICX360_DODGE_SPECIAL_CHASER)
                                    max_ms = 2200.0f;
                                else if (dg->special == ICX360_DODGE_SPECIAL_ROUNDABOUT ||
                                         dg->special == ICX360_DODGE_SPECIAL_RB_BACK)
                                    max_ms = 900.0f;
                                {
                                    float fraction = (float)dg->resolve_in_ms / max_ms;
                                    if (fraction < 0.0f) fraction = 0.0f;
                                    if (fraction > 1.0f) fraction = 1.0f;
                                    draw_rect(panel_x + 18.0f, 226.0f, 344.0f, 5.0f,
                                        0.28f, 0.30f, 0.36f, 1.0f);
                                    draw_rect(panel_x + 18.0f, 226.0f,
                                        344.0f * fraction,
                                    5.0f, blue ? 0.20f : 1.0f,
                                        blue ? 0.65f : 0.55f, blue ? 1.0f : 0.12f, 1.0f);
                                }
                            }
                        } else {
                            const char *outcome = dg->last_outcome == ICX360_DODGE_OUTCOME_DODGED
                                ? "DODGED" : dg->last_outcome == ICX360_DODGE_OUTCOME_AVOIDED
                                ? "GOOD" : dg->last_outcome == ICX360_DODGE_OUTCOME_BLUE_PRESSED
                                ? "DONT MOVE!" : "HIT";
                            icx360_hud_draw_text(draw_hud_pixel, NULL, outcome,
                                panel_x + 18.0f, 198.0f, 2.5f,
                                dg->last_outcome == ICX360_DODGE_OUTCOME_HIT ? 1.0f : 0.35f,
                                dg->last_outcome == ICX360_DODGE_OUTCOME_HIT ? 0.18f : 1.0f,
                                dg->last_outcome == ICX360_DODGE_OUTCOME_HIT ? 0.18f : 0.55f,
                                1.0f);
                        }
                    }
                    /* Karma buffer (Sans hall stage) trails the health bar. */
                    if (song.rhythm.kr_enabled && song.rhythm.kr_micro > 0) {
                        const float kr = (float)song.rhythm.kr_micro / 1000000.0f;
                        draw_rect(((float)width - 360.0f) * 0.5f, 96.0f,
                            360.0f * kr, 6.0f, 1.0f, 0.0f, 1.0f, 0.9f);
                    }
                }
                for (unsigned card = 0; card < ICX360_CARD_MAX; ++card)
                    draw_rect(60.0f + (float)card * 34.0f, 110.0f, 26.0f, 38.0f,
                        card < bt->cards ? 1.0f : 0.18f,
                        card < bt->cards ? 0.95f : 0.20f,
                        card < bt->cards ? 0.80f : 0.26f, 0.95f);
            }
            if (song_ready && song.loaded) {
                float health_width = 360.0f * (float)song.rhythm.health_milli / 1000.0f;
                icx360_hud_draw(&song.rhythm, width, draw_hud_pixel, NULL);
                draw_rect(((float)width-360.0f)*0.5f, 82.0f, 360.0f, 12.0f, 0.12f,0.14f,0.19f,0.95f);
                if (health_width > 0.0f)
                    draw_rect(((float)width-360.0f)*0.5f, 82.0f, health_width, 12.0f,
                        song.rhythm.health_milli > 250 ? 0.25f : 1.0f,
                        song.rhythm.health_milli > 250 ? 0.90f : 0.20f, 0.35f, 1.0f);
            }
            if (song_ready && session.state == ICX360_SESSION_PAUSED) {
                draw_rect(0, 250.0f, (float)width, 230.0f, 0.015f,0.02f,0.04f,0.88f);
                icx360_hud_draw_text(draw_hud_pixel, NULL, "PAUSED",
                    (float)width*0.5f-100.0f, 285.0f, 4.0f, 1.0f,0.9f,0.3f,1.0f);
                icx360_hud_draw_text(draw_hud_pixel, NULL, "A RESUME",
                    (float)width*0.5f-90.0f, 365.0f, 2.0f, 1.0f,1.0f,1.0f,1.0f);
                icx360_hud_draw_text(draw_hud_pixel, NULL, "B SONG MENU",
                    (float)width*0.5f-120.0f, 415.0f, 2.0f, 0.6f,0.85f,1.0f,1.0f);
            } else if (song_ready && session.state == ICX360_SESSION_GAME_OVER) {
                draw_rect(0, 220.0f, (float)width, 290.0f, 0.015f,0.02f,0.04f,0.92f);
                icx360_hud_draw_text(draw_hud_pixel, NULL, "GAME OVER",
                    (float)width*0.5f-135.0f, 265.0f, 4.0f, 1.0f,0.35f,0.40f,1.0f);
                icx360_hud_draw_text(draw_hud_pixel, NULL, "A RETRY",
                    (float)width*0.5f-90.0f, 370.0f, 2.0f, 0.35f,1.0f,0.6f,1.0f);
                if (catalog_ready)
                    icx360_hud_draw_text(draw_hud_pixel, NULL, "B SONG MENU",
                        (float)width*0.5f-120.0f, 420.0f, 2.0f, 0.6f,0.85f,1.0f,1.0f);
            } else if (song_ready && session.state == ICX360_SESSION_RESULTS) {
                char score_text[32], accuracy_text[32];
                (void)snprintf(score_text, sizeof(score_text), "SCORE %ld",
                               (long)icx360_rhythm_final_score(&song.rhythm));
                (void)snprintf(accuracy_text, sizeof(accuracy_text), "ACCURACY %ld%%",
                               (long)(song.rhythm.accuracy_milli/10));
                draw_rect(0, 220.0f, (float)width, 290.0f, 0.015f,0.02f,0.04f,0.90f);
                icx360_hud_draw_text(draw_hud_pixel, NULL, "SONG COMPLETE",
                    (float)width*0.5f-210.0f, 245.0f, 3.0f, 0.35f,1.0f,0.6f,1.0f);
                icx360_hud_draw_text(draw_hud_pixel, NULL, score_text,
                    (float)width*0.5f-120.0f, 325.0f, 2.0f, 1.0f,1.0f,1.0f,1.0f);
                icx360_hud_draw_text(draw_hud_pixel, NULL, accuracy_text,
                    (float)width*0.5f-140.0f, 365.0f, 2.0f, 0.8f,0.9f,1.0f,1.0f);
                icx360_hud_draw_text(draw_hud_pixel, NULL, "A RETRY",
                    (float)width*0.5f-90.0f, 430.0f, 2.0f, 0.35f,1.0f,0.6f,1.0f);
                if (catalog_ready)
                    icx360_hud_draw_text(draw_hud_pixel, NULL, "B SONG MENU",
                        (float)width*0.5f-120.0f, 470.0f, 2.0f, 0.6f,0.85f,1.0f,1.0f);
            }
            xsdk_present_end();
        }
    }

    if (song_ready)
        icx360_session_stop(&session);
    stage_unload();
    if (audio_ready)
        icx360_audio_device_close();
    if (song_ready && song.loaded)
        icx360_song_unload(&song, NULL);
    if (character_ready)
        icx360_character_unload(&player_character);
    if (opponent_ready)
        icx360_character_unload(&opponent_character);
    if (player3_ready)
        icx360_character_unload(&player3_character);
    if (texture_ready)
        icx360_texture_unload(&white_texture);
    if (renderer_ready)
        icx360_sprite_renderer_shutdown(&sprite_renderer);

    xsdk_present_close();
    status = xsdk_gpu_close();
    if (!NT_SUCCESS(status))
        xsdk_log_write("GPU shutdown failed: 0x%08X", (unsigned)status);

    xsdk_log_write("Indie Cross X360: platform shutdown");
    return 0;
}
