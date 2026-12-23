#include "games/game_interface.h"
#include "gfx_draw.h"
#include "hal_display.h"
#include "assets/sprites_1bit.h"

/* Stage 1: Day & Night toggle */
static bool s_is_night = false;
static int s_toggle_count = 0;

static void draw_switch_pill(bool is_night) {
    int pw = 360;
    int ph = 152;
    int px = (SCREEN_W - pw) / 2;
    int py = 590;
    uint8_t fg = is_night ? COLOR_WHITE : COLOR_BLACK;
    uint8_t bg = is_night ? COLOR_BLACK : COLOR_WHITE;

    gfx_fill_rounded_rect(px, py, pw, ph, ph / 2, bg);
    gfx_draw_rounded_rect(px, py, pw, ph, ph / 2, 16, fg);

    int knob_r = 56;
    int knob_x = is_night ? (px + pw - ph / 2) : (px + ph / 2);
    int knob_y = py + ph / 2;
    gfx_fill_circle(knob_x, knob_y, knob_r, fg);
    if (is_night) {
        /* Crescent detail on night knob */
        gfx_fill_circle(knob_x - 16, knob_y - 10, 42, bg);
    } else {
        /* Sun dot detail on day knob */
        gfx_fill_circle(knob_x, knob_y, 20, bg);
    }
}

static void g9_init(void) {
    s_is_night = false;
    s_toggle_count = 0;
}

static void g9_render(bool force_full_refresh) {
    uint8_t bg = s_is_night ? COLOR_BLACK : COLOR_WHITE;
    uint8_t fg = s_is_night ? COLOR_WHITE : COLOR_BLACK;
    gfx_clear(bg);

    if (!s_is_night) {
        /* Daytime scene: Sun + Cloud + Bird + Awake Cat */
        gfx_draw_sprite_1bit(&SPRITE_SUN, 84, 96, 5, false, fg, bg, true);
        gfx_draw_sprite_1bit(&SPRITE_CLOUD, 592, 118, 5, false, fg, bg, true);
        gfx_draw_sprite_1bit(&SPRITE_BIRD, 420, 316, 3, false, fg, bg, true);
        draw_switch_pill(false);
        /* Horizon line + Awake cat */
        gfx_fill_rect(64, 1272, SCREEN_W - 128, 12, fg);
        gfx_draw_sprite_1bit(&SPRITE_CAT, (SCREEN_W - 384) / 2, 868, 6, false, fg, bg, true);
    } else {
        /* Nighttime scene: Crescent moon + Stars + Sleeping Cat */
        gfx_draw_crescent_moon(800, 260, 146, fg, bg);
        gfx_fill_star(220, 210, 72, 30, fg);
        gfx_fill_star(460, 160, 46, 20, fg);
        gfx_fill_star(160, 460, 44, 18, fg);
        gfx_fill_star(900, 480, 40, 16, fg);
        draw_switch_pill(true);
        /* Horizon line + Sleeping cat */
        gfx_fill_rect(64, 1272, SCREEN_W - 128, 12, fg);
        gfx_draw_sprite_1bit(&SPRITE_SLEEP_CAT, (SCREEN_W - 384) / 2, 868, 6, false, fg, bg, true);
    }

    if (force_full_refresh || (s_toggle_count > 0 && (s_toggle_count % 6) == 0)) {
        hal_display_flush(REFRESH_FULL);
    } else {
        hal_display_flush(REFRESH_FAST);
    }
}

static void g9_on_tap(int x, int y) {
    (void)x;
    (void)y;
    s_is_night = !s_is_night;
    s_toggle_count++;
    g9_render(false);
}

static void g9_on_drag(int x, int y, bool is_start) {
    (void)x;
    (void)y;
    (void)is_start;
}

GameModule g9_day_night = {
    .id = "g9_day_night",
    .name = "日夜开关",
    .stage = 1,
    .needs_drag = false,
    .init = g9_init,
    .on_tap = g9_on_tap,
    .on_drag = g9_on_drag,
    .render = g9_render,
    .on_tick = 0,
    .age_range = "6-9月龄",
    .short_desc = "昼夜反色开关",
    .intro = "利用墨水屏整屏黑白翻转建立开/关因果认知，同时帮助宝宝认识白天与黑夜。",
    .how_to_play = "1. 拍打屏幕中央开关或任意处，在白天（太阳小猫）与黑夜（月亮睡觉猫）间切换。\n2. 家长陪玩：「关灯啦，嘘，小猫睡觉啦 / 天亮啦，起床咯！」"
};
