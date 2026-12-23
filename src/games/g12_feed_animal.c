#include "games/game_interface.h"
#include "gfx_draw.h"
#include "hal_display.h"
#include "hal_input.h"
#include "assets/sprites_1bit.h"

#define TOP_X 86
#define TOP_Y 64
#define TOP_W 900
#define TOP_H 620

#define BOT_W 430
#define BOT_H 580
#define BOT_Y 756
#define BOT_LEFT_X 86
#define BOT_RIGHT_X 556

#define CELEBRATE_MS 1400U
#define FLASH_MS 200U

typedef struct {
    const Sprite1Bit *animal;
    const Sprite1Bit *food;
} FeedPair;

static const FeedPair k_pairs[4] = {
    { &SPRITE_RABBIT, &SPRITE_CARROT },
    { &SPRITE_CAT,    &SPRITE_FISH },
    { &SPRITE_DOG,    &SPRITE_BONE },
    { &SPRITE_MONKEY, &SPRITE_BANANA }
};

static const Sprite1Bit *k_distractors[5] = {
    &SPRITE_UMBRELLA,
    &SPRITE_CAR,
    &SPRITE_HOUSE,
    &SPRITE_CUP,
    &SPRITE_BOAT
};

static int s_pair_idx = 0;
static int s_correct_side = 0; /* 0 = left, 1 = right */
static int s_dist_idx = 0;
static bool s_solved = false;
static uint64_t s_next_at_ms = 0;
static int s_flash_side = -1;
static uint64_t s_flash_end_ms = 0;

static void next_round(void) {
    int next = game_rand_range(0, 3);
    if (next >= s_pair_idx) next++;
    s_pair_idx = next;
    s_correct_side = game_rand_range(0, 2);
    s_dist_idx = game_rand_range(0, 5);
    s_solved = false;
    s_next_at_ms = 0;
    s_flash_side = -1;
    s_flash_end_ms = 0;
}

static void draw_top_card(void) {
    gfx_fill_rounded_rect(TOP_X, TOP_Y, TOP_W, TOP_H, 28, COLOR_WHITE);
    gfx_draw_rounded_rect(TOP_X, TOP_Y, TOP_W, TOP_H, 28, s_solved ? 20 : 12, COLOR_BLACK);

    int sx = TOP_X + (TOP_W - 448) / 2;
    int sy = TOP_Y + (TOP_H - 448) / 2;
    gfx_draw_sprite_1bit(k_pairs[s_pair_idx].animal, sx, sy, 7, false,
                         COLOR_BLACK, COLOR_WHITE, true);

    if (s_solved) {
        /* Hearts & happy stars celebrating a tasty meal */
        gfx_draw_sprite_1bit(&SPRITE_HEART, TOP_X + 54, TOP_Y + 60, 2, false,
                             COLOR_BLACK, COLOR_WHITE, true);
        gfx_draw_sprite_1bit(&SPRITE_HEART, TOP_X + TOP_W - 182, TOP_Y + 60, 2, false,
                             COLOR_BLACK, COLOR_WHITE, true);
        gfx_fill_star(TOP_X + 120, TOP_Y + TOP_H - 110, 52, 22, COLOR_BLACK);
        gfx_fill_star(TOP_X + TOP_W - 120, TOP_Y + TOP_H - 110, 52, 22, COLOR_BLACK);
    }
}

