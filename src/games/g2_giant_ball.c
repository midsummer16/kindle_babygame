#include "games/game_interface.h"
#include "gfx_draw.h"
#include "hal_display.h"
#include "hal_input.h"

#define BALL_RADIUS      180
#define HIT_RADIUS       240
#define ANIM_RING_MS     150U
#define ANIM_HINT_MS     180U

typedef enum {
    BALL_IDLE = 0,
    BALL_BURSTING,
    BALL_HINTING
} BallState;

static int s_quadrant = 0;
static int s_variant = 0; /* 0 = smiley, 1 = concentric rings */
static BallState s_state = BALL_IDLE;
static uint64_t s_anim_end_ms = 0;

static void quadrant_center(int q, int *cx, int *cy) {
    /* Comfortable margin inside 1072x1448 with r=180 */
    const int xs[4] = { 286, 786, 286, 786 };
    const int ys[4] = { 386, 386, 1062, 1062 };
    int idx = q & 3;
    *cx = xs[idx];
    *cy = ys[idx];
}

static void draw_ball(int cx, int cy, int r, int variant) {
    if (variant == 0) {
        gfx_draw_smiley(cx, cy, r, COLOR_BLACK, COLOR_WHITE);
    } else {
        gfx_fill_circle(cx, cy, r, COLOR_BLACK);
        gfx_fill_circle(cx, cy, (r * 72) / 100, COLOR_WHITE);
        gfx_fill_circle(cx, cy, (r * 46) / 100, COLOR_BLACK);
        gfx_fill_circle(cx, cy, (r * 22) / 100, COLOR_WHITE);
    }
}

static void draw_ball_burst(int cx, int cy) {
    gfx_draw_circle(cx, cy, BALL_RADIUS + 68, 16, COLOR_BLACK);
    gfx_draw_circle(cx, cy, BALL_RADIUS + 26, 20, COLOR_BLACK);
    gfx_fill_circle(cx, cy, BALL_RADIUS - 36, COLOR_BLACK);
    gfx_fill_star(cx, cy, BALL_RADIUS - 68, (BALL_RADIUS - 68) * 42 / 100, COLOR_WHITE);
}

static void g2_init(void) {
    s_quadrant = game_rand_range(0, 4);
    s_variant = 0;
    s_state = BALL_IDLE;
    s_anim_end_ms = 0;
}

static void g2_render(bool force_full_refresh) {
    gfx_clear(COLOR_WHITE);
    int cx = 0, cy = 0;
    quadrant_center(s_quadrant, &cx, &cy);
    if (s_state == BALL_BURSTING) {
        draw_ball_burst(cx, cy);
    } else if (s_state == BALL_HINTING) {
        gfx_draw_circle(cx, cy, BALL_RADIUS + 24, 14, COLOR_BLACK);
        draw_ball(cx, cy, BALL_RADIUS + 10, s_variant);
    } else {
        draw_ball(cx, cy, BALL_RADIUS, s_variant);
    }
    hal_display_flush(force_full_refresh ? REFRESH_FULL : REFRESH_PARTIAL);
}

static void g2_on_tap(int x, int y) {
    if (s_state == BALL_BURSTING) {
        /* Finish immediately if tapped again */
        int next = game_rand_range(0, 3);
        if (next >= s_quadrant) next++;
        s_quadrant = next;
        s_variant = (s_variant + 1) & 1;
        s_state = BALL_IDLE;
        g2_render(false);
        return;
    }

    int cx = 0, cy = 0;
    quadrant_center(s_quadrant, &cx, &cy);
    long long dx = (long long)x - cx;
    long long dy = (long long)y - cy;

    if (dx * dx + dy * dy <= (long long)HIT_RADIUS * HIT_RADIUS) {
        /* Hit! Show 1-frame expanding ring burst for 150ms */
        s_state = BALL_BURSTING;
        s_anim_end_ms = hal_now_ms() + ANIM_RING_MS;
        int span = (BALL_RADIUS + 84) * 2;
        int rx = cx - (BALL_RADIUS + 84);
        int ry = cy - (BALL_RADIUS + 84);
        gfx_fill_rect(rx, ry, span, span, COLOR_WHITE);
        draw_ball_burst(cx, cy);
        hal_display_flush_rect(rx, ry, span, span, REFRESH_FAST);
    } else {
        /* Blank tap: gentle enlarge/ring hint, zero penalty */
        s_state = BALL_HINTING;
        s_anim_end_ms = hal_now_ms() + ANIM_HINT_MS;
        int span = (BALL_RADIUS + 40) * 2;
        int rx = cx - (BALL_RADIUS + 40);
        int ry = cy - (BALL_RADIUS + 40);
        gfx_fill_rect(rx, ry, span, span, COLOR_WHITE);
        gfx_draw_circle(cx, cy, BALL_RADIUS + 24, 14, COLOR_BLACK);
        draw_ball(cx, cy, BALL_RADIUS + 10, s_variant);
        hal_display_flush_rect(rx, ry, span, span, REFRESH_FAST);
    }
}

static void g2_on_tick(uint64_t now_ms) {
    if (s_state == BALL_IDLE || now_ms < s_anim_end_ms) {
        return;
    }
    if (s_state == BALL_BURSTING) {
        int next = game_rand_range(0, 3);
        if (next >= s_quadrant) next++;
        s_quadrant = next;
        s_variant = (s_variant + 1) & 1;
        s_state = BALL_IDLE;
        g2_render(false);
    } else if (s_state == BALL_HINTING) {
        int cx = 0, cy = 0;
        quadrant_center(s_quadrant, &cx, &cy);
        s_state = BALL_IDLE;
        int span = (BALL_RADIUS + 40) * 2;
        int rx = cx - (BALL_RADIUS + 40);
        int ry = cy - (BALL_RADIUS + 40);
        gfx_fill_rect(rx, ry, span, span, COLOR_WHITE);
        draw_ball(cx, cy, BALL_RADIUS, s_variant);
        hal_display_flush_rect(rx, ry, span, span, REFRESH_FAST);
    }
}

static void g2_on_drag(int x, int y, bool is_start) {
    (void)x;
    (void)y;
    (void)is_start;
}

GameModule g2_giant_ball = {
    .id = "g2_giant_ball",
    .name = "大球捉迷藏",
    .stage = 1,
    .needs_drag = false,
    .init = g2_init,
    .on_tap = g2_on_tap,
    .on_drag = g2_on_drag,
    .render = g2_render,
    .on_tick = g2_on_tick,
    .age_range = "6-9月龄",
    .short_desc = "追视与大掌拍打",
    .intro = "纯白画面上只有一个巨大黑球，锻炼宝宝视线搜寻和手眼协调，命中范围已放宽。",
    .how_to_play = "1. 拍中大球会出现扩散圆环并跳到新位置；点空白大球会轻闪提示，不惩罚。\n2. 家长陪玩：引导「球球跑到哪里啦？拍拍它！」。"
};
