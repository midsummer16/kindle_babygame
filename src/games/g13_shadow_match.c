#include "games/game_interface.h"
#include "gfx_draw.h"
#include "hal_display.h"
#include "hal_input.h"
#include "assets/sprites_1bit.h"

#define TOP_X 186
#define TOP_Y 74
#define TOP_W 700
#define TOP_H 600

#define BOT_W 304
#define BOT_H 500
#define BOT_Y 768
#define BOT_COUNT 3

#define NEXT_DELAY_MS 1200U
#define FLASH_MS 200U

typedef struct {
    const Sprite1Bit *normal;
    const Sprite1Bit *silhouette;
} ShadowItem;

static const ShadowItem k_items[8] = {
    { &SPRITE_CAT,      &SPRITE_SIL_CAT },
    { &SPRITE_CAR,      &SPRITE_SIL_CAR },
    { &SPRITE_UMBRELLA, &SPRITE_SIL_UMBRELLA },
    { &SPRITE_HOUSE,    &SPRITE_SIL_HOUSE },
    { &SPRITE_FISH,     &SPRITE_SIL_FISH },
    { &SPRITE_ELEPHANT, &SPRITE_SIL_ELEPHANT },
    { &SPRITE_BOAT,     &SPRITE_SIL_BOAT },
    { &SPRITE_RABBIT,   &SPRITE_SIL_RABBIT }
};

static int s_target_item = 0;
static int s_choices[BOT_COUNT] = { 0, 1, 2 };
static int s_correct_slot = 0;
static bool s_solved = false;
static uint64_t s_next_at_ms = 0;
static int s_flash_slot = -1;
static uint64_t s_flash_end_ms = 0;

static int bot_x(int slot) {
    return 48 + slot * 336; /* 48, 384, 720 */
}

static void next_round(void) {
    int next = game_rand_range(0, 7);
    if (next >= s_target_item) next++;
    s_target_item = next;

    s_correct_slot = game_rand_range(0, BOT_COUNT);
    s_choices[s_correct_slot] = s_target_item;

    int used_a = s_target_item;
    int used_b = -1;
    for (int i = 0; i < BOT_COUNT; i++) {
        if (i == s_correct_slot) continue;
        int pick;
        do {
            pick = game_rand_range(0, 8);
        } while (pick == used_a || pick == used_b);
        s_choices[i] = pick;
        if (used_b < 0) used_b = pick;
    }

    s_solved = false;
    s_next_at_ms = 0;
    s_flash_slot = -1;
    s_flash_end_ms = 0;
}

static void draw_top_shadow(void) {
    uint8_t bg = s_solved ? COLOR_WHITE : COLOR_PALE_GRAY;
    gfx_fill_rounded_rect(TOP_X, TOP_Y, TOP_W, TOP_H, 28, bg);
    gfx_draw_rounded_rect(TOP_X, TOP_Y, TOP_W, TOP_H, 28, s_solved ? 20 : 12, COLOR_BLACK);

    const Sprite1Bit *spr = s_solved ? k_items[s_target_item].normal
                                     : k_items[s_target_item].silhouette;
    int sx = TOP_X + (TOP_W - 448) / 2;
    int sy = TOP_Y + (TOP_H - 448) / 2;
    gfx_draw_sprite_1bit(spr, sx, sy, 7, false, COLOR_BLACK, bg, true);

    if (s_solved) {
        gfx_fill_star(TOP_X + 76, TOP_Y + 76, 42, 18, COLOR_BLACK);
        gfx_fill_star(TOP_X + TOP_W - 76, TOP_Y + 76, 42, 18, COLOR_BLACK);
    }
}

static void draw_choice(int slot) {
    int bx = bot_x(slot);
    gfx_fill_rounded_rect(bx, BOT_Y, BOT_W, BOT_H, 22, COLOR_WHITE);
    if (s_solved && slot == s_correct_slot) {
        gfx_draw_rounded_rect(bx, BOT_Y, BOT_W, BOT_H, 22, 20, COLOR_BLACK);
        gfx_draw_rounded_rect(bx + 26, BOT_Y + 26, BOT_W - 52, BOT_H - 52, 14, 8, COLOR_BLACK);
        gfx_fill_star(bx + BOT_W - 56, BOT_Y + 56, 30, 13, COLOR_BLACK);
    } else {
        int border = (s_flash_slot == slot) ? 20 : 10;
        gfx_draw_rounded_rect(bx, BOT_Y, BOT_W, BOT_H, 22, border, COLOR_BLACK);
    }

    int sx = bx + (BOT_W - 256) / 2;
    int sy = BOT_Y + (BOT_H - 256) / 2;
    gfx_draw_sprite_1bit(k_items[s_choices[slot]].normal, sx, sy, 4, false,
                         COLOR_BLACK, COLOR_WHITE, true);
}

static void g13_init(void) {
    s_target_item = 0;
    next_round();
}

static void g13_render(bool force_full_refresh) {
    gfx_clear(COLOR_WHITE);
    draw_top_shadow();
    for (int i = 0; i < BOT_COUNT; i++) {
        draw_choice(i);
    }
    hal_display_flush(force_full_refresh ? REFRESH_FULL : REFRESH_PARTIAL);
}

static void g13_on_tap(int x, int y) {
    if (s_solved) {
        next_round();
        g13_render(false);
        return;
    }

    int hit = -1;
    if (y >= BOT_Y && y < BOT_Y + BOT_H) {
        for (int i = 0; i < BOT_COUNT; i++) {
            int bx = bot_x(i);
            if (x >= bx && x < bx + BOT_W) {
                hit = i;
                break;
            }
        }
    }
    if (hit < 0) {
        return;
    }

    if (hit == s_correct_slot) {
        s_solved = true;
        s_next_at_ms = hal_now_ms() + NEXT_DELAY_MS;
        draw_top_shadow();
        draw_choice(hit);
        hal_display_flush(REFRESH_PARTIAL);
    } else {
        s_flash_slot = hit;
        s_flash_end_ms = hal_now_ms() + FLASH_MS;
        draw_choice(hit);
        hal_display_flush_rect(bot_x(hit), BOT_Y, BOT_W, BOT_H, REFRESH_FAST);
    }
}

static void g13_on_tick(uint64_t now_ms) {
    if (s_flash_slot >= 0 && now_ms >= s_flash_end_ms) {
        int slot = s_flash_slot;
        s_flash_slot = -1;
        draw_choice(slot);
        hal_display_flush_rect(bot_x(slot), BOT_Y, BOT_W, BOT_H, REFRESH_FAST);
    }
    if (s_solved && now_ms >= s_next_at_ms) {
        next_round();
        g13_render(false);
    }
}

static void g13_on_drag(int x, int y, bool is_start) {
    (void)x;
    (void)y;
    (void)is_start;
}

GameModule g13_shadow_match = {
    .id = "g13_shadow_match",
    .name = "影子配对",
    .stage = 4,
    .needs_drag = false,
    .init = g13_init,
    .on_tap = g13_on_tap,
    .on_drag = g13_on_drag,
    .render = g13_render,
    .on_tick = g13_on_tick,
    .age_range = "18-24月龄+",
    .short_desc = "轮廓剪影辨识",
    .intro = "利用黑白墨水屏天然优势呈现纯黑剪影，锻炼宝宝的外轮廓观察与形状匹配能力。",
    .how_to_play = "1. 看上方纯黑影子，在下方3个图案中找出相同的一项。点对影子立刻变清晰并盖星！\n2. 家长陪玩：「猜猜这个黑黑的影子是谁躲在里面呀？」"
};
