#include "games/game_interface.h"
#include "gfx_draw.h"
#include "hal_display.h"
#include "hal_input.h"
#include "assets/sprites_1bit.h"

#define DOOR_W 460
#define DOOR_H 620
#define DOOR_COL0_X 50
#define DOOR_COL1_X 562
#define DOOR_ROW0_Y 68
#define DOOR_ROW1_Y 760
#define RESET_DELAY_MS 1500U
#define BLINK_MS 180U

static const Sprite1Bit *k_friends[4] = {
    &SPRITE_CAT,
    &SPRITE_DOG,
    &SPRITE_DUCK,
    &SPRITE_CAR
};

static int s_order[4] = { 0, 1, 2, 3 };
static bool s_open[4] = { false, false, false, false };
static bool s_blink[4] = { false, false, false, false };
static uint64_t s_blink_end_ms[4] = { 0, 0, 0, 0 };
static bool s_all_open_waiting = false;
static uint64_t s_reset_at_ms = 0;

static void door_rect(int idx, int *x, int *y, int *w, int *h) {
    *x = (idx & 1) ? DOOR_COL1_X : DOOR_COL0_X;
    *y = (idx >= 2) ? DOOR_ROW1_Y : DOOR_ROW0_Y;
    *w = DOOR_W;
    *h = DOOR_H;
}

static void shuffle_doors(void) {
    for (int i = 0; i < 4; i++) {
        s_order[i] = i;
        s_open[i] = false;
        s_blink[i] = false;
        s_blink_end_ms[i] = 0;
    }
    for (int i = 3; i > 0; i--) {
        int j = game_rand_range(0, i + 1);
        int tmp = s_order[i];
        s_order[i] = s_order[j];
        s_order[j] = tmp;
    }
    s_all_open_waiting = false;
    s_reset_at_ms = 0;
}

static void draw_door(int idx) {
    int x, y, w, h;
    door_rect(idx, &x, &y, &w, &h);

    if (!s_open[idx]) {
        /* Closed wooden door with bold panels and round doorknob */
        gfx_fill_rounded_rect(x, y, w, h, 24, COLOR_LIGHT_GRAY);
        gfx_draw_rounded_rect(x, y, w, h, 24, 18, COLOR_BLACK);
        /* Top and bottom inset door panels */
        gfx_fill_rounded_rect(x + 56, y + 54, w - 112, 224, 16, COLOR_WHITE);
        gfx_draw_rounded_rect(x + 56, y + 54, w - 112, 224, 16, 12, COLOR_BLACK);
        gfx_fill_rounded_rect(x + 56, y + 340, w - 112, 224, 16, COLOR_WHITE);
        gfx_draw_rounded_rect(x + 56, y + 340, w - 112, 224, 16, 12, COLOR_BLACK);
        /* Big friendly doorknob */
        int knob_x = (idx & 1) ? (x + 48) : (x + w - 48);
        int knob_y = y + h / 2;
        gfx_fill_circle(knob_x, knob_y, 28, COLOR_BLACK);
        gfx_fill_circle(knob_x - 6, knob_y - 6, 8, COLOR_WHITE);
    } else {
        /* Open doorway revealing cute friend sprite */
        uint8_t bg = s_blink[idx] ? COLOR_BLACK : COLOR_WHITE;
        uint8_t fg = s_blink[idx] ? COLOR_WHITE : COLOR_BLACK;
        gfx_fill_rounded_rect(x, y, w, h, 24, bg);
        gfx_draw_rounded_rect(x, y, w, h, 24, 18, COLOR_BLACK);
        /* Draw sprite scaled 6x (384x384) centered inside door */
        int sx = x + (w - 384) / 2;
        int sy = y + (h - 384) / 2;
        gfx_draw_sprite_1bit(k_friends[s_order[idx]], sx, sy, 6, false, fg, bg, true);
    }
}

static void g3_init(void) {
    shuffle_doors();
}

static void g3_render(bool force_full_refresh) {
    gfx_clear(COLOR_WHITE);
    for (int i = 0; i < 4; i++) {
        draw_door(i);
    }
    hal_display_flush(force_full_refresh ? REFRESH_FULL : REFRESH_PARTIAL);
}

static void g3_on_tap(int tx, int ty) {
    if (s_all_open_waiting) {
        shuffle_doors();
        g3_render(true);
        return;
    }

    int hit = -1;
    for (int i = 0; i < 4; i++) {
        int x, y, w, h;
        door_rect(i, &x, &y, &w, &h);
        if (tx >= x && tx < x + w && ty >= y && ty < y + h) {
            hit = i;
            break;
        }
    }
    if (hit < 0) {
        return;
    }

    int x, y, w, h;
    door_rect(hit, &x, &y, &w, &h);

    if (!s_open[hit]) {
        s_open[hit] = true;
        draw_door(hit);
        hal_display_flush_rect(x, y, w, h, REFRESH_PARTIAL);

        bool all_open = true;
        for (int i = 0; i < 4; i++) {
            if (!s_open[i]) {
                all_open = false;
                break;
            }
        }
        if (all_open) {
            s_all_open_waiting = true;
            s_reset_at_ms = hal_now_ms() + RESET_DELAY_MS;
        }
    } else {
        /* Tap already-open door: brief inverted flash */
        s_blink[hit] = true;
        s_blink_end_ms[hit] = hal_now_ms() + BLINK_MS;
        draw_door(hit);
        hal_display_flush_rect(x, y, w, h, REFRESH_FAST);
    }
}

static void g3_on_tick(uint64_t now_ms) {
    for (int i = 0; i < 4; i++) {
        if (s_blink[i] && now_ms >= s_blink_end_ms[i]) {
            s_blink[i] = false;
            int x, y, w, h;
            door_rect(i, &x, &y, &w, &h);
            draw_door(i);
            hal_display_flush_rect(x, y, w, h, REFRESH_FAST);
        }
    }
    if (s_all_open_waiting && now_ms >= s_reset_at_ms) {
        shuffle_doors();
        g3_render(true);
    }
}

static void g3_on_drag(int x, int y, bool is_start) {
    (void)x;
    (void)y;
    (void)is_start;
}

GameModule g3_peekaboo = {
    .id = "g3_peekaboo",
    .name = "敲门找朋友",
    .stage = 2,
    .needs_drag = false,
    .init = g3_init,
    .on_tap = g3_on_tap,
    .on_drag = g3_on_drag,
    .render = g3_render,
    .on_tick = g3_on_tick,
    .age_range = "9-12月龄",
    .short_desc = "客体永久性启蒙",
    .intro = "四扇大木门背后藏着小猫、小狗、小鸭和小汽车，帮助宝宝理解「藏起来还在」。",
    .how_to_play = "1. 点关闭的门开门露出朋友；点已开的门会闪烁互动。全开后自动重洗。\n2. 家长陪玩：开门时模仿叫声「咚咚咚！喵喵/汪汪/嘎嘎/嘀嘀」。"
};
