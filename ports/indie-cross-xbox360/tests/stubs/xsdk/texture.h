#ifndef ICX360_TEST_XSDK_TEXTURE_H
#define ICX360_TEST_XSDK_TEXTURE_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "gpu.h"
typedef struct { uint32_t opaque; } XsdkTexture;
typedef enum { XSDK_FORMAT_R8G8B8A8 = 0 } XsdkFormat;
NTSTATUS xsdk_texture_create(XsdkTexture *texture, XsdkFormat format,
    uint32_t width, uint32_t height, uint32_t levels, bool render_target);
NTSTATUS xsdk_texture_upload(XsdkTexture *texture, uint32_t level,
    const void *data, size_t bytes);
#endif
