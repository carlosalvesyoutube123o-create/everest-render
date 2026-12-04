#include "icx360_hud.h"

#include <stddef.h>
#include <stdio.h>
#include <string.h>

typedef struct { char character; uint8_t rows[7]; } Glyph;

static const Glyph glyphs[] = {
    {'0',{14,17,19,21,25,17,14}}, {'1',{4,12,4,4,4,4,14}},
    {'2',{14,17,1,2,4,8,31}}, {'3',{30,1,1,14,1,1,30}},
    {'4',{2,6,10,18,31,2,2}}, {'5',{31,16,16,30,1,1,30}},
    {'6',{6,8,16,30,17,17,14}}, {'7',{31,1,2,4,8,8,8}},
    {'8',{14,17,17,14,17,17,14}}, {'9',{14,17,17,15,1,2,12}},
    {'A',{14,17,17,31,17,17,17}}, {'B',{30,17,17,30,17,17,30}},
    {'C',{14,17,16,16,16,17,14}}, {'D',{30,17,17,17,17,17,30}},
    {'E',{31,16,16,30,16,16,31}}, {'F',{31,16,16,30,16,16,16}},
    {'G',{14,17,16,23,17,17,15}}, {'H',{17,17,17,31,17,17,17}},
    {'I',{14,4,4,4,4,4,14}}, {'J',{7,2,2,2,18,18,12}},
    {'K',{17,18,20,24,20,18,17}}, {'L',{16,16,16,16,16,16,31}},
    {'M',{17,27,21,21,17,17,17}}, {'N',{17,25,21,19,17,17,17}},
    {'O',{14,17,17,17,17,17,14}}, {'P',{30,17,17,30,16,16,16}},
    {'Q',{14,17,17,17,21,18,13}}, {'R',{30,17,17,30,20,18,17}},
    {'S',{15,16,16,14,1,1,30}}, {'T',{31,4,4,4,4,4,4}},
    {'U',{17,17,17,17,17,17,14}}, {'V',{17,17,17,17,17,10,4}},
    {'W',{17,17,17,21,21,21,10}}, {'X',{17,17,10,4,10,17,17}},
    {'Y',{17,17,10,4,4,4,4}}, {'Z',{31,1,2,4,8,16,31}},
    {':',{0,4,4,0,4,4,0}}, {'%',{17,2,4,8,16,17,0}},
    {'-',{0,0,0,31,0,0,0}}, {'.',{0,0,0,0,0,12,12}},
    {' ',{0,0,0,0,0,0,0}}
};

static const uint8_t *find_glyph(char c)
{
    if (c >= 'a' && c <= 'z') c = (char)(c - 'a' + 'A');
    for (size_t i = 0; i < sizeof(glyphs)/sizeof(glyphs[0]); ++i)
        if (glyphs[i].character == c) return glyphs[i].rows;
    return glyphs[sizeof(glyphs)/sizeof(glyphs[0])-1].rows;
}

static void draw_text(ICX360_HudPixelFn draw, void *ctx, const char *text,
                      float x, float y, float scale,
                      float r, float g, float b, float a)
{
    for (size_t i = 0; text[i] != '\0'; ++i) {
        const uint8_t *rows = find_glyph(text[i]);
        for (unsigned row = 0; row < 7; ++row)
            for (unsigned col = 0; col < 5; ++col)
                if ((rows[row] & (uint8_t)(1u << (4u-col))) != 0)
                    draw(ctx, x + (float)(i*6u+col)*scale,
                         y + (float)row*scale, scale, scale, r,g,b,a);
    }
}

void icx360_hud_draw_text(ICX360_HudPixelFn draw_pixel, void *context,
                          const char *text, float x, float y, float scale,
                          float red, float green, float blue, float alpha)
{
    if (draw_pixel == NULL || text == NULL || scale <= 0.0f) return;
    draw_text(draw_pixel, context, text, x, y, scale, red, green, blue, alpha);
}

void icx360_hud_draw(const ICX360_Rhythm *rhythm, uint32_t screen_width,
                     ICX360_HudPixelFn draw_pixel, void *context)
{
    char value[32];
    float scale = screen_width >= 1280 ? 2.0f : 1.5f;
    float x = 24.0f, y = 22.0f;
    if (rhythm == NULL || draw_pixel == NULL) return;

    draw_text(draw_pixel, context, "SCORE", x, y, scale, 0.85f,0.92f,1.0f,1.0f);
    (void)snprintf(value, sizeof(value), "%ld", (long)rhythm->score);
    draw_text(draw_pixel, context, value, x, y+11.0f*scale, scale,
              1.0f,1.0f,1.0f,1.0f);

    x = (float)screen_width - 220.0f;
    draw_text(draw_pixel, context, "COMBO", x, y, scale, 0.85f,0.92f,1.0f,1.0f);
    (void)snprintf(value, sizeof(value), "%ld", (long)rhythm->combo);
    draw_text(draw_pixel, context, value, x, y+11.0f*scale, scale,
              1.0f,1.0f,1.0f,1.0f);

    draw_text(draw_pixel, context, "MISSES", x, y+24.0f*scale, scale,
              1.0f,0.55f,0.60f,1.0f);
    (void)snprintf(value, sizeof(value), "%ld", (long)rhythm->misses);
    draw_text(draw_pixel, context, value, x, y+35.0f*scale, scale,
              1.0f,1.0f,1.0f,1.0f);

    draw_text(draw_pixel, context, "ACCURACY", x, y+48.0f*scale, scale,
              0.85f,0.92f,1.0f,1.0f);
    (void)snprintf(value, sizeof(value), "%ld%%",
                   (long)(rhythm->accuracy_milli / 10));
    draw_text(draw_pixel, context, value, x, y+59.0f*scale, scale,
              1.0f,1.0f,1.0f,1.0f);

    if (rhythm->last_judgement != ICX360_JUDGE_NONE &&
        rhythm->judgement_timer_ms > 0) {
        const char *label = "MISS";
        float jr=1.0f, jg=0.55f, jb=0.60f;
        if (rhythm->last_judgement == ICX360_JUDGE_SICK) {
            label="SICK"; jr=0.35f; jg=0.95f; jb=1.0f;
        } else if (rhythm->last_judgement == ICX360_JUDGE_GOOD) {
            label="GOOD"; jr=0.45f; jg=1.0f; jb=0.55f;
        } else if (rhythm->last_judgement == ICX360_JUDGE_BAD) {
            label="BAD"; jr=1.0f; jg=0.75f; jb=0.30f;
        } else if (rhythm->last_judgement == ICX360_JUDGE_SHIT) {
            label="SHIT"; jr=0.85f; jg=0.45f; jb=0.25f;
        }
        float alpha = rhythm->judgement_timer_ms >= 200u ? 1.0f :
            (float)rhythm->judgement_timer_ms / 200.0f;
        draw_text(draw_pixel, context, label,
                  ((float)screen_width-24.0f*scale)/2.0f,
                  28.0f, scale, jr,jg,jb,alpha);
    }
}
