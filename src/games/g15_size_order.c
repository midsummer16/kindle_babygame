#include "games/game_interface.h"
#include "gfx_draw.h"
#include "hal_display.h"
#include "hal_input.h"
#include "assets/sprites_1bit.h"

#define CARD_X 86
#define CARD_W 900
#define CARD_H 390
#define WIN_DELAY_MS 1200U
#define HINT_MS 220U

static const Sprite1Bit *k_sprites[5] = {
    &SPRITE_APPLE,
    &SPRITE_CAT,
    &SPRITE_FLOWER,
    &SPRITE_CAR,
    &SPRITE_FISH
};

static int s_level = 0;
static bool s_star_mode = false; /* even = size (L->M->S), odd = count (1->2->3) */
static int s_spr_idx = 0;
static int s_values[3] = { 0, 1, 2 }; /* order index: 0 is first to tap, 1 second, 2 third */
static int s_done_step[3] = { 0, 0, 0 }; /* 0 = pending, 1..3 = tapped rank */
static int s_next_target = 0; /* 0, 1, 2 */
static int s_hint_card = -1;
static uint64_t s_hint_end_ms = 0;
static bool s_win_waiting = false;
static uint64_t s_win_end_ms = 0;

static int card_y(int idx) {
    return 84 + idx * 440; /* 84, 524, 964 */
}

static void setup_level(void) {
    s_star_mode = (s_level % 2) == 1;
    s_spr_idx = game_rand_range(0, 5);
    for (int i = 0; i < 3; i++) {
        s_values[i] = i;
        s_done_step[i] = 0;
    }
    for (int i = 2; i > 0; i--) {
        int j = game_rand_range(0, i + 1);
        int tmp = s_values[i];
        s_values[i] = s_values[j];
        s_values[j] = tmp;
    }
    s_next_target = 0;
    s_hint_card = -1;
    s_hint_end_ms = 0;
    s_win_waiting = false;
    s_win_end_ms = 0;
}

static void draw_card(int idx) {
    int y = card_y(idx);
    bool done = (s_done_step[idx] > 0);
    uint8_t bg = done ? COLOR_BLACK : COLOR_WHITE;
    uint8_t fg = done ? COLOR_WHITE : COLOR_BLACK;
    int border = (s_hint_card == idx) ? 24 : 10;

    gfx_fill_rounded_rect(CARD_X, y, CARD_W, CARD_H, 26, bg);
    gfx_draw_rounded_rect(CARD_X, y, CARD_W, CARD_H, 26, border, COLOR_BLACK);

    int val = s_values[idx];
    if (!s_star_mode) {
        /* Size mode: 0=Large(5x), 1=Medium(3x), 2=Small(2x) */
        const int scales[3] = { 5, 3, 2 };
        int scale = scales[val];
        int dim = 64 * scale;
        gfx_draw_sprite_1bit(k_sprites[s_spr_idx],
                             CARD_X + (CARD_W - dim) / 2,
                             y + (CARD_H - dim) / 2,
                             scale, false, fg, bg, true);
    } else {
        /* Star count mode: 0=1 star, 1=2 stars, 2=3 stars */
        int cnt = val + 1;
        int spacing = 220;
        int total_w = (cnt - 1) * spacing;
        int start_x = CARD_X + CARD_W / 2 - total_w / 2;
        int cy = y + CARD_H / 2;
        for (int k = 0; k < cnt; k++) {
            gfx_fill_star(start_x + k * spacing, cy, 82, 35, fg);
        }
    }

    if (done) {
        /* Bold step badge on left corner + star on right */
        char num[4];
        num[0] = (char)('0' + s_done_step[idx]);
        num[1] = '\0';
        gfx_fill_circle(CARD_X + 78, y + 78, 44, COLOR_WHITE);
        gfx_draw_text_centered(CARD_X + 34, y + 34, 88, 88, num, 2, COLOR_BLACK);
        gfx_fill_star(CARD_X + CARD_W - 78, y + 78, 40, 17, COLOR_WHITE);
    }
}

static void g15_init(void) {
    s_level = 0;
    setup_level();
}

static void g15_render(bool force_full_refresh) {
    gfx_clear(COLOR_WHITE);
    for (int i = 0; i < 3; i++) {
        draw_card(i);
    }
    hal_display_flush(force_full_refresh ? REFRESH_FULL : REFRESH_PARTIAL);
}

static void g15_on_tap(int x, int y) {
    if (s_win_waiting) {
        s_level++;
        setup_level();
        g15_render(true);
        return;
    }

    int hit = -1;
    if (x >= CARD_X && x < CARD_X + CARD_W) {
        for (int i = 0; i < 3; i++) {
            int cy = card_y(i);
            if (y >= cy && y < cy + CARD_H) {
                hit = i;
                break;
            }
        }
    }
    if (hit < 0 || s_done_step[hit] > 0) {
        return;
    }

    if (s_values[hit] == s_next_target) {
        s_next_target++;
        s_done_step[hit] = s_next_target;
        s_hint_card = -1;
        draw_card(hit);
        hal_display_flush_rect(CARD_X, card_y(hit), CARD_W, CARD_H, REFRESH_PARTIAL);

        if (s_next_target >= 3) {
            s_win_waiting = true;
            s_win_end_ms = hal_now_ms() + WIN_DELAY_MS;
        }
    } else {
        /* Gentle positive guidance: briefly highlight the border of the right next card */
        int target_idx = -1;
        for (int i = 0; i < 3; i++) {
            if (s_values[i] == s_next_target) {
                target_idx = i;
                break;
            }
        }
        if (target_idx >= 0) {
            s_hint_card = target_idx;
            s_hint_end_ms = hal_now_ms() + HINT_MS;
            draw_card(target_idx);
            hal_display_flush_rect(CARD_X, card_y(target_idx), CARD_W, CARD_H, REFRESH_FAST);
        }
    }
}

static void g15_on_tick(uint64_t now_ms) {
    if (s_hint_card >= 0 && now_ms >= s_hint_end_ms) {
        int idx = s_hint_card;
        s_hint_card = -1;
        draw_card(idx);
        hal_display_flush_rect(CARD_X, card_y(idx), CARD_W, CARD_H, REFRESH_FAST);
    }
    if (s_win_waiting && now_ms >= s_win_end_ms) {
        s_level++;
        setup_level();
        g15_render(true);
    }
}

static void g15_on_drag(int x, int y, bool is_start) {
    (void)x;
    (void)y;
    (void)is_start;
}

GameModule g15_size_order = {
    .id = "g15_size_order",
    .name = "大中小排排队",
    .stage = 4,
    .needs_drag = false,
    .init = g15_init,
    .on_tap = g15_on_tap,
    .on_drag = g15_on_drag,
    .render = g15_render,
    .on_tick = g15_on_tick,
    .age_range = "18-24月龄+",
    .short_desc = "大小与123排序",
    .intro = "第1/3/5…关按「大→中→小」点击，第2/4/6…关按「1、2、3颗星」顺序点击，启蒙大小比较与数序。",
    .how_to_play = "1. 按顺序点对一张会反色标号(1/2/3)；点错顺序时正确那张会轻闪提示。\n2. 家长陪玩：「先找最大的 / 先找1颗星，真棒！」"
};
