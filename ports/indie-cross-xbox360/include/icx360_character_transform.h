#ifndef ICX360_CHARACTER_TRANSFORM_H
#define ICX360_CHARACTER_TRANSFORM_H

#include <math.h>

/* Shared, platform-independent validation for character placement transforms. */
static inline int icx360_character_transform_valid(float x, float y, float scale)
{
    return isfinite(x) && isfinite(y) && isfinite(scale) && scale > 0.0f;
}

#endif
