#include "games/game_interface.h"
#include "gfx_draw.h"
#include "hal_display.h"
#include "hal_input.h"
#include "assets/sprites_1bit.h"

#define DOT_R        54
#define TARGET_R     60
#define HIT_R        110
#define LINE_THICK   18
#define WIN_DELAY_MS 1500U
#define HINT_MS      200U

typedef struct {
    int x;
    int y;
} Pt;

typedef struct {
    int count;
    Pt pts[5];
    int kind; /* 0=triangle, 1=square, 2=house, 3=star, 4=fish */
} DotShape;

static const DotShape k_shapes[5] = {
    /* 0: Triangle (3 dots) */
    { 3, { { 536, 300 }, { 856, 1020 }, { 216, 1020 } }, 0 },
    /* 1: Square (4 dots) */
    { 4, { { 236, 424 }, { 836, 424 }, { 836, 1024 }, { 236, 1024 } }, 1 },
    /* 2: House (5 dots) */
    { 5, { { 536, 260 }, { 866, 560 }, { 810, 1090 }, { 262, 1090 }, { 206, 560 } }, 2 },
    /* 3: Star (5 dots - outer ring in pentagram order) */
    { 5, { { 536, 250 }, { 774, 1060 }, { 146, 560 }, { 926, 560 }, { 298, 1060 } }, 3 },
    /* 4: Fish (5 dots) */
    { 5, { { 196, 724 }, { 516, 424 }, { 866, 540 }, { 866, 908 }, { 516, 1024 } }, 4 }
};

static int s_shape_idx = 0;
static int s_next_dot = 0;
static bool s_won = false;
static uint64_t s_win_end_ms = 0;
static bool s_hint_flash = false;
static uint64_t s_hint_end_ms = 0;

static void draw_dot(int idx) {
    const DotShape *sh = &k_shapes[s_shape_idx];
    int px = sh->pts[idx].x;
    int py = sh->pts[idx].y;
    bool visited = (idx < s_next_dot);
    bool is_target = (!s_won && idx == s_next_dot);

    char label[4];
    label[0] = (char)('1' + idx);
    label[1] = '\0';

    if (visited) {
        gfx_fill_circle(px, py, DOT_R, COLOR_BLACK);
        gfx_draw_text_centered(px - DOT_R, py - DOT_R, DOT_R * 2, DOT_R * 2,
                               label, 2, COLOR_WHITE);
    } else if (is_target) {
        int outer = s_hint_flash ? (TARGET_R + 22) : (TARGET_R + 12);
        gfx_fill_circle(px, py, outer, COLOR_WHITE);
        gfx_draw_circle(px, py, outer, s_hint_flash ? 14 : 9, COLOR_BLACK);
        gfx_draw_circle(px, py, DOT_R - 4, 7, COLOR_BLACK);
        gfx_draw_text_centered(px - DOT_R, py - DOT_R, DOT_R * 2, DOT_R * 2,
                               label, 2, COLOR_BLACK);
    } else {
        gfx_fill_circle(px, py, DOT_R, COLOR_WHITE);
        gfx_draw_circle(px, py, DOT_R, 7, COLOR_BLACK);
        gfx_draw_text_centered(px - DOT_R, py - DOT_R, DOT_R * 2, DOT_R * 2,
                               label, 2, COLOR_BLACK);
    }
}

static void draw_completed_shape(void) {
    const DotShape *sh = &k_shapes[s_shape_idx];
    gfx_clear(COLOR_WHITE);
    gfx_draw_rounded_rect(48, 84, SCREEN_W - 96, SCREEN_H - 168, 36, 16, COLOR_BLACK);
    int cx = SCREEN_W / 2;
    int cy = 620;
    switch (sh->kind) {
        case 0:
            gfx_fill_triangle(cx, 280, 196, 860, 876, 860, COLOR_BLACK);
            break;
        case 1:
            gfx_fill_rect(cx - 260, cy - 260, 520, 520, COLOR_BLACK);
            break;
        case 2:
            gfx_draw_sprite_1bit(&SPRITE_HOUSE, cx - 256, cy - 256, 8, false,
                                 COLOR_BLACK, COLOR_WHITE, true);
            break;
        case 3:
            gfx_fill_star(cx, cy, 340, 145, COLOR_BLACK);
            break;
        case 4:
        default:
            gfx_draw_sprite_1bit(&SPRITE_FISH, cx - 256, cy - 256, 8, false,
                                 COLOR_BLACK, COLOR_WHITE, true);
            break;
    }
    gfx_fill_star(210, 230, 58, 24, COLOR_BLACK);
    gfx_fill_star(SCREEN_W - 210, 230, 58, 24, COLOR_BLACK);
    gfx_draw_smiley(cx, 1110, 110, COLOR_BLACK, COLOR_WHITE);
}

static void g16_init(void) {
    s_shape_idx = 0;
    s_next_dot = 0;
    s_won = false;
    s_win_end_ms = 0;
    s_hint_flash = false;
    s_hint_end_ms = 0;
}

