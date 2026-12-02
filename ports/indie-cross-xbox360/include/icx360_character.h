#ifndef ICX360_CHARACTER_H
#define ICX360_CHARACTER_H
#include <stddef.h>
#include <stdint.h>
#include "icx360_atlas.h"
#include "icx360_sprite.h"
#include "icx360_texture.h"
#define ICX360_CHARACTER_MAX_FRAMES 2048u
#define ICX360_CHARACTER_MAX_XML_BYTES (2u * 1024u * 1024u)
typedef struct {
    XsdkTexture texture;
    ICX360_AtlasFrame *frames;
    uint16_t *animation_indices;
    size_t frame_count;
    ICX360_Animation animation;
    float x, y, scale;
    float red, green, blue, alpha;
    uint8_t loaded;
} ICX360_Character;
int icx360_character_load(ICX360_Character *character, const char *library,
    const char *xml_path, const char *texture_path, const char *initial_animation,
    float x, float y, float scale);
int icx360_character_set_animation(ICX360_Character *character, const char *prefix,
    uint32_t frame_duration_ms, int loop);
void icx360_character_update(ICX360_Character *character, uint32_t elapsed_ms);
void icx360_character_draw(ICX360_Character *character, ICX360_SpriteRenderer *renderer);
void icx360_character_unload(ICX360_Character *character);
#endif
