#ifndef ICX360_HUD_H
#define ICX360_HUD_H

#include <stdint.h>
#include "icx360_rhythm.h"

typedef void (*ICX360_HudPixelFn)(void *context, float x, float y,
                                  float width, float height,
                                  float red, float green, float blue,
                                  float alpha);

/* Draws a compact 5x7 bitmap HUD using the caller's rectangle primitive. */
void icx360_hud_draw_text(ICX360_HudPixelFn draw_pixel, void *context,\n                          const char *text, float x, float y, float scale,\n                          float red, float green, float blue, float alpha);\nvoid icx360_hud_draw(const ICX360_Rhythm *rhythm, uint32_t screen_width,
                     ICX360_HudPixelFn draw_pixel, void *context);

#endif
