#include "gfx_draw.h"
#include "hal_display.h"
#include "assets/font_simple.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

static inline void put_px_raw(uint8_t *buf, int x, int y, uint8_t color) {
    if ((unsigned)x < (unsigned)SCREEN_W && (unsigned)y < (unsigned)SCREEN_H) {
        buf[y * SCREEN_W + x] = color;
    }
}

void gfx_clear(uint8_t color) {
    memset(hal_display_canvas(), color, (size_t)SCREEN_W * (size_t)SCREEN_H);
}

void gfx_put_pixel(int x, int y, uint8_t color) {
    put_px_raw(hal_display_canvas(), x, y, color);
}

void gfx_fill_rect(int x, int y, int w, int h, uint8_t color) {
    if (w <= 0 || h <= 0) {
        return;
    }
    int x0 = x < 0 ? 0 : x;
    int y0 = y < 0 ? 0 : y;
    int x1 = x + w;
    int y1 = y + h;
    if (x1 > SCREEN_W) {
        x1 = SCREEN_W;
    }
    if (y1 > SCREEN_H) {
        y1 = SCREEN_H;
    }
    if (x0 >= x1 || y0 >= y1) {
        return;
    }
    uint8_t *buf = hal_display_canvas();
    size_t span = (size_t)(x1 - x0);
    for (int py = y0; py < y1; py++) {
        memset(buf + py * SCREEN_W + x0, color, span);
    }
}

void gfx_draw_rect(int x, int y, int w, int h, int thickness, uint8_t color) {
    if (w <= 0 || h <= 0 || thickness <= 0) {
        return;
    }
    if (thickness * 2 >= w || thickness * 2 >= h) {
        gfx_fill_rect(x, y, w, h, color);
        return;
    }
    gfx_fill_rect(x, y, w, thickness, color);
    gfx_fill_rect(x, y + h - thickness, w, thickness, color);
    gfx_fill_rect(x, y + thickness, thickness, h - 2 * thickness, color);
    gfx_fill_rect(x + w - thickness, y + thickness, thickness, h - 2 * thickness, color);
}

void gfx_fill_rounded_rect(int x, int y, int w, int h, int radius, uint8_t color) {
    if (w <= 0 || h <= 0) {
        return;
    }
    if (radius <= 0) {
        gfx_fill_rect(x, y, w, h, color);
        return;
    }
    if (radius * 2 > w) {
        radius = w / 2;
    }
    if (radius * 2 > h) {
        radius = h / 2;
    }
    /* Center and side bands */
    gfx_fill_rect(x + radius, y, w - 2 * radius, h, color);
    gfx_fill_rect(x, y + radius, radius, h - 2 * radius, color);
    gfx_fill_rect(x + w - radius, y + radius, radius, h - 2 * radius, color);

    int r2 = radius * radius;
    uint8_t *buf = hal_display_canvas();
    for (int dy = 0; dy < radius; dy++) {
        int y_top = y + radius - 1 - dy;
        int y_bot = y + h - radius + dy;
        int dx = 0;
        while ((dx + 1) * (dx + 1) + dy * dy <= r2) {
            dx++;
        }
        int left_x0 = x + radius - 1 - dx;
        int left_x1 = x + radius - 1;
        int right_x0 = x + w - radius;
        int right_x1 = x + w - radius + dx;
        for (int px = left_x0; px <= left_x1; px++) {
            put_px_raw(buf, px, y_top, color);
            put_px_raw(buf, px, y_bot, color);
        }
        for (int px = right_x0; px <= right_x1; px++) {
            put_px_raw(buf, px, y_top, color);
            put_px_raw(buf, px, y_bot, color);
        }
    }
}

