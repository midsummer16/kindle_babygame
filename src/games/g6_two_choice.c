#include "games/game_interface.h"
#include "gfx_draw.h"
#include "hal_display.h"
#include "assets/sprites_1bit.h"

#define CARD_X     86
#define CARD_W     900
#define CARD_H     600
#define CARD_TOP_Y 84
#define CARD_BOT_Y 764
#define ITEM_COUNT 10

static const Sprite1Bit *k_items[ITEM_COUNT] = {
    &SPRITE_APPLE,
    &SPRITE_CAR,
    &SPRITE_CAT,
    &SPRITE_FISH,
    &SPRITE_SUN,
    &SPRITE_UMBRELLA,
    &SPRITE_BANANA,
    &SPRITE_HOUSE,
    &SPRITE_BIRD,
    &SPRITE_CUP
};

static int s_pair_items[2] = { 0, 1 };
static int s_last_items[2] = { -1, -1 };
static int s_selected = -1; /* -1 = none, 0 = top, 1 = bottom */

static void next_pair(void) {
    int a, b;
    int tries = 0;
    do {
        a = game_rand_range(0, ITEM_COUNT);
        b = game_rand_range(0, ITEM_COUNT - 1);
        if (b >= a) b++;
        tries++;
    } while (tries < 20 &&
             ((a == s_last_items[0] && b == s_last_items[1]) ||
              (a == s_last_items[1] && b == s_last_items[0]) ||
              a == s_last_items[0] || a == s_last_items[1] ||
              b == s_last_items[0] || b == s_last_items[1]));

    s_pair_items[0] = a;
    s_pair_items[1] = b;
    s_last_items[0] = a;
    s_last_items[1] = b;
    s_selected = -1;
}

static void draw_card(int idx) {
    int y = (idx == 0) ? CARD_TOP_Y : CARD_BOT_Y;
    bool sel = (s_selected == idx);

    gfx_fill_rounded_rect(CARD_X, y, CARD_W, CARD_H, 28, COLOR_WHITE);
    if (sel) {
        /* 24px bold double-line border + big corner star encouragement */
        gfx_draw_rounded_rect(CARD_X, y, CARD_W, CARD_H, 28, 24, COLOR_BLACK);
        gfx_draw_rounded_rect(CARD_X + 34, y + 34, CARD_W - 68, CARD_H - 68, 18, 10, COLOR_BLACK);
        gfx_fill_star(CARD_X + CARD_W - 104, y + 104, 62, 26, COLOR_BLACK);
        gfx_fill_star(CARD_X + 104, y + 104, 40, 17, COLOR_BLACK);
    } else {
        gfx_draw_rounded_rect(CARD_X, y, CARD_W, CARD_H, 28, 10, COLOR_BLACK);
    }

    /* Draw sprite at 7x (448x448) centered inside 900x600 card */
    int sx = CARD_X + (CARD_W - 448) / 2;
    int sy = y + (CARD_H - 448) / 2;
    gfx_draw_sprite_1bit(k_items[s_pair_items[idx]], sx, sy, 7, false,
                         COLOR_BLACK, COLOR_WHITE, true);
}

static void g6_init(void) {
    s_last_items[0] = -1;
    s_last_items[1] = -1;
    next_pair();
}

static void g6_render(bool force_full_refresh) {
    gfx_clear(COLOR_WHITE);
    draw_card(0);
    draw_card(1);
    hal_display_flush(force_full_refresh ? REFRESH_FULL : REFRESH_PARTIAL);
}

static void g6_on_tap(int x, int y) {
    if (s_selected >= 0) {
        /* Second tap anywhere advances to next random pair */
        next_pair();
        g6_render(false);
        return;
    }

    int hit = -1;
    if (x >= CARD_X && x < CARD_X + CARD_W) {
        if (y >= CARD_TOP_Y && y < CARD_TOP_Y + CARD_H) {
            hit = 0;
        } else if (y >= CARD_BOT_Y && y < CARD_BOT_Y + CARD_H) {
            hit = 1;
        }
    }
    if (hit < 0) {
        return;
    }

    s_selected = hit;
    draw_card(hit);
    int cy = (hit == 0) ? CARD_TOP_Y : CARD_BOT_Y;
    hal_display_flush_rect(CARD_X, cy, CARD_W, CARD_H, REFRESH_PARTIAL);
}

static void g6_on_drag(int x, int y, bool is_start) {
    (void)x;
    (void)y;
    (void)is_start;
}

GameModule g6_two_choice = {
    .id = "g6_two_choice",
    .name = "听声找图",
    .stage = 3,
    .needs_drag = false,
    .init = g6_init,
    .on_tap = g6_on_tap,
    .on_drag = g6_on_drag,
    .render = g6_render,
    .on_tick = 0,
    .age_range = "12-18月龄",
    .short_desc = "听指令二选一",
    .intro = "内置10种常见生活物品卡片，配合家长口语提问练习听指令和日常认物。",
    .how_to_play = "1. 家长看屏提问「苹果在哪里呀？」；宝宝点卡片会加粗双框并盖五角星鼓励。\n2. 再次点屏幕任意处自动切换下一组不重复图片。"
};
