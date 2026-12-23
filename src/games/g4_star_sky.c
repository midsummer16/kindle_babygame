#include "games/game_interface.h"
#include "gfx_draw.h"
#include "hal_display.h"
#include "hal_input.h"

#define MAX_STARS      12
#define MOON_CX        872
#define MOON_CY        210
#define MOON_R         112
#define CELEBRATE_MS   1500U

typedef struct {
    int x;
    int y;
    int r;
} Star;

static Star s_stars[MAX_STARS];
static int s_star_count = 0;
static bool s_celebrating = false;
static uint64_t s_celebrate_end_ms = 0;

static void draw_moon(bool celebrating) {
    if (celebrating) {
        gfx_draw_smiley(MOON_CX, MOON_CY, MOON_R + 48, COLOR_WHITE, COLOR_BLACK);
    } else {
        gfx_draw_crescent_moon(MOON_CX, MOON_CY, MOON_R, COLOR_WHITE, COLOR_BLACK);
    }
}

static void g4_init(void) {
    s_star_count = 0;
    s_celebrating = false;
    s_celebrate_end_ms = 0;
}

static void g4_render(bool force_full_refresh) {
    gfx_clear(COLOR_BLACK);
    draw_moon(s_celebrating);
    for (int i = 0; i < s_star_count; i++) {
        int inner_r = (s_stars[i].r * 42) / 100;
        gfx_fill_star(s_stars[i].x, s_stars[i].y, s_stars[i].r, inner_r, COLOR_WHITE);
    }
    hal_display_flush(force_full_refresh ? REFRESH_FULL : REFRESH_PARTIAL);
}

static void g4_on_tap(int x, int y) {
    if (s_celebrating) {
        g4_init();
        g4_render(true);
        return;
    }
    if (s_star_count >= MAX_STARS) {
        return;
    }

    int r = game_rand_range(50, 91);
    s_stars[s_star_count].x = x;
    s_stars[s_star_count].y = y;
    s_stars[s_star_count].r = r;
    s_star_count++;

    gfx_fill_star(x, y, r, (r * 42) / 100, COLOR_WHITE);
    int pad = r + 6;
    hal_display_flush_rect(x - pad, y - pad, pad * 2, pad * 2, REFRESH_FAST);

    if (s_star_count >= MAX_STARS) {
        s_celebrating = true;
        s_celebrate_end_ms = hal_now_ms() + CELEBRATE_MS;
        int mr = MOON_R + 60;
        gfx_fill_rect(MOON_CX - mr, MOON_CY - mr, mr * 2, mr * 2, COLOR_BLACK);
        draw_moon(true);
        /* Re-render any star that overlapped moon area */
        for (int i = 0; i < s_star_count; i++) {
            gfx_fill_star(s_stars[i].x, s_stars[i].y,
                          s_stars[i].r, (s_stars[i].r * 42) / 100, COLOR_WHITE);
        }
        hal_display_flush_rect(MOON_CX - mr, MOON_CY - mr, mr * 2, mr * 2, REFRESH_PARTIAL);
    }
}

static void g4_on_tick(uint64_t now_ms) {
    if (s_celebrating && now_ms >= s_celebrate_end_ms) {
        g4_init();
        g4_render(true);
    }
}

static void g4_on_drag(int x, int y, bool is_start) {
    (void)x;
    (void)y;
    (void)is_start;
}

GameModule g4_star_sky = {
    .id = "g4_star_sky",
    .name = "点亮小星星",
    .stage = 2,
    .needs_drag = false,
    .init = g4_init,
    .on_tap = g4_on_tap,
    .on_drag = g4_on_drag,
    .render = g4_render,
    .on_tick = g4_on_tick,
    .age_range = "9-12月龄",
    .short_desc = "夜空指戳反馈",
    .intro = "深黑夜空搭配弯弯月亮，每次点击都会点亮一颗五角星，即时反馈感极强。",
    .how_to_play = "1. 宝宝点击屏幕任意处点亮星星，满12颗月亮会变大成笑脸庆祝并清空重来。\n2. 家长陪玩：边点边数「1颗、2颗…一闪一闪亮晶晶」。"
};
