#include "games/game_interface.h"
#include "gfx_draw.h"
#include "hal_display.h"
#include "hal_input.h"
#include "assets/sprites_1bit.h"

#define CARD_W        460
#define CARD_H        600
#define CARD_COL0_X   50
#define CARD_COL1_X   562
#define CARD_ROW0_Y   84
#define CARD_ROW1_Y   764
#define NEXT_DELAY_MS 1200U
#define FLASH_MS      200U

typedef enum {
    PUZZLE_ORIENTATION = 0, /* 3 left-facing fish/bird + 1 mirrored right-facing */
    PUZZLE_SHAPE,           /* 3 circles + 1 triangle/square/star */
    PUZZLE_SIZE             /* 3 large apples + 1 small apple */
} PuzzleType;

static PuzzleType s_type = PUZZLE_ORIENTATION;
static int s_odd_idx = 0;
static int s_variant = 0;
static int s_level = 0;

static bool s_solved = false;
static uint64_t s_next_at_ms = 0;
static int s_flash_idx = -1;
static uint64_t s_flash_end_ms = 0;

static void card_rect(int idx, int *x, int *y, int *w, int *h) {
    *x = (idx & 1) ? CARD_COL1_X : CARD_COL0_X;
    *y = (idx >= 2) ? CARD_ROW1_Y : CARD_ROW0_Y;
    *w = CARD_W;
    *h = CARD_H;
}

static void generate_level(void) {
    s_type = (PuzzleType)(s_level % 3);
    s_odd_idx = game_rand_range(0, 4);
    s_variant = game_rand_range(0, 3);
    s_solved = false;
    s_next_at_ms = 0;
    s_flash_idx = -1;
    s_flash_end_ms = 0;
}

static void draw_shape(int cx, int cy, int kind, uint8_t fg) {
    switch (kind % 4) {
        case 0:
            gfx_fill_circle(cx, cy, 145, fg);
            break;
        case 1:
            gfx_fill_triangle(cx, cy - 150, cx - 155, cy + 135, cx + 155, cy + 135, fg);
            break;
        case 2:
            gfx_fill_rect(cx - 135, cy - 135, 270, 270, fg);
            break;
        case 3:
        default:
            gfx_fill_star(cx, cy, 165, 70, fg);
            break;
    }
}

static void draw_card(int idx) {
    int x, y, w, h;
    card_rect(idx, &x, &y, &w, &h);
    int cx = x + w / 2;
    int cy = y + h / 2;

    if (s_solved && idx == s_odd_idx) {
        /* Celebrate solved card: inverted black card + huge white smiley */
        gfx_fill_rounded_rect(x, y, w, h, 24, COLOR_BLACK);
        gfx_draw_smiley(cx, cy, 165, COLOR_WHITE, COLOR_BLACK);
        return;
    }

    gfx_fill_rounded_rect(x, y, w, h, 24, COLOR_WHITE);
    int border = (s_flash_idx == idx) ? 24 : 10;
    gfx_draw_rounded_rect(x, y, w, h, 24, border, COLOR_BLACK);

    bool is_odd = (idx == s_odd_idx);

    if (s_type == PUZZLE_ORIENTATION) {
        const Sprite1Bit *spr = (s_variant == 0) ? &SPRITE_BIRD : &SPRITE_FISH;
        bool flip = is_odd;
        gfx_draw_sprite_1bit(spr, cx - 192, cy - 192, 6, flip,
                             COLOR_BLACK, COLOR_WHITE, true);
    } else if (s_type == PUZZLE_SHAPE) {
        int base_shape = 0; /* Circle */
        int odd_shape = 1 + (s_variant % 3); /* Triangle / Square / Star */
        draw_shape(cx, cy, is_odd ? odd_shape : base_shape, COLOR_BLACK);
    } else {
        /* PUZZLE_SIZE: 3 giant apples + 1 small apple */
        int scale = is_odd ? 2 : 6;
        int dim = 64 * scale;
        gfx_draw_sprite_1bit(&SPRITE_APPLE, cx - dim / 2, cy - dim / 2, scale, false,
                             COLOR_BLACK, COLOR_WHITE, true);
    }
}

static void g7_init(void) {
    s_level = 0;
    generate_level();
}

static void g7_render(bool force_full_refresh) {
    gfx_clear(COLOR_WHITE);
    for (int i = 0; i < 4; i++) {
        draw_card(i);
    }
    hal_display_flush(force_full_refresh ? REFRESH_FULL : REFRESH_PARTIAL);
}

static void g7_on_tap(int tx, int ty) {
    if (s_solved) {
        s_level++;
        generate_level();
        g7_render(false);
        return;
    }

    int hit = -1;
    for (int i = 0; i < 4; i++) {
        int x, y, w, h;
        card_rect(i, &x, &y, &w, &h);
        if (tx >= x && tx < x + w && ty >= y && ty < y + h) {
            hit = i;
            break;
        }
    }
    if (hit < 0) {
        return;
    }

    int x, y, w, h;
    card_rect(hit, &x, &y, &w, &h);

    if (hit == s_odd_idx) {
        s_solved = true;
        s_next_at_ms = hal_now_ms() + NEXT_DELAY_MS;
        draw_card(hit);
        hal_display_flush_rect(x, y, w, h, REFRESH_PARTIAL);
    } else {
        /* Gentle border flash only, zero negative penalty */
        s_flash_idx = hit;
        s_flash_end_ms = hal_now_ms() + FLASH_MS;
        draw_card(hit);
        hal_display_flush_rect(x, y, w, h, REFRESH_FAST);
    }
}

static void g7_on_tick(uint64_t now_ms) {
    if (s_flash_idx >= 0 && now_ms >= s_flash_end_ms) {
        int idx = s_flash_idx;
        s_flash_idx = -1;
        int x, y, w, h;
        card_rect(idx, &x, &y, &w, &h);
        draw_card(idx);
        hal_display_flush_rect(x, y, w, h, REFRESH_FAST);
    }
    if (s_solved && now_ms >= s_next_at_ms) {
        s_level++;
        generate_level();
        g7_render(false);
    }
}

static void g7_on_drag(int x, int y, bool is_start) {
    (void)x;
    (void)y;
    (void)is_start;
}

GameModule g7_odd_one_out = {
    .id = "g7_odd_one_out",
    .name = "找不同",
    .stage = 4,
    .needs_drag = false,
    .init = g7_init,
    .on_tap = g7_on_tap,
    .on_drag = g7_on_drag,
    .render = g7_render,
    .on_tick = g7_on_tick,
    .age_range = "18-24月龄+",
    .short_desc = "观察力对比训练",
    .intro = "四张大卡片中三张相同、一张不同，无限随机生成朝向、形状和大小三类观察题。",
    .how_to_play = "1. 点中不同的卡片会反色并出现大笑脸，1.2秒后自动下一关。\n2. 点错不惩罚仅轻闪边框；家长可引导「看谁转头/长得不一样？」。"
};
