#include "icx360_sprite.h"
#include "icx360_sprite_validation.h"

#include "indie_cross_xbox360_shaders.h"
#include "xsdk/gpu.h"
#include "xsdk/kernel.h"

#include <stddef.h>
#include <math.h>
#include <string.h>

enum {
    SPRITE_VERTEX_COUNT = 6,
    SPRITE_FLOATS_PER_VERTEX = 8,
    SPRITE_BYTES = SPRITE_VERTEX_COUNT * SPRITE_FLOATS_PER_VERTEX * 4
};

typedef struct {
    float x, y;
    float u, v;
    float r, g, b, a;
} SpriteVertex;

static const XsdkVertexElement sprite_layout[] = {
    { .usage = XSDK_USAGE_POSITION, .format = XSDK_VERTEX_FLOAT2, .offset_bytes = 0 },
    { .usage = XSDK_USAGE_TEXCOORD, .format = XSDK_VERTEX_FLOAT2, .offset_bytes = 8 },
    { .usage = XSDK_USAGE_COLOR, .format = XSDK_VERTEX_FLOAT4, .offset_bytes = 16 }
};

/* Copy the vertex bytes through uint32_t words before writing to the
 * volatile GPU buffer. This avoids aliasing violations and keeps the
 * upload count explicit: 6 vertices * 8 32-bit components each. */
static void sprite_upload_vertices(
    ICX360_SpriteRenderer *renderer,
    const SpriteVertex vertices[SPRITE_VERTEX_COUNT]
)
{
    uint32_t words[SPRITE_VERTEX_COUNT * SPRITE_FLOATS_PER_VERTEX];
    const uint32_t word_count = SPRITE_VERTEX_COUNT * SPRITE_FLOATS_PER_VERTEX;

    memcpy(words, vertices, sizeof(words));
    for (uint32_t i = 0; i < word_count; ++i)
        renderer->vertices[i] = words[i];
}

int icx360_sprite_renderer_init(
    ICX360_SpriteRenderer *renderer,
    uint32_t screen_width,
    uint32_t screen_height
)
{
    NTSTATUS status;
    const uint32_t stride = SPRITE_FLOATS_PER_VERTEX * 4u;

    if (renderer == NULL || screen_width == 0 || screen_height == 0)
        return 0;
    memset(renderer, 0, sizeof(*renderer));
    renderer->screen_width = screen_width;
    renderer->screen_height = screen_height;
    renderer->vertex_bytes = SPRITE_BYTES;

    status = xsdk_shader_load(
        &renderer->vertex_shader,
        indie_cross_xbox360_vert.container,
        indie_cross_xbox360_vert.container_bytes
    );
    if (!NT_SUCCESS(status))
        goto fail;

    status = xsdk_shader_load(
        &renderer->pixel_shader,
        indie_cross_xbox360_frag.container,
        indie_cross_xbox360_frag.container_bytes
    );
    if (!NT_SUCCESS(status))
        goto fail;

    status = xsdk_shader_set_vertex_layout(
        &renderer->vertex_shader,
        sprite_layout,
        sizeof(sprite_layout) / sizeof(sprite_layout[0]),
        &stride
    );
    if (!NT_SUCCESS(status))
        goto fail;

    renderer->vertices = xsdk_gpu_alloc(renderer->vertex_bytes);
    if (renderer->vertices == NULL)
        goto fail;

    const XsdkSampler sampler = {
        .mag_filter = XSDK_FILTER_LINEAR,
        .min_filter = XSDK_FILTER_LINEAR,
        .mip_filter = XSDK_FILTER_POINT,
        .address_u = XSDK_ADDRESS_CLAMP,
        .address_v = XSDK_ADDRESS_CLAMP,
        .max_anisotropy = 1,
        .min_level = 0,
        .level_count = 1,
        .address_w = XSDK_ADDRESS_CLAMP,
        .border = XSDK_BORDER_BLACK
    };
    xsdk_texture_sampler_state(&renderer->sampler, &sampler);
    const XsdkBlend blend = {
        .color_source = XSDK_BLEND_SRC_ALPHA,
        .color_dest = XSDK_BLEND_ONE_MINUS_SRC_ALPHA,
        .color_op = XSDK_BLEND_OP_ADD,
        .alpha_source = XSDK_BLEND_ONE,
        .alpha_dest = XSDK_BLEND_ONE_MINUS_SRC_ALPHA,
        .alpha_op = XSDK_BLEND_OP_ADD,
        .write_mask = XSDK_WRITE_ALL,
        .alpha_to_coverage = false
    };
    xsdk_gpu_blend_state(&renderer->blend, &blend);
    renderer->ready = 1;
    return 1;

fail:
    icx360_sprite_renderer_shutdown(renderer);
    return 0;
}

