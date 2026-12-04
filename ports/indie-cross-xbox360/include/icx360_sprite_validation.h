#ifndef ICX360_SPRITE_VALIDATION_H
#define ICX360_SPRITE_VALIDATION_H

#include <math.h>

static inline int icx360_sprite_draw_values_valid(
    float x, float y, float width, float height,
    float red, float green, float blue, float alpha)
{
    return isfinite(x) && isfinite(y) &&
        isfinite(width) && isfinite(height) && width > 0.0f && height > 0.0f &&
        isfinite(red) && isfinite(green) && isfinite(blue) && isfinite(alpha);
}

static inline int icx360_sprite_atlas_values_valid(
    float x, float y, float scale,
    float red, float green, float blue, float alpha)
{
    return isfinite(x) && isfinite(y) && isfinite(scale) && scale > 0.0f &&
        isfinite(red) && isfinite(green) && isfinite(blue) && isfinite(alpha);
}

#endif
