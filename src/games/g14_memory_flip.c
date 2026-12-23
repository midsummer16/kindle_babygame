#include "games/game_interface.h"
#include "gfx_draw.h"
#include "hal_display.h"
#include "hal_input.h"
#include "assets/sprites_1bit.h"

#define MAX_CARDS 6
#define MISMATCH_MS 1200U
#define WIN_DELAY_MS 1500U

static const Sprite1Bit *k_pool[6] = {
    &SPRITE_CAT,
    &SPRITE_DUCK,
    &SPRITE_CAR,
    &SPRITE_APPLE,
    &SPRITE_FLOWER,
    &SPRITE_BOAT
};

typedef enum {
    CARD_DOWN = 0,
    CARD_UP,
    CARD_MATCHED
} CardState;

static int s_level = 0;
static int s_card_count = 4; /* 4 (2x2) for levels 0..2, 6 (2x3) for levels 3+ */
static int s_item[MAX_CARDS];
static CardState s_state[MAX_CARDS];
static int s_open_a = -1;
static int s_open_b = -1;
static bool s_mismatch_waiting = false;
static uint64_t s_mismatch_end_ms = 0;
static bool s_win_waiting = false;
static uint64_t s_win_end_ms = 0;

static void card_rect(int idx, int *x, int *y, int *w, int *h) {
    if (s_card_count == 4) {
        *w = 460;
        *h = 600;
        *x = (idx & 1) ? 562 : 50;
        *y = (idx >= 2) ? 764 : 84;
    } else {
        /* 2 columns x 3 rows */
        *w = 460;
        *h = 416;
        *x = (idx & 1) ? 562 : 50;
        *y = 68 + (idx / 2) * 448;
    }
}

static void setup_level(void) {
    s_card_count = (s_level < 3) ? 4 : 6;
    int pairs = s_card_count / 2;

    /* Pick distinct sprites for pairs */
    int pick_order[6] = { 0, 1, 2, 3, 4, 5 };
    for (int i = 5; i > 0; i--) {
        int j = game_rand_range(0, i + 1);
        int tmp = pick_order[i];
        pick_order[i] = pick_order[j];
        pick_order[j] = tmp;
    }
    for (int p = 0; p < pairs; p++) {
        s_item[p * 2] = pick_order[p];
        s_item[p * 2 + 1] = pick_order[p];
    }
    /* Shuffle card positions */
    for (int i = s_card_count - 1; i > 0; i--) {
        int j = game_rand_range(0, i + 1);
        int tmp = s_item[i];
        s_item[i] = s_item[j];
        s_item[j] = tmp;
    }
    for (int i = 0; i < MAX_CARDS; i++) {
        s_state[i] = CARD_DOWN;
    }
    s_open_a = -1;
    s_open_b = -1;
    s_mismatch_waiting = false;
    s_mismatch_end_ms = 0;
    s_win_waiting = false;
    s_win_end_ms = 0;
}

static void draw_card(int idx) {
    int x, y, w, h;
    card_rect(idx, &x, &y, &w, &h);
    int cx = x + w / 2;
    int cy = y + h / 2;

    if (s_state[idx] == CARD_DOWN) {
        gfx_fill_rounded_rect(x, y, w, h, 24, COLOR_LIGHT_GRAY);
        gfx_draw_rounded_rect(x, y, w, h, 24, 14, COLOR_BLACK);
        gfx_draw_rounded_rect(x + 28, y + 28, w - 56, h - 56, 16, 6, COLOR_BLACK);
        /* Bold diamond + star card-back motif */
        gfx_fill_star(cx, cy, 84, 36, COLOR_WHITE);
        gfx_fill_star(cx, cy, 52, 22, COLOR_BLACK);
    } else {
        gfx_fill_rounded_rect(x, y, w, h, 24, COLOR_WHITE);
        if (s_state[idx] == CARD_MATCHED) {
            gfx_draw_rounded_rect(x, y, w, h, 24, 20, COLOR_BLACK);
            gfx_draw_rounded_rect(x + 26, y + 26, w - 52, h - 52, 16, 8, COLOR_BLACK);
            gfx_fill_star(x + w - 62, y + 62, 34, 15, COLOR_BLACK);
        } else {
            gfx_draw_rounded_rect(x, y, w, h, 24, 12, COLOR_BLACK);
        }
        int scale = (s_card_count == 4) ? 5 : 4;
        int dim = 64 * scale;
        gfx_draw_sprite_1bit(k_pool[s_item[idx]], cx - dim / 2, cy - dim / 2,
                             scale, false, COLOR_BLACK, COLOR_WHITE, true);
    }
}

