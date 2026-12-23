#ifndef BABYGAME_GFX_DRAW_H
#define BABYGAME_GFX_DRAW_H

#include <stdbool.h>
#include <stdint.h>
#include "assets/sprites_1bit.h"

void gfx_clear(uint8_t color);
void gfx_put_pixel(int x, int y, uint8_t color);
void gfx_fill_rect(int x, int y, int w, int h, uint8_t color);
void gfx_draw_rect(int x, int y, int w, int h, int thickness, uint8_t color);
void gfx_fill_rounded_rect(int x, int y, int w, int h, int radius, uint8_t color);
void gfx_draw_rounded_rect(int x, int y, int w, int h, int radius, int thickness, uint8_t color);
void gfx_fill_circle(int cx, int cy, int r, uint8_t color);
void gfx_draw_circle(int cx, int cy, int r, int thickness, uint8_t color);
void gfx_draw_line_thick(int x0, int y0, int x1, int y1, int thickness, uint8_t color);
void gfx_draw_dashed_line(int x0, int y0, int x1, int y1, int thickness,
                          int dash_len, int gap_len, uint8_t color);
void gfx_fill_triangle(int x0, int y0, int x1, int y1, int x2, int y2, uint8_t color);
void gfx_fill_star(int cx, int cy, int outer_r, int inner_r, uint8_t color);
void gfx_draw_smiley(int cx, int cy, int r, uint8_t fg, uint8_t bg);
void gfx_draw_crescent_moon(int cx, int cy, int r, uint8_t fg, uint8_t bg);
void gfx_invert_rect(int x, int y, int w, int h);
void gfx_draw_sprite_1bit(const Sprite1Bit *spr, int x, int y, int scale,
                          bool flip_x, uint8_t fg, uint8_t bg, bool transparent_bg);

int gfx_measure_text_utf8(const char *utf8, int scale);
void gfx_draw_text_utf8(int x, int y, const char *utf8, int scale, uint8_t fg);
void gfx_draw_text_centered(int rect_x, int rect_y, int rect_w, int rect_h,
                            const char *utf8, int scale, uint8_t fg);
void gfx_draw_text_multiline(int x, int y, int max_w, int line_h,
                             const char *utf8, int scale, uint8_t fg);

#endif /* BABYGAME_GFX_DRAW_H */