static void draw_choice_card(int side) {
    int bx = (side == 0) ? BOT_LEFT_X : BOT_RIGHT_X;
    bool is_food = (side == s_correct_side);
    const Sprite1Bit *spr = is_food ? k_pairs[s_pair_idx].food : k_distractors[s_dist_idx];

    gfx_fill_rounded_rect(bx, BOT_Y, BOT_W, BOT_H, 24, COLOR_WHITE);
    if (s_solved && is_food) {
        gfx_draw_rounded_rect(bx, BOT_Y, BOT_W, BOT_H, 24, 22, COLOR_BLACK);
        gfx_draw_rounded_rect(bx + 30, BOT_Y + 30, BOT_W - 60, BOT_H - 60, 16, 10, COLOR_BLACK);
        gfx_fill_star(bx + BOT_W - 76, BOT_Y + 76, 40, 17, COLOR_BLACK);
    } else {
        int border = (s_flash_side == side) ? 22 : 10;
        gfx_draw_rounded_rect(bx, BOT_Y, BOT_W, BOT_H, 24, border, COLOR_BLACK);
    }

    int sx = bx + (BOT_W - 320) / 2;
    int sy = BOT_Y + (BOT_H - 320) / 2;
    gfx_draw_sprite_1bit(spr, sx, sy, 5, false, COLOR_BLACK, COLOR_WHITE, true);
}

static void g12_init(void) {
    s_pair_idx = 0;
    s_correct_side = game_rand_range(0, 2);
    s_dist_idx = game_rand_range(0, 5);
    s_solved = false;
    s_next_at_ms = 0;
    s_flash_side = -1;
    s_flash_end_ms = 0;
}

static void g12_render(bool force_full_refresh) {
    gfx_clear(COLOR_WHITE);
    draw_top_card();
    draw_choice_card(0);
    draw_choice_card(1);
    hal_display_flush(force_full_refresh ? REFRESH_FULL : REFRESH_PARTIAL);
}

static void g12_on_tap(int x, int y) {
    if (s_solved) {
        next_round();
        g12_render(false);
        return;
    }

    int hit = -1;
    if (y >= BOT_Y && y < BOT_Y + BOT_H) {
        if (x >= BOT_LEFT_X && x < BOT_LEFT_X + BOT_W) {
            hit = 0;
        } else if (x >= BOT_RIGHT_X && x < BOT_RIGHT_X + BOT_W) {
            hit = 1;
        }
    }
    if (hit < 0) {
        return;
    }

    if (hit == s_correct_side) {
        s_solved = true;
        s_next_at_ms = hal_now_ms() + CELEBRATE_MS;
        draw_top_card();
        draw_choice_card(hit);
        hal_display_flush(REFRESH_PARTIAL);
    } else {
        s_flash_side = hit;
        s_flash_end_ms = hal_now_ms() + FLASH_MS;
        draw_choice_card(hit);
        int bx = (hit == 0) ? BOT_LEFT_X : BOT_RIGHT_X;
        hal_display_flush_rect(bx, BOT_Y, BOT_W, BOT_H, REFRESH_FAST);
    }
}

static void g12_on_tick(uint64_t now_ms) {
    if (s_flash_side >= 0 && now_ms >= s_flash_end_ms) {
        int side = s_flash_side;
        s_flash_side = -1;
        draw_choice_card(side);
        int bx = (side == 0) ? BOT_LEFT_X : BOT_RIGHT_X;
        hal_display_flush_rect(bx, BOT_Y, BOT_W, BOT_H, REFRESH_FAST);
    }
    if (s_solved && now_ms >= s_next_at_ms) {
        next_round();
        g12_render(false);
    }
}

static void g12_on_drag(int x, int y, bool is_start) {
    (void)x;
    (void)y;
    (void)is_start;
}

GameModule g12_feed_animal = {
    .id = "g12_feed_animal",
    .name = "小动物吃什么",
    .stage = 3,
    .needs_drag = false,
    .init = g12_init,
    .on_tap = g12_on_tap,
    .on_drag = g12_on_drag,
    .render = g12_render,
    .on_tick = g12_on_tick,
    .age_range = "12-18月龄",
    .short_desc = "生活配对二选一",
    .intro = "小兔爱吃萝卜、小猫爱吃鱼、小狗爱啃骨头、小猴爱吃香蕉，培养生活常识关联。",
    .how_to_play = "1. 看上方小动物，在下方二选一点出它爱吃的食物。选对冒爱心与星星并自动下一题。\n2. 家长陪玩：「小兔肚子饿啦，它想吃哪个呀？啊呜真好吃！」"
};