void gfx_draw_rounded_rect(int x, int y, int w, int h, int radius, int thickness, uint8_t color) {
    if (w <= 0 || h <= 0 || thickness <= 0) {
        return;
    }
    if (radius <= 0) {
        gfx_draw_rect(x, y, w, h, thickness, color);
        return;
    }
    if (radius * 2 > w) {
        radius = w / 2;
    }
    if (radius * 2 > h) {
        radius = h / 2;
    }
    int inner_r = radius - thickness;
    if (inner_r < 0) {
        inner_r = 0;
    }
    int inner_x = x + thickness;
    int inner_y = y + thickness;
    int inner_w = w - 2 * thickness;
    int inner_h = h - 2 * thickness;
    if (inner_w <= 0 || inner_h <= 0) {
        gfx_fill_rounded_rect(x, y, w, h, radius, color);
        return;
    }

    int y0 = y < 0 ? 0 : y;
    int y1 = y + h > SCREEN_H ? SCREEN_H : y + h;
    int x0 = x < 0 ? 0 : x;
    int x1 = x + w > SCREEN_W ? SCREEN_W : x + w;
    uint8_t *buf = hal_display_canvas();
    int r_out2 = radius * radius;
    int r_in2 = inner_r * inner_r;

    for (int py = y0; py < y1; py++) {
        for (int px = x0; px < x1; px++) {
            /* Check outside outer rounded rect */
            int ox = 0;
            int oy = 0;
            if (px < x + radius) {
                ox = (x + radius) - px;
            } else if (px >= x + w - radius) {
                ox = px - (x + w - radius - 1);
            }
            if (py < y + radius) {
                oy = (y + radius) - py;
            } else if (py >= y + h - radius) {
                oy = py - (y + h - radius - 1);
            }
            if (ox > 0 && oy > 0 && ox * ox + oy * oy > r_out2) {
                continue;
            }
            /* Check inside inner rounded rect */
            if (px >= inner_x && px < inner_x + inner_w &&
                py >= inner_y && py < inner_y + inner_h) {
                int ix = 0;
                int iy = 0;
                if (inner_r > 0) {
                    if (px < inner_x + inner_r) {
                        ix = (inner_x + inner_r) - px;
                    } else if (px >= inner_x + inner_w - inner_r) {
                        ix = px - (inner_x + inner_w - inner_r - 1);
                    }
                    if (py < inner_y + inner_r) {
                        iy = (inner_y + inner_r) - py;
                    } else if (py >= inner_y + inner_h - inner_r) {
                        iy = py - (inner_y + inner_h - inner_r - 1);
                    }
                    if (ix == 0 || iy == 0 || ix * ix + iy * iy <= r_in2) {
                        continue;
                    }
                } else {
                    continue;
                }
            }
            buf[py * SCREEN_W + px] = color;
        }
    }
}

void gfx_fill_circle(int cx, int cy, int r, uint8_t color) {
    if (r < 0) {
        return;
    }
    if (r == 0) {
        gfx_put_pixel(cx, cy, color);
        return;
    }
    int y0 = cy - r;
    int y1 = cy + r;
    if (y0 < 0) {
        y0 = 0;
    }
    if (y1 >= SCREEN_H) {
        y1 = SCREEN_H - 1;
    }
    int r2 = r * r;
    uint8_t *buf = hal_display_canvas();
    for (int py = y0; py <= y1; py++) {
        int dy = py - cy;
        int rem = r2 - dy * dy;
        int dx = (int)sqrt((double)rem);
        int x0 = cx - dx;
        int x1 = cx + dx;
        if (x0 < 0) {
            x0 = 0;
        }
        if (x1 >= SCREEN_W) {
            x1 = SCREEN_W - 1;
        }
        if (x0 <= x1) {
            memset(buf + py * SCREEN_W + x0, color, (size_t)(x1 - x0 + 1));
        }
    }
}

