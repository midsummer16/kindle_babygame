#include "games/game_interface.h"
#include "gfx_draw.h"
#include "hal_display.h"
#include "hal_input.h"
#include "assets/sprites_1bit.h"

#define FRAME_BORDER     16
#define CANVAS_TOP       16
#define CANVAS_BOTTOM    1232
#define HORIZON_Y        1130
#define STAMP_SCALE      3
#define STAMP_SIZE       (64 * STAMP_SCALE) /* 192 */
#define TOOLBAR_Y        1264
#define BTN_W            156
#define BTN_H            152
#define BTN_GAP          14
#define BTN_START_X      33
#define STAMP_COUNT      5
#define CLEAR_ARM_MS     2500U
#define CLEAR_MIN_GAP_MS 200U

static const Sprite1Bit *k_stamps[STAMP_COUNT] = {
    &SPRITE_CAT,
    &SPRITE_DUCK,
    &SPRITE_CAR,
    &SPRITE_FLOWER,
    &SPRITE_HEART
};

static int s_selected = 0;
static bool s_eraser_armed = false;
static uint64_t s_eraser_armed_ms = 0;

static int btn_x(int idx) {
    return BTN_START_X + idx * (BTN_W + BTN_GAP);
}

static void draw_toolbar_btn(int idx) {
    int bx = btn_x(idx);
    bool is_eraser = (idx == STAMP_COUNT);
    bool active = is_eraser ? s_eraser_armed : (idx == s_selected);
    uint8_t bg = active ? COLOR_BLACK : COLOR_WHITE;
    uint8_t fg = active ? COLOR_WHITE : COLOR_BLACK;
    const Sprite1Bit *spr = is_eraser ? &SPRITE_ERASER : k_stamps[idx];

    gfx_fill_rounded_rect(bx, TOOLBAR_Y, BTN_W, BTN_H, 16, bg);
    gfx_draw_rounded_rect(bx, TOOLBAR_Y, BTN_W, BTN_H, 16, active ? 8 : 5, COLOR_BLACK);
    gfx_draw_sprite_1bit(spr, bx + (BTN_W - 128) / 2, TOOLBAR_Y + (BTN_H - 128) / 2,
                         2, false, fg, bg, true);
}

static void draw_toolbar(void) {
    gfx_fill_rect(0, CANVAS_BOTTOM, SCREEN_W, SCREEN_H - CANVAS_BOTTOM, COLOR_WHITE);
    gfx_fill_rect(0, CANVAS_BOTTOM, SCREEN_W, 8, COLOR_BLACK);
    for (int i = 0; i <= STAMP_COUNT; i++) {
        draw_toolbar_btn(i);
    }
}

static void draw_canvas_base(void) {
    gfx_clear(COLOR_WHITE);
    /* Bold canvas frame */
    gfx_draw_rect(0, 0, SCREEN_W, CANVAS_BOTTOM + 8, FRAME_BORDER, COLOR_BLACK);
    /* Subtle ground line for storytelling scenes */
    gfx_draw_dashed_line(FRAME_BORDER + 20, HORIZON_Y,
                         SCREEN_W - FRAME_BORDER - 20, HORIZON_Y,
                         6, 26, 22, COLOR_MID_GRAY);
    draw_toolbar();
}

static void g11_init(void) {
    s_selected = 0;
    s_eraser_armed = false;
    s_eraser_armed_ms = 0;
}

static void g11_render(bool force_full_refresh) {
    (void)force_full_refresh;
    draw_canvas_base();
    hal_display_flush(REFRESH_FULL);
}

