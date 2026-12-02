#ifndef ICX360_TEXTURE_H
#define ICX360_TEXTURE_H

#include "xsdk/texture.h"

/* Load a pre-converted ICXR RGBA asset from an OpenFL logical library. */
int icx360_texture_load(
    XsdkTexture *out,
    const char *library,
    const char *relative_path
);

/* Release a texture created by icx360_texture_load. */
void icx360_texture_unload(XsdkTexture *texture);

#endif