void gfx_draw_circle(int cx, int cy, int r, int thickness, uint8_t color) {
    if (r <= 0 || thickness <= 0) {
        return;
    }
    int r_in = r - thickness;
    if (r_in < 0) {
        gfx_fill_circle(cx, cy, r, color);
        return;
    }
    int y0 = cy - r;
    int y1 = cy + r;
    if (y0 < 0) {
        y0 = 0;
    }
    if (y1 >= SCREEN_H) {
        y1 = SCREEN_H - 1;
    }
    int r_out2 = r * r;
    int r_in2 = r_in * r_in;
    uint8_t *buf = hal_display_canvas();
    for (int py = y0; py <= y1; py++) {
        int dy = py - cy;
        int dy2 = dy * dy;
        if (dy2 > r_out2) {
            continue;
        }
        int dx_out = (int)sqrt((double)(r_out2 - dy2));
        if (dy2 >= r_in2) {
            int x0 = cx - dx_out;
            int x1 = cx + dx_out;
            if (x0 < 0) x0 = 0;
            if (x1 >= SCREEN_W) x1 = SCREEN_W - 1;
            if (x0 <= x1) {
                memset(buf + py * SCREEN_W + x0, color, (size_t)(x1 - x0 + 1));
            }
        } else {
            int dx_in = (int)sqrt((double)(r_in2 - dy2));
            int lx0 = cx - dx_out;
            int lx1 = cx - dx_in;
            if (lx0 < 0) lx0 = 0;
            if (lx1 >= SCREEN_W) lx1 = SCREEN_W - 1;
            if (lx0 <= lx1) {
                memset(buf + py * SCREEN_W + lx0, color, (size_t)(lx1 - lx0 + 1));
            }
            int rx0 = cx + dx_in;
            int rx1 = cx + dx_out;
            if (rx0 < 0) rx0 = 0;
            if (rx1 >= SCREEN_W) rx1 = SCREEN_W - 1;
            if (rx0 <= rx1) {
                memset(buf + py * SCREEN_W + rx0, color, (size_t)(rx1 - rx0 + 1));
            }
        }
    }
}

void gfx_draw_line_thick(int x0, int y0, int x1, int y1, int thickness, uint8_t color) {
    if (thickness <= 0) {
        return;
    }
    int r = thickness / 2;
    int dx = abs(x1 - x0);
    int dy = -abs(y1 - y0);
    int sx = x0 < x1 ? 1 : -1;
    int sy = y0 < y1 ? 1 : -1;
    int err = dx + dy;
    for (;;) {
        if (r > 0) {
            gfx_fill_circle(x0, y0, r, color);
        } else {
            gfx_put_pixel(x0, y0, color);
        }
        if (x0 == x1 && y0 == y1) {
            break;
        }
        int e2 = 2 * err;
        if (e2 >= dy) {
            err += dy;
            x0 += sx;
        }
        if (e2 <= dx) {
            err += dx;
            y0 += sy;
        }
    }
}

void gfx_draw_dashed_line(int x0, int y0, int x1, int y1, int thickness,
                          int dash_len, int gap_len, uint8_t color) {
    if (thickness <= 0 || dash_len <= 0) {
        return;
    }
    if (gap_len < 0) {
        gap_len = 0;
    }
    int r = thickness / 2;
    int dx = abs(x1 - x0);
    int dy = -abs(y1 - y0);
    int sx = x0 < x1 ? 1 : -1;
    int sy = y0 < y1 ? 1 : -1;
    int err = dx + dy;
    int period = dash_len + gap_len;
    int step = 0;
    for (;;) {
        if ((step % period) < dash_len) {
            if (r > 0) {
                gfx_fill_circle(x0, y0, r, color);
            } else {
                gfx_put_pixel(x0, y0, color);
            }
        }
        if (x0 == x1 && y0 == y1) {
            break;
        }
        int e2 = 2 * err;
        if (e2 >= dy) {
            err += dy;
            x0 += sx;
        }
        if (e2 <= dx) {
            err += dx;
            y0 += sy;
        }
        step++;
    }
}

