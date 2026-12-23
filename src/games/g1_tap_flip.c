#include "games/game_interface.h"
#include "gfx_draw.h"
#include "hal_display.h"
#include "assets/sprites_1bit.h"

/* Built-in 8 high-contrast patterns for Stage 1: Tap & Flip */
static int s_pattern_idx = 0;
static bool s_inverted = false;
static int s_tap_count = 0;

static void draw_checkerboard(uint8_t fg, uint8_t bg) {
    int size = 880;
    int cell = size / 4;
    int ox = (SCREEN_W - size) / 2;
    int oy = (SCREEN_H - size) / 2;
    gfx_draw_rect(ox - 12, oy - 12, size + 24, size + 24, 12, fg);
    for (int r = 0; r < 4; r++) {
        for (int c = 0; c < 4; c++) {
            uint8_t col = ((r + c) % 2 == 0) ? fg : bg;
            gfx_fill_rect(ox + c * cell, oy + r * cell, cell, cell, col);
        }
    }
}

static void draw_bullseye(uint8_t fg, uint8_t bg) {
    int cx = SCREEN_W / 2;
    int cy = SCREEN_H / 2;
    const int radii[6] = { 460, 380, 300, 220, 140, 65 };
    for (int i = 0; i < 6; i++) {
        gfx_fill_circle(cx, cy, radii[i], (i % 2 == 0) ? fg : bg);
    }
}

static void g1_init(void) {
    s_pattern_idx = 0;
    s_inverted = false;
    s_tap_count = 0;
}

static void g1_render(bool force_full_refresh) {
    uint8_t bg = s_inverted ? COLOR_BLACK : COLOR_WHITE;
    uint8_t fg = s_inverted ? COLOR_WHITE : COLOR_BLACK;
    gfx_clear(bg);

    int cx = SCREEN_W / 2;
    int cy = SCREEN_H / 2;

    switch (s_pattern_idx % 8) {
        case 0:
            draw_bullseye(fg, bg);
            break;
        case 1:
            draw_checkerboard(fg, bg);
            break;
        case 2:
            gfx_draw_sprite_1bit(&SPRITE_SUN, cx - 384, cy - 384, 12, false, fg, bg, true);
            break;
        case 3:
            gfx_draw_crescent_moon(cx + 30, cy, 380, fg, bg);
            gfx_fill_star(cx - 210, cy - 230, 88, 36, fg);
            gfx_fill_star(cx - 100, cy - 110, 56, 22, fg);
            break;
        case 4:
            gfx_draw_sprite_1bit(&SPRITE_CAT, cx - 384, cy - 384, 12, false, fg, bg, true);
            break;
        case 5:
            gfx_draw_sprite_1bit(&SPRITE_WHALE, cx - 384, cy - 384, 12, false, fg, bg, true);
            break;
        case 6:
            gfx_fill_star(cx, cy, 440, 180, fg);
            gfx_fill_star(cx, cy, 190, 78, bg);
            break;
        case 7:
        default:
            gfx_draw_smiley(cx, cy, 390, fg, bg);
            break;
    }

    if (force_full_refresh || (s_tap_count > 0 && (s_tap_count % 8) == 0)) {
        hal_display_flush(REFRESH_FULL);
    } else {
        hal_display_flush(REFRESH_FAST);
    }
}

static void g1_on_tap(int x, int y) {
    (void)x;
    (void)y;
    s_inverted = !s_inverted;
    s_pattern_idx = (s_pattern_idx + 1) % 8;
    s_tap_count++;
    g1_render(false);
}

static void g1_on_drag(int x, int y, bool is_start) {
    (void)x;
    (void)y;
    (void)is_start;
}

GameModule g1_tap_flip = {
    .id = "g1_tap_flip",
    .name = "黑白拍拍变",
    .stage = 1,
    .needs_drag = false,
    .init = g1_init,
    .on_tap = g1_on_tap,
    .on_drag = g1_on_drag,
    .render = g1_render,
    .on_tick = 0,
    .age_range = "6-9月龄",
    .short_desc = "反色视觉刺激",
    .intro = "超高黑白对比度的大图形，帮助宝宝追视并建立「拍一下就会变」的因果认知。",
    .how_to_play = "1. 宝宝拍打屏幕任意位置，画面立即黑白反色并切换下一张大图（共8套循环）。\n2. 家长陪玩：每拍一下说「哇，变啦！小猫/太阳/月亮出来啦」。"
};