static void flip_back_mismatch(void) {
    if (!s_mismatch_waiting) return;
    s_mismatch_waiting = false;
    int a = s_open_a;
    int b = s_open_b;
    s_open_a = -1;
    s_open_b = -1;
    if (a >= 0) {
        s_state[a] = CARD_DOWN;
        draw_card(a);
    }
    if (b >= 0) {
        s_state[b] = CARD_DOWN;
        draw_card(b);
    }
    hal_display_flush(REFRESH_PARTIAL);
}

static void g14_init(void) {
    s_level = 0;
    setup_level();
}

static void g14_render(bool force_full_refresh) {
    gfx_clear(COLOR_WHITE);
    for (int i = 0; i < s_card_count; i++) {
        draw_card(i);
    }
    hal_display_flush(force_full_refresh ? REFRESH_FULL : REFRESH_PARTIAL);
}

static void g14_on_tap(int tx, int ty) {
    if (s_win_waiting) {
        s_level++;
        setup_level();
        g14_render(true);
        return;
    }
    if (s_mismatch_waiting) {
        flip_back_mismatch();
        return;
    }

    int hit = -1;
    for (int i = 0; i < s_card_count; i++) {
        int x, y, w, h;
        card_rect(i, &x, &y, &w, &h);
        if (tx >= x && tx < x + w && ty >= y && ty < y + h) {
            hit = i;
            break;
        }
    }
    if (hit < 0 || s_state[hit] != CARD_DOWN) {
        return;
    }

    int x, y, w, h;
    card_rect(hit, &x, &y, &w, &h);

    s_state[hit] = CARD_UP;
    if (s_open_a < 0) {
        s_open_a = hit;
        draw_card(hit);
        hal_display_flush_rect(x, y, w, h, REFRESH_PARTIAL);
        return;
    }

    s_open_b = hit;
    if (s_item[s_open_a] == s_item[s_open_b]) {
        s_state[s_open_a] = CARD_MATCHED;
        s_state[s_open_b] = CARD_MATCHED;
        draw_card(s_open_a);
        draw_card(s_open_b);
        s_open_a = -1;
        s_open_b = -1;
        hal_display_flush(REFRESH_PARTIAL);

        bool all_done = true;
        for (int i = 0; i < s_card_count; i++) {
            if (s_state[i] != CARD_MATCHED) {
                all_done = false;
                break;
            }
        }
        if (all_done) {
            s_win_waiting = true;
            s_win_end_ms = hal_now_ms() + WIN_DELAY_MS;
        }
    } else {
        draw_card(hit);
        hal_display_flush_rect(x, y, w, h, REFRESH_PARTIAL);
        s_mismatch_waiting = true;
        s_mismatch_end_ms = hal_now_ms() + MISMATCH_MS;
    }
}

static void g14_on_tick(uint64_t now_ms) {
    if (s_mismatch_waiting && now_ms >= s_mismatch_end_ms) {
        flip_back_mismatch();
    }
    if (s_win_waiting && now_ms >= s_win_end_ms) {
        s_level++;
        setup_level();
        g14_render(true);
    }
}

static void g14_on_drag(int x, int y, bool is_start) {
    (void)x;
    (void)y;
    (void)is_start;
}

GameModule g14_memory_flip = {
    .id = "g14_memory_flip",
    .name = "翻牌记一记",
    .stage = 4,
    .needs_drag = false,
    .init = g14_init,
    .on_tap = g14_on_tap,
    .on_drag = g14_on_drag,
    .render = g14_render,
    .on_tick = g14_on_tick,
    .age_range = "18-24月龄+",
    .short_desc = "翻牌配对记忆",
    .intro = "「敲门找朋友」进阶版，前3关2x2两对、第4关起2x3三对，温和锻炼短期工作记忆。",
    .how_to_play = "1. 依次翻开两张卡片：相同则保留并盖星鼓励；不同停留1.2秒自动翻回背面。\n2. 家长陪玩：「刚才小猫藏在哪张牌后面呀？再找找看！」"
};