static void fill_polygon(const int *xs, const int *ys, int n, uint8_t color) {
    if (n < 3) {
        return;
    }
    int min_y = ys[0];
    int max_y = ys[0];
    for (int i = 1; i < n; i++) {
        if (ys[i] < min_y) min_y = ys[i];
        if (ys[i] > max_y) max_y = ys[i];
    }
    if (min_y < 0) min_y = 0;
    if (max_y >= SCREEN_H) max_y = SCREEN_H - 1;

    uint8_t *buf = hal_display_canvas();
    int inter[32];
    for (int py = min_y; py <= max_y; py++) {
        int count = 0;
        for (int i = 0, j = n - 1; i < n; j = i++) {
            int yi = ys[i];
            int yj = ys[j];
            if ((yi <= py && yj > py) || (yj <= py && yi > py)) {
                double x = (double)xs[i] +
                           (double)(py - yi) * (double)(xs[j] - xs[i]) / (double)(yj - yi);
                if (count < 32) {
                    inter[count++] = (int)(x + 0.5);
                }
            }
        }
        /* Insertion sort */
        for (int i = 1; i < count; i++) {
            int key = inter[i];
            int k = i - 1;
            while (k >= 0 && inter[k] > key) {
                inter[k + 1] = inter[k];
                k--;
            }
            inter[k + 1] = key;
        }
        for (int i = 0; i + 1 < count; i += 2) {
            int x0 = inter[i];
            int x1 = inter[i + 1];
            if (x0 < 0) x0 = 0;
            if (x1 >= SCREEN_W) x1 = SCREEN_W - 1;
            if (x0 <= x1) {
                memset(buf + py * SCREEN_W + x0, color, (size_t)(x1 - x0 + 1));
            }
        }
    }
}

void gfx_fill_triangle(int x0, int y0, int x1, int y1, int x2, int y2, uint8_t color) {
    int xs[3] = { x0, x1, x2 };
    int ys[3] = { y0, y1, y2 };
    fill_polygon(xs, ys, 3, color);
}

void gfx_fill_star(int cx, int cy, int outer_r, int inner_r, uint8_t color) {
    if (outer_r <= 0 || inner_r <= 0) {
        return;
    }
    int xs[10];
    int ys[10];
    for (int i = 0; i < 10; i++) {
        double angle = -M_PI / 2.0 + (double)i * (M_PI / 5.0);
        int r = (i % 2 == 0) ? outer_r : inner_r;
        xs[i] = cx + (int)lround((double)r * cos(angle));
        ys[i] = cy + (int)lround((double)r * sin(angle));
    }
    fill_polygon(xs, ys, 10, color);
}

void gfx_draw_smiley(int cx, int cy, int r, uint8_t fg, uint8_t bg) {
    if (r <= 4) {
        return;
    }
    gfx_fill_circle(cx, cy, r, fg);
    int eye_r = r / 8;
    if (eye_r < 3) eye_r = 3;
    int eye_dx = r * 35 / 100;
    int eye_dy = r * 24 / 100;
    gfx_fill_circle(cx - eye_dx, cy - eye_dy, eye_r, bg);
    gfx_fill_circle(cx + eye_dx, cy - eye_dy, eye_r, bg);

    int mouth_r = r * 52 / 100;
    int mouth_cy = cy + r * 6 / 100;
    int thick = r / 8;
    if (thick < 4) thick = 4;
    const int steps = 24;
    int prev_x = 0, prev_y = 0;
    for (int i = 0; i <= steps; i++) {
        double deg = 28.0 + (124.0 * (double)i / (double)steps);
        double rad = deg * M_PI / 180.0;
        int px = cx + (int)lround((double)mouth_r * cos(rad));
        int py = mouth_cy + (int)lround((double)mouth_r * sin(rad));
        if (i > 0) {
            gfx_draw_line_thick(prev_x, prev_y, px, py, thick, bg);
        }
        prev_x = px;
        prev_y = py;
    }
}

void gfx_draw_crescent_moon(int cx, int cy, int r, uint8_t fg, uint8_t bg) {
    if (r <= 2) {
        return;
    }
    gfx_fill_circle(cx, cy, r, fg);
    int cut_r = (r * 82) / 100;
    gfx_fill_circle(cx - (r * 36) / 100, cy - (r * 18) / 100, cut_r, bg);
}

