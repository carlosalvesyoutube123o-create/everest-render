#ifndef ICX360_ATLAS_H
#define ICX360_ATLAS_H

#include <stddef.h>
#include <stdint.h>

#define ICX360_ATLAS_NAME_MAX 160

typedef struct {
    char name[ICX360_ATLAS_NAME_MAX];
    int32_t x, y, width, height;
    int32_t frame_x, frame_y, frame_width, frame_height;
} ICX360_AtlasFrame;

typedef struct {
    uint16_t *frame_indices;
    uint16_t frame_count;
    uint16_t current_frame;
    uint32_t frame_duration_ms;
    uint32_t elapsed_ms;
    uint8_t loop;
    uint8_t finished;
} ICX360_Animation;

/* Parses Sparrow/Adobe Animate TextureAtlas XML into caller-owned storage. */
int icx360_atlas_parse(
    const char *xml, size_t xml_bytes,
    ICX360_AtlasFrame *frames, size_t frame_capacity,
    size_t *frame_count
);

/* Builds an animation from atlas entries whose names start with prefix.
   Frame order is the order in the XML atlas. */
int icx360_animation_from_prefix(
    ICX360_Animation *animation,
    const ICX360_AtlasFrame *frames, size_t atlas_count,
    const char *prefix, uint16_t *index_storage,
    size_t index_capacity, uint32_t frame_duration_ms, int loop
);

void icx360_animation_update(ICX360_Animation *animation, uint32_t elapsed_ms);
const ICX360_AtlasFrame *icx360_animation_current(
    const ICX360_Animation *animation,
    const ICX360_AtlasFrame *frames, size_t atlas_count
);

#endif
