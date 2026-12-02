#include "icx360_texture.h"

#include "icx360_assets.h"
#include "xsdk/kernel.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum {
    ICXR_HEADER_BYTES = 12,
    ICXR_MAX_DIMENSION = 4096,
    ICXR_MAX_BYTES = 64 * 1024 * 1024
};

static uint32_t read_le32(const uint8_t *p)
{
    return (uint32_t)p[0] |
        ((uint32_t)p[1] << 8) |
        ((uint32_t)p[2] << 16) |
        ((uint32_t)p[3] << 24);
}

int icx360_texture_load(
    XsdkTexture *out,
    const char *library,
    const char *relative_path
)
{
    uint8_t header[ICXR_HEADER_BYTES];
    uint8_t *pixels = NULL;
    FILE *file = NULL;
    uint32_t width;
    uint32_t height;
    uint32_t byte_count;
    int result = 0;

    if (out == NULL || relative_path == NULL)
        return 0;

    memset(out, 0, sizeof(*out));
    file = icx360_asset_open(library, relative_path, "rb");
    if (file == NULL)
        return 0;

    if (fread(header, 1, sizeof(header), file) != sizeof(header))
        goto done;
    if (memcmp(header, "ICXR", 4) != 0)
        goto done;

    width = read_le32(header + 4);
    height = read_le32(header + 8);
    if (width == 0 || height == 0 ||
        width > ICXR_MAX_DIMENSION || height > ICXR_MAX_DIMENSION)
        goto done;
    if (width > ICXR_MAX_BYTES / 4u / height)
        goto done;

    byte_count = width * height * 4u;
    pixels = (uint8_t *)malloc(byte_count);
    if (pixels == NULL)
        goto done;
    if (fread(pixels, 1, byte_count, file) != byte_count)
        goto done;
    if (fgetc(file) != EOF)
        goto done;

    if (!NT_SUCCESS(xsdk_texture_create(
            out, XSDK_FORMAT_R8G8B8A8, width, height, 1, true))) {
        memset(out, 0, sizeof(*out));
        goto done;
    }

    xsdk_texture_upload(out, 0, pixels, width * 4u);
    result = 1;

done:
    free(pixels);
    fclose(file);
    return result;
}

void icx360_texture_unload(XsdkTexture *texture)
{
    if (texture != NULL && texture->texels != NULL)
        xsdk_texture_free(texture);
}