void gfx_invert_rect(int x, int y, int w, int h) {
    if (w <= 0 || h <= 0) {
        return;
    }
    int x0 = x < 0 ? 0 : x;
    int y0 = y < 0 ? 0 : y;
    int x1 = x + w > SCREEN_W ? SCREEN_W : x + w;
    int y1 = y + h > SCREEN_H ? SCREEN_H : y + h;
    if (x0 >= x1 || y0 >= y1) {
        return;
    }
    uint8_t *buf = hal_display_canvas();
    for (int py = y0; py < y1; py++) {
        uint8_t *row = buf + py * SCREEN_W;
        for (int px = x0; px < x1; px++) {
            row[px] = (uint8_t)(0xFFU - row[px]);
        }
    }
}

void gfx_draw_sprite_1bit(const Sprite1Bit *spr, int x, int y, int scale,
                          bool flip_x, uint8_t fg, uint8_t bg, bool transparent_bg) {
    if (!spr || !spr->bitmap || scale <= 0) {
        return;
    }
    int bytes_per_row = (spr->width + 7) / 8;
    for (int sy = 0; sy < spr->height; sy++) {
        const uint8_t *row = spr->bitmap + sy * bytes_per_row;
        for (int sx = 0; sx < spr->width; sx++) {
            int src_x = flip_x ? (spr->width - 1 - sx) : sx;
            uint8_t byte = row[src_x >> 3];
            bool set = (byte & (uint8_t)(0x80U >> (src_x & 7))) != 0;
            if (set) {
                gfx_fill_rect(x + sx * scale, y + sy * scale, scale, scale, fg);
            } else if (!transparent_bg) {
                gfx_fill_rect(x + sx * scale, y + sy * scale, scale, scale, bg);
            }
        }
    }
}

static uint32_t utf8_next(const char **p) {
    const unsigned char *s = (const unsigned char *)(*p);
    if (!*s) {
        return 0;
    }
    if (s[0] < 0x80) {
        *p += 1;
        return s[0];
    } else if ((s[0] & 0xE0) == 0xC0 && s[1] != 0) {
        uint32_t cp = ((uint32_t)(s[0] & 0x1F) << 6) | (uint32_t)(s[1] & 0x3F);
        *p += 2;
        return cp;
    } else if ((s[0] & 0xF0) == 0xE0 && s[1] != 0 && s[2] != 0) {
        uint32_t cp = ((uint32_t)(s[0] & 0x0F) << 12) |
                      ((uint32_t)(s[1] & 0x3F) << 6) |
                      (uint32_t)(s[2] & 0x3F);
        *p += 3;
        return cp;
    } else if ((s[0] & 0xF8) == 0xF0 && s[1] != 0 && s[2] != 0 && s[3] != 0) {
        uint32_t cp = ((uint32_t)(s[0] & 0x07) << 18) |
                      ((uint32_t)(s[1] & 0x3F) << 12) |
                      ((uint32_t)(s[2] & 0x3F) << 6) |
                      (uint32_t)(s[3] & 0x3F);
        *p += 4;
        return cp;
    }
    *p += 1;
    return '?';
}

static const FontGlyph24 *find_cjk_glyph(uint32_t cp) {
    int lo = 0;
    int hi = FONT_CJK_COUNT - 1;
    while (lo <= hi) {
        int mid = lo + (hi - lo) / 2;
        uint32_t mcp = k_cjk_glyphs[mid].codepoint;
        if (mcp == cp) {
            return &k_cjk_glyphs[mid];
        } else if (mcp < cp) {
            lo = mid + 1;
        } else {
            hi = mid - 1;
        }
    }
    return NULL;
}

static void draw_glyph_rows(int x, int y, const uint8_t *rows, int gw, int gh,
                            int bytes_per_row, int scale, uint8_t fg) {
    for (int gy = 0; gy < gh; gy++) {
        const uint8_t *row = rows + gy * bytes_per_row;
        for (int gx = 0; gx < gw; gx++) {
            if (row[gx >> 3] & (uint8_t)(0x80U >> (gx & 7))) {
                gfx_fill_rect(x + gx * scale, y + gy * scale, scale, scale, fg);
            }
        }
    }
}

