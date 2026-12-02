#ifndef ICX360_SPRITE_H
#define ICX360_SPRITE_H

#include <stdint.h>
#include "xsdk/shader.h"
#include "xsdk/gpu.h"
#include "xsdk/texture.h"
#include "icx360_atlas.h"

typedef struct {
    XsdkShader vertex_shader;
    XsdkShader pixel_shader;
    volatile uint32_t *vertices;
    uint32_t vertex_bytes;
    uint32_t screen_width;
    uint32_t screen_height;
    XsdkSamplerState sampler;
    XsdkBlendState blend;
    int ready;
} ICX360_SpriteRenderer;

int icx360_sprite_renderer_init(
    ICX360_SpriteRenderer *renderer,
    uint32_t screen_width,
    uint32_t screen_height
);
void icx360_sprite_renderer_draw(
    ICX360_SpriteRenderer *renderer,
    const XsdkTexture *texture,
    float x, float y, float width, float height,
    float red, float green, float blue, float alpha
);
void icx360_sprite_renderer_draw_atlas(ICX360_SpriteRenderer *renderer, const XsdkTexture *texture, const ICX360_AtlasFrame *frame, float x, float y, float scale, float red, float green, float blue, float alpha);
void icx360_sprite_renderer_shutdown(ICX360_SpriteRenderer *renderer);

#endif