static void g11_on_tap(int x, int y) {
    uint64_t now_ms = hal_now_ms();

    /* Check bottom toolbar first */
    if (y >= CANVAS_BOTTOM) {
        for (int i = 0; i <= STAMP_COUNT; i++) {
            int bx = btn_x(i);
            if (x >= bx && x < bx + BTN_W && y >= TOOLBAR_Y && y < TOOLBAR_Y + BTN_H) {
                if (i == STAMP_COUNT) {
                    if (!s_eraser_armed || now_ms < s_eraser_armed_ms ||
                        (now_ms - s_eraser_armed_ms) > CLEAR_ARM_MS) {
                        s_eraser_armed = true;
                        s_eraser_armed_ms = now_ms;
                        draw_toolbar_btn(STAMP_COUNT);
                        hal_display_flush_rect(bx, TOOLBAR_Y, BTN_W, BTN_H, REFRESH_FAST);
                    } else if ((now_ms - s_eraser_armed_ms) >= CLEAR_MIN_GAP_MS) {
                        s_eraser_armed = false;
                        s_eraser_armed_ms = 0;
                        g11_render(true);
                    }
                } else {
                    int old = s_selected;
                    s_selected = i;
                    s_eraser_armed = false;
                    draw_toolbar_btn(old);
                    draw_toolbar_btn(s_selected);
                    draw_toolbar_btn(STAMP_COUNT);
                    hal_display_flush_rect(0, CANVAS_BOTTOM, SCREEN_W, SCREEN_H - CANVAS_BOTTOM,
                                           REFRESH_FAST);
                }
                return;
            }
        }
        return;
    }

    /* Tapping canvas disarms eraser */
    if (s_eraser_armed) {
        s_eraser_armed = false;
        draw_toolbar_btn(STAMP_COUNT);
        hal_display_flush_rect(btn_x(STAMP_COUNT), TOOLBAR_Y, BTN_W, BTN_H, REFRESH_FAST);
    }

    /* Stamp selected sprite centered at (x, y), clamped inside canvas frame */
    int sx = x - STAMP_SIZE / 2;
    int sy = y - STAMP_SIZE / 2;
    int min_x = FRAME_BORDER + 6;
    int max_x = SCREEN_W - FRAME_BORDER - 6 - STAMP_SIZE;
    int min_y = CANVAS_TOP + 6;
    int max_y = CANVAS_BOTTOM - 12 - STAMP_SIZE;
    if (sx < min_x) sx = min_x;
    if (sx > max_x) sx = max_x;
    if (sy < min_y) sy = min_y;
    if (sy > max_y) sy = max_y;

    gfx_draw_sprite_1bit(k_stamps[s_selected], sx, sy, STAMP_SCALE, false,
                         COLOR_BLACK, COLOR_WHITE, true);
    hal_display_flush_rect(sx - 2, sy - 2, STAMP_SIZE + 4, STAMP_SIZE + 4, REFRESH_FAST);
}

static void g11_on_tick(uint64_t now_ms) {
    if (s_eraser_armed && now_ms >= s_eraser_armed_ms &&
        (now_ms - s_eraser_armed_ms) > CLEAR_ARM_MS) {
        s_eraser_armed = false;
        draw_toolbar_btn(STAMP_COUNT);
        hal_display_flush_rect(btn_x(STAMP_COUNT), TOOLBAR_Y, BTN_W, BTN_H, REFRESH_FAST);
    }
}

static void g11_on_drag(int x, int y, bool is_start) {
    (void)x;
    (void)y;
    (void)is_start;
}

GameModule g11_sticker_stamp = {
    .id = "g11_sticker_stamp",
    .name = "盖章贴纸本",
    .stage = 3,
    .needs_drag = false,
    .init = g11_init,
    .on_tap = g11_on_tap,
    .on_drag = g11_on_drag,
    .render = g11_render,
    .on_tick = g11_on_tick,
    .age_range = "12-18月龄",
    .short_desc = "印章创作场景画",
    .intro = "比自由画板门槛更低、成就感满满，选好底部印章即可在画布上盖出可爱图案。",
    .how_to_play = "1. 点底部5个印章切换（小猫/小鸭/汽车/小花/爱心），点画纸任意位置盖章；连点橡皮擦2次清空。\n2. 家长陪玩：一起编故事「小猫开车去花丛玩啦！」。"
};