int gfx_measure_text_utf8(const char *utf8, int scale) {
    if (!utf8 || scale <= 0) {
        return 0;
    }
    int width = 0;
    const char *p = utf8;
    uint32_t cp;
    while ((cp = utf8_next(&p)) != 0) {
        if (cp < 0x80) {
            width += FONT_ASCII_W * scale;
        } else {
            width += FONT_CJK_W * scale;
        }
    }
    return width;
}

void gfx_draw_text_utf8(int x, int y, const char *utf8, int scale, uint8_t fg) {
    if (!utf8 || scale <= 0) {
        return;
    }
    int cur_x = x;
    const char *p = utf8;
    uint32_t cp;
    while ((cp = utf8_next(&p)) != 0) {
        if (cp >= 0x20 && cp <= 0x7E) {
            draw_glyph_rows(cur_x, y, k_ascii_font_12x24[cp - 0x20],
                            FONT_ASCII_W, FONT_ASCII_H, 2, scale, fg);
            cur_x += FONT_ASCII_W * scale;
        } else if (cp < 0x80) {
            cur_x += FONT_ASCII_W * scale;
        } else {
            const FontGlyph24 *g = find_cjk_glyph(cp);
            if (g) {
                draw_glyph_rows(cur_x, y, g->rows, FONT_CJK_W, FONT_CJK_H, 3, scale, fg);
            } else {
                /* Fallback hollow box for missing glyphs */
                gfx_draw_rect(cur_x + 2 * scale, y + 2 * scale,
                              (FONT_CJK_W - 4) * scale, (FONT_CJK_H - 4) * scale,
                              scale > 1 ? scale : 1, fg);
            }
            cur_x += FONT_CJK_W * scale;
        }
    }
}

void gfx_draw_text_centered(int rect_x, int rect_y, int rect_w, int rect_h,
                            const char *utf8, int scale, uint8_t fg) {
    int tw = gfx_measure_text_utf8(utf8, scale);
    int th = FONT_CJK_H * scale;
    int tx = rect_x + (rect_w - tw) / 2;
    int ty = rect_y + (rect_h - th) / 2;
    gfx_draw_text_utf8(tx, ty, utf8, scale, fg);
}

void gfx_draw_text_multiline(int x, int y, int max_w, int line_h,
                             const char *utf8, int scale, uint8_t fg) {
    if (!utf8 || scale <= 0 || max_w <= 0) {
        return;
    }
    int cur_x = x;
    int cur_y = y;
    const char *p = utf8;
    uint32_t cp;
    while ((cp = utf8_next(&p)) != 0) {
        if (cp == '\n') {
            cur_x = x;
            cur_y += line_h;
            continue;
        }
        int gw = (cp < 0x80) ? (FONT_ASCII_W * scale) : (FONT_CJK_W * scale);
        if (cur_x > x && (cur_x - x + gw) > max_w) {
            cur_x = x;
            cur_y += line_h;
        }
        if (cp >= 0x20 && cp <= 0x7E) {
            draw_glyph_rows(cur_x, cur_y, k_ascii_font_12x24[cp - 0x20],
                            FONT_ASCII_W, FONT_ASCII_H, 2, scale, fg);
        } else if (cp >= 0x80) {
            const FontGlyph24 *g = find_cjk_glyph(cp);
            if (g) {
                draw_glyph_rows(cur_x, cur_y, g->rows, FONT_CJK_W, FONT_CJK_H, 3, scale, fg);
            } else {
                gfx_draw_rect(cur_x + 2 * scale, cur_y + 2 * scale,
                              (FONT_CJK_W - 4) * scale, (FONT_CJK_H - 4) * scale,
                              scale > 1 ? scale : 1, fg);
            }
        }
        cur_x += gw;
    }
}