void icx360_sprite_renderer_draw(
    ICX360_SpriteRenderer *renderer,
    const XsdkTexture *texture,
    float x, float y, float width, float height,
    float red, float green, float blue, float alpha
)
{
    float left, right, top, bottom;

    if (renderer == NULL || !renderer->ready || texture == NULL ||
        texture->texels == NULL || renderer->screen_width == 0 ||
        renderer->screen_height == 0 ||
        !icx360_sprite_draw_values_valid(
            x, y, width, height, red, green, blue, alpha))
        return;

    left = (2.0f * x / renderer->screen_width) - 1.0f;
    right = (2.0f * (x + width) / renderer->screen_width) - 1.0f;
    top = 1.0f - (2.0f * y / renderer->screen_height);
    bottom = 1.0f - (2.0f * (y + height) / renderer->screen_height);
    if (!isfinite(left) || !isfinite(right) || !isfinite(top) || !isfinite(bottom))
        return;

    const SpriteVertex quad[SPRITE_VERTEX_COUNT] = {
        { left,  top,    0, 0, red, green, blue, alpha },
        { right, top,    1, 0, red, green, blue, alpha },
        { right, bottom, 1, 1, red, green, blue, alpha },
        { left,  top,    0, 0, red, green, blue, alpha },
        { right, bottom, 1, 1, red, green, blue, alpha },
        { left,  bottom, 0, 1, red, green, blue, alpha }
    };
    sprite_upload_vertices(renderer, quad);

    xsdk_gpu_invalidate(xsdk_gpu_address(renderer->vertices), renderer->vertex_bytes);
    xsdk_gpu_set_blend(&renderer->blend);
    xsdk_gpu_set_shaders(&renderer->vertex_shader, &renderer->pixel_shader);
    xsdk_gpu_set_texture(0, texture, &renderer->sampler);
    xsdk_gpu_set_vertices(0, xsdk_gpu_address(renderer->vertices), renderer->vertex_bytes);
    xsdk_gpu_draw(XSDK_PRIMITIVE_TRIANGLE_LIST, SPRITE_VERTEX_COUNT);
}


void icx360_sprite_renderer_draw_atlas(
    ICX360_SpriteRenderer *renderer,
    const XsdkTexture *texture,
    const ICX360_AtlasFrame *frame,
    float x, float y, float scale,
    float red, float green, float blue, float alpha
)
{
    float left, right, top, bottom;
    float u0, v0, u1, v1;
    SpriteVertex quad[SPRITE_VERTEX_COUNT];

    if (renderer == NULL || !renderer->ready || texture == NULL || frame == NULL ||
        texture->texels == NULL || texture->width == 0 || texture->height == 0 ||
        !icx360_sprite_atlas_values_valid(
            x, y, scale, red, green, blue, alpha) ||
        frame->x < 0 || frame->y < 0 || frame->width <= 0 || frame->height <= 0 ||
        (uint32_t)frame->x > texture->width ||
        (uint32_t)frame->y > texture->height ||
        (uint32_t)frame->width > texture->width - (uint32_t)frame->x ||
        (uint32_t)frame->height > texture->height - (uint32_t)frame->y ||
        renderer->screen_width == 0 || renderer->screen_height == 0)
        return;

    /* Convert atlas coordinates before adding them: frame offsets and packed
       dimensions are signed 32-bit source values and their integer sum could
       overflow before reaching the float transform. */
    left = (2.0f * (x + (float)frame->frame_x * scale) / renderer->screen_width) - 1.0f;
    right = (2.0f * (x + ((float)frame->frame_x + (float)frame->width) * scale) / renderer->screen_width) - 1.0f;
    top = 1.0f - (2.0f * (y + (float)frame->frame_y * scale) / renderer->screen_height);
    bottom = 1.0f - (2.0f * (y + ((float)frame->frame_y + (float)frame->height) * scale) / renderer->screen_height);
    u0 = (float)frame->x / texture->width;
    v0 = (float)frame->y / texture->height;
    u1 = ((float)frame->x + (float)frame->width) / texture->width;
    v1 = ((float)frame->y + (float)frame->height) / texture->height;
    if (!isfinite(left) || !isfinite(right) || !isfinite(top) ||
        !isfinite(bottom) || !isfinite(u0) || !isfinite(v0) ||
        !isfinite(u1) || !isfinite(v1))
        return;

    quad[0] = (SpriteVertex){ left, top, u0, v0, red, green, blue, alpha };
    quad[1] = (SpriteVertex){ right, top, u1, v0, red, green, blue, alpha };
    quad[2] = (SpriteVertex){ right, bottom, u1, v1, red, green, blue, alpha };
    quad[3] = (SpriteVertex){ left, top, u0, v0, red, green, blue, alpha };
    quad[4] = (SpriteVertex){ right, bottom, u1, v1, red, green, blue, alpha };
    quad[5] = (SpriteVertex){ left, bottom, u0, v1, red, green, blue, alpha };
    sprite_upload_vertices(renderer, quad);
    xsdk_gpu_invalidate(xsdk_gpu_address(renderer->vertices), renderer->vertex_bytes);
    xsdk_gpu_set_blend(&renderer->blend);
    xsdk_gpu_set_shaders(&renderer->vertex_shader, &renderer->pixel_shader);
    xsdk_gpu_set_texture(0, texture, &renderer->sampler);
    xsdk_gpu_set_vertices(0, xsdk_gpu_address(renderer->vertices), renderer->vertex_bytes);
    xsdk_gpu_draw(XSDK_PRIMITIVE_TRIANGLE_LIST, SPRITE_VERTEX_COUNT);
}

void icx360_sprite_renderer_shutdown(ICX360_SpriteRenderer *renderer)
{
    if (renderer == NULL)
        return;
    if (renderer->vertices != NULL)
        xsdk_gpu_free(renderer->vertices);
    if (renderer->pixel_shader.microcode != NULL)
        xsdk_shader_free(&renderer->pixel_shader);
    if (renderer->vertex_shader.microcode != NULL)
        xsdk_shader_free(&renderer->vertex_shader);
    memset(renderer, 0, sizeof(*renderer));
}
