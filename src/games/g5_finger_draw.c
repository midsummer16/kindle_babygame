#include "games/game_interface.h"
#include "gfx_draw.h"
#include "hal_display.h"
#include "hal_input.h"
#include "assets/sprites_1bit.h"

#define BORDER_THICK    20
#define BRUSH_THICK     16
#define ERASER_X        932
#define ERASER_Y        1308
#define ERASER_SIZE     120
#define CLEAR_ARM_MS    2500U
#define CLEAR_MIN_GAP_MS 200U

static int s_prev_x = 0;
static int s_prev_y = 0;
static bool s_stroke_active = false;
static bool s_eraser_armed = false;
static uint64_t s_eraser_armed_ms = 0;

static void draw_eraser_button(bool armed) {
    uint8_t bg = armed ? COLOR_BLACK : COLOR_WHITE;
    uint8_t fg = armed ? COLOR_WHITE : COLOR_BLACK;
    gfx_fill_rounded_rect(ERASER_X, ERASER_Y, ERASER_SIZE, ERASER_SIZE, 16, bg);
    gfx_draw_rounded_rect(ERASER_X, ERASER_Y, ERASER_SIZE, ERASER_SIZE, 16, armed ? 8 : 5, COLOR_BLACK);
    /* Scale 1x 64x64 sprite centered inside 120x120 button */
    gfx_draw_sprite_1bit(&SPRITE_ERASER, ERASER_X + 28, ERASER_Y + 28, 1, false, fg, bg, true);
}

static bool in_eraser(int x, int y) {
    return (x >= ERASER_X && x < ERASER_X + ERASER_SIZE &&
            y >= ERASER_Y && y < ERASER_Y + ERASER_SIZE);
}

static void g5_init(void) {
    s_stroke_active = false;
    s_eraser_armed = false;
    s_eraser_armed_ms = 0;
}

static void g5_render(bool force_full_refresh) {
    (void)force_full_refresh;
    gfx_clear(COLOR_WHITE);
    gfx_draw_rect(0, 0, SCREEN_W, SCREEN_H, BORDER_THICK, COLOR_BLACK);
    draw_eraser_button(s_eraser_armed);
    hal_display_flush(REFRESH_FULL);
}

static void g5_on_drag(int x, int y, bool is_start) {
    uint64_t now_ms = hal_now_ms();

    if (is_start) {
        if (in_eraser(x, y)) {
            s_stroke_active = false;
            if (!s_eraser_armed || now_ms < s_eraser_armed_ms ||
                (now_ms - s_eraser_armed_ms) > CLEAR_ARM_MS) {
                s_eraser_armed = true;
                s_eraser_armed_ms = now_ms;
                draw_eraser_button(true);
                hal_display_flush_rect(ERASER_X, ERASER_Y, ERASER_SIZE, ERASER_SIZE, REFRESH_FAST);
            } else if ((now_ms - s_eraser_armed_ms) >= CLEAR_MIN_GAP_MS) {
                /* Confirmed double-tap on eraser -> full clear */
                s_eraser_armed = false;
                s_eraser_armed_ms = 0;
                g5_render(true);
            }
            return;
        }

        /* Starting a drawing stroke disarms the eraser */
        if (s_eraser_armed) {
            s_eraser_armed = false;
            draw_eraser_button(false);
            hal_display_flush_rect(ERASER_X, ERASER_Y, ERASER_SIZE, ERASER_SIZE, REFRESH_FAST);
        }

        s_stroke_active = true;
        s_prev_x = x;
        s_prev_y = y;

        /* Keep ink inside the 20px border */
        if (x > BORDER_THICK && x < SCREEN_W - BORDER_THICK &&
            y > BORDER_THICK && y < SCREEN_H - BORDER_THICK) {
            gfx_fill_circle(x, y, BRUSH_THICK / 2, COLOR_BLACK);
            int pad = BRUSH_THICK / 2 + 4;
            hal_display_flush_rect(x - pad, y - pad, pad * 2, pad * 2, REFRESH_FAST);
        }
        return;
    }

    if (!s_stroke_active) {
        return;
    }

    /* Draw continuous thick Bresenham stroke */
    int x0 = s_prev_x;
    int y0 = s_prev_y;
    int x1 = x;
    int y1 = y;
    s_prev_x = x1;
    s_prev_y = y1;

    gfx_draw_line_thick(x0, y0, x1, y1, BRUSH_THICK, COLOR_BLACK);
    /* Re-stamp border & eraser so strokes cannot erase UI frame */
    gfx_draw_rect(0, 0, SCREEN_W, SCREEN_H, BORDER_THICK, COLOR_BLACK);
    draw_eraser_button(false);

    int min_x = (x0 < x1 ? x0 : x1) - BRUSH_THICK;
    int min_y = (y0 < y1 ? y0 : y1) - BRUSH_THICK;
    int max_x = (x0 > x1 ? x0 : x1) + BRUSH_THICK;
    int max_y = (y0 > y1 ? y0 : y1) + BRUSH_THICK;
    hal_display_flush_rect(min_x, min_y, max_x - min_x + 1, max_y - min_y + 1, REFRESH_FAST);
}

static void g5_on_tap(int x, int y) {
    /* Also handle direct tap calls cleanly in tests */
    g5_on_drag(x, y, true);
}

static void g5_on_tick(uint64_t now_ms) {
    if (s_eraser_armed && now_ms >= s_eraser_armed_ms &&
        (now_ms - s_eraser_armed_ms) > CLEAR_ARM_MS) {
        s_eraser_armed = false;
        draw_eraser_button(false);
        hal_display_flush_rect(ERASER_X, ERASER_Y, ERASER_SIZE, ERASER_SIZE, REFRESH_FAST);
    }
}

GameModule g5_finger_draw = {
    .id = "g5_finger_draw",
    .name = "无尘粗线画板",
    .stage = 3,
    .needs_drag = true,
    .init = g5_init,
    .on_tap = g5_on_tap,
    .on_drag = g5_on_drag,
    .render = g5_render,
    .on_tick = g5_on_tick,
    .age_range = "12-18月龄",
    .short_desc = "手指滑动涂鸦",
    .intro = "无蓝光、无粉尘的电子涂鸦画板，用手指划动就能画出清晰的16像素粗黑线条。",
    .how_to_play = "1. 手指在画布内滑动自由涂鸦；连续点右下角橡皮擦2次才能清空（防误触）。\n2. 家长陪玩：引导画竖线、圆圈，或和宝宝接力涂鸦。"
};
