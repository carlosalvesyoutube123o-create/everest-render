#include "icx360_character.h"
#include "icx360_assets.h"
#include "icx360_character_transform.h"
#include <stdio.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
static int read_xml(const char *library, const char *path, char **out_data, size_t *out_size)
{
    FILE *file;
    long length;
    char *data;
    *out_data = NULL; *out_size = 0;
    file = icx360_asset_open(library, path, "rb");
    if (file == NULL) return 0;
    if (fseek(file, 0, SEEK_END) != 0) goto fail;
    length = ftell(file);
    if (length <= 0 || (unsigned long)length > ICX360_CHARACTER_MAX_XML_BYTES) goto fail;
    if (fseek(file, 0, SEEK_SET) != 0) goto fail;
    data = (char *)malloc((size_t)length);
    if (data == NULL) goto fail;
    if (fread(data, 1, (size_t)length, file) != (size_t)length) { free(data); goto fail; }
    fclose(file); *out_data = data; *out_size = (size_t)length; return 1;
fail:
    fclose(file); return 0;
}
int icx360_character_load(ICX360_Character *character, const char *library,
    const char *xml_path, const char *texture_path, const char *initial_animation,
    float x, float y, float scale)
{
    char *xml = NULL;
    size_t xml_bytes = 0;
    int ok = 0;
    if (character == NULL || xml_path == NULL || texture_path == NULL ||
        initial_animation == NULL || !icx360_character_transform_valid(x, y, scale)) return 0;
    memset(character, 0, sizeof(*character));
    character->frames = (ICX360_AtlasFrame *)calloc(ICX360_CHARACTER_MAX_FRAMES, sizeof(*character->frames));
    character->animation_indices = (uint16_t *)calloc(ICX360_CHARACTER_MAX_FRAMES, sizeof(*character->animation_indices));
    if (character->frames == NULL || character->animation_indices == NULL) goto done;
    if (!read_xml(library, xml_path, &xml, &xml_bytes)) goto done;
    if (!icx360_atlas_parse(xml, xml_bytes, character->frames,
        ICX360_CHARACTER_MAX_FRAMES, &character->frame_count)) goto done;
    if (!icx360_texture_load(&character->texture, library, texture_path)) goto done;
    character->x = x; character->y = y; character->scale = scale;
    character->red = character->green = character->blue = character->alpha = 1.0f;
    character->loaded = 1;
    if (!icx360_character_set_animation(character, initial_animation, 100, 1)) goto done;
    ok = 1;
done:
    free(xml);
    if (!ok) icx360_character_unload(character);
    return ok;
}
int icx360_character_set_animation(ICX360_Character *character, const char *prefix,
    uint32_t frame_duration_ms, int loop)
{
    if (character == NULL || !character->loaded) return 0;
    return icx360_animation_from_prefix(&character->animation, character->frames,
        character->frame_count, prefix, character->animation_indices,
        ICX360_CHARACTER_MAX_FRAMES, frame_duration_ms, loop);
}
void icx360_character_update(ICX360_Character *character, uint32_t elapsed_ms)
{
    if (character != NULL && character->loaded)
        icx360_animation_update(&character->animation, elapsed_ms);
}
void icx360_character_draw(ICX360_Character *character, ICX360_SpriteRenderer *renderer)
{
    const ICX360_AtlasFrame *frame;
    if (character == NULL || !character->loaded || renderer == NULL) return;
    frame = icx360_animation_current(&character->animation, character->frames, character->frame_count);
    if (frame != NULL) icx360_sprite_renderer_draw_atlas(renderer, &character->texture,
        frame, character->x, character->y, character->scale,
        character->red, character->green, character->blue, character->alpha);
}
void icx360_character_unload(ICX360_Character *character)
{
    if (character == NULL) return;
    icx360_texture_unload(&character->texture);
    free(character->frames); free(character->animation_indices);
    memset(character, 0, sizeof(*character));
}