static void g16_render(bool force_full_refresh) {
    if (s_won) {
        draw_completed_shape();
        hal_display_flush(REFRESH_FULL);
        return;
    }
    const DotShape *sh = &k_shapes[s_shape_idx];
    gfx_clear(COLOR_WHITE);

    /* Subtle dashed guide lines for all segments */
    for (int i = 0; i < sh->count; i++) {
        int j = (i + 1) % sh->count;
        gfx_draw_dashed_line(sh->pts[i].x, sh->pts[i].y,
                             sh->pts[j].x, sh->pts[j].y,
                             6, 20, 20, COLOR_LIGHT_GRAY);
    }
    /* Solid drawn segments */
    for (int i = 0; i + 1 < s_next_dot; i++) {
        gfx_draw_line_thick(sh->pts[i].x, sh->pts[i].y,
                            sh->pts[i + 1].x, sh->pts[i + 1].y,
                            LINE_THICK, COLOR_BLACK);
    }
    /* Draw dots on top */
    for (int i = 0; i < sh->count; i++) {
        draw_dot(i);
    }
    hal_display_flush(force_full_refresh ? REFRESH_FULL : REFRESH_PARTIAL);
}

static void advance_shape(void) {
    s_shape_idx = (s_shape_idx + 1) % 5;
    s_next_dot = 0;
    s_won = false;
    s_win_end_ms = 0;
    s_hint_flash = false;
    s_hint_end_ms = 0;
}

static void g16_on_tap(int x, int y) {
    if (s_won) {
        advance_shape();
        g16_render(true);
        return;
    }
    const DotShape *sh = &k_shapes[s_shape_idx];
    int tx = sh->pts[s_next_dot].x;
    int ty = sh->pts[s_next_dot].y;
    long long dx = (long long)x - tx;
    long long dy = (long long)y - ty;

    if (dx * dx + dy * dy <= (long long)HIT_R * HIT_R) {
        int prev = s_next_dot - 1;
        s_next_dot++;
        s_hint_flash = false;

        if (s_next_dot >= sh->count) {
            /* Completed all dots -> reveal full figure + smiley celebration */
            s_won = true;
            s_win_end_ms = hal_now_ms() + WIN_DELAY_MS;
            draw_completed_shape();
            hal_display_flush(REFRESH_FULL);
            return;
        }

        if (prev >= 0) {
            gfx_draw_line_thick(sh->pts[prev].x, sh->pts[prev].y, tx, ty,
                                LINE_THICK, COLOR_BLACK);
            draw_dot(prev);
        }
        draw_dot(s_next_dot - 1);
        draw_dot(s_next_dot);
        hal_display_flush(REFRESH_PARTIAL);
    } else {
        /* Gently pulse current target dot */
        s_hint_flash = true;
        s_hint_end_ms = hal_now_ms() + HINT_MS;
        draw_dot(s_next_dot);
        int span = (TARGET_R + 28) * 2;
        hal_display_flush_rect(tx - TARGET_R - 28, ty - TARGET_R - 28,
                               span, span, REFRESH_FAST);
    }
}

static void g16_on_tick(uint64_t now_ms) {
    if (s_hint_flash && now_ms >= s_hint_end_ms) {
        s_hint_flash = false;
        const DotShape *sh = &k_shapes[s_shape_idx];
        int tx = sh->pts[s_next_dot].x;
        int ty = sh->pts[s_next_dot].y;
        int span = (TARGET_R + 28) * 2;
        gfx_fill_rect(tx - TARGET_R - 28, ty - TARGET_R - 28, span, span, COLOR_WHITE);
        /* Redraw adjacent guide segments briefly around cleared box */
        int prev = (s_next_dot - 1 + sh->count) % sh->count;
        int next = (s_next_dot + 1) % sh->count;
        gfx_draw_dashed_line(tx, ty, sh->pts[next].x, sh->pts[next].y,
                             6, 20, 20, COLOR_LIGHT_GRAY);
        if (s_next_dot > 0) {
            gfx_draw_line_thick(sh->pts[prev].x, sh->pts[prev].y, tx, ty,
                                LINE_THICK, COLOR_BLACK);
        }
        draw_dot(s_next_dot);
        hal_display_flush_rect(tx - TARGET_R - 28, ty - TARGET_R - 28,
                               span, span, REFRESH_FAST);
    }
    if (s_won && now_ms >= s_win_end_ms) {
        advance_shape();
        g16_render(true);
    }
}

static void g16_on_drag(int x, int y, bool is_start) {
    (void)x;
    (void)y;
    (void)is_start;
}

GameModule g16_connect_dots = {
    .id = "g16_connect_dots",
    .name = "点点连成画",
    .stage = 4,
    .needs_drag = false,
    .init = g16_init,
    .on_tap = g16_on_tap,
    .on_drag = g16_on_drag,
    .render = g16_render,
    .on_tick = g16_on_tick,
    .age_range = "18-24月龄+",
    .short_desc = "按数字连线成画",
    .intro = "内置三角形、正方形、小房子、五角星和小鱼5种连线图案，衔接数序与图形认知。",
    .how_to_play = "1. 按顺序点击双圈高亮的数字圆点(1->2->3…)，全部连完瞬间变成完整图案与笑脸！\n2. 家长陪玩：「连好啦！哇，是一座小房子！」"
};
