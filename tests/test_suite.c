#include "games/game_interface.h"
#include "gfx_draw.h"
#include "hal_display.h"
#include "hal_input.h"
#include "parent_ui.h"
#include "assets/font_simple.h"
#include "assets/sprites_1bit.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Simple xorshift32 PRNG for tests (matches main.c) */
static uint32_t s_rng = 0x12345678U;
void game_srand(uint32_t seed) { s_rng = seed ? seed : 0x12345678U; }
uint32_t game_rand_u32(void) {
    uint32_t x = s_rng;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    s_rng = x;
    return x;
}
int game_rand_range(int lo, int hi) {
    return (hi <= lo) ? lo : (lo + (int)(game_rand_u32() % (uint32_t)(hi - lo)));
}

static GameModule *const k_games[GAME_COUNT] = {
    &g1_tap_flip,
    &g2_giant_ball,
    &g9_day_night,
    &g3_peekaboo,
    &g4_star_sky,
    &g10_bubble_pop,
    &g5_finger_draw,
    &g6_two_choice,
    &g11_sticker_stamp,
    &g12_feed_animal,
    &g7_odd_one_out,
    &g8_rabbit_maze,
    &g13_shadow_match,
    &g14_memory_flip,
    &g15_size_order,
    &g16_connect_dots
};

static int count_non_white(int x, int y, int w, int h) {
    const uint8_t *buf = hal_display_canvas();
    int cnt = 0;
    for (int py = y; py < y + h; py++) {
        for (int px = x; px < x + w; px++) {
            if (px >= 0 && px < SCREEN_W && py >= 0 && py < SCREEN_H) {
                if (buf[py * SCREEN_W + px] != COLOR_WHITE) cnt++;
            }
        }
    }
    return cnt;
}

static void test_display_auto_full_refresh(void) {
    assert(hal_display_init() == 0);
    hal_mock_display_reset_stats();
    for (int i = 0; i < 9; i++) {
        hal_display_flush_rect(10, 10, 100, 100, REFRESH_PARTIAL);
    }
    assert(hal_mock_display_partial_count() == 9);
    assert(hal_mock_display_full_count() == 0);
    assert(hal_display_partial_count() == 9);

    hal_display_flush_rect(10, 10, 100, 100, REFRESH_PARTIAL);
    assert(hal_mock_display_full_count() == 1);
    assert(hal_display_partial_count() == 0);

    hal_display_flush_rect(0, 0, 50, 50, REFRESH_PARTIAL);
    assert(hal_display_partial_count() == 1);
    hal_display_flush(REFRESH_FULL);
    assert(hal_display_partial_count() == 0);
    printf("[PASS] test_display_auto_full_refresh\n");
}

static void test_input_debounce_drag_and_parent_trigger(void) {
    InputEvent ev;
    hal_input_reset_gestures();

    /* 1. 280ms tap debounce */
    assert(hal_input_process_touch(true, 500, 500, 1000, false, true, &ev));
    assert(ev.type == INPUT_TAP && ev.x == 500 && ev.y == 500);
    assert(!hal_input_process_touch(false, 500, 500, 1050, false, true, &ev));
    assert(!hal_input_process_touch(true, 520, 520, 1200, false, true, &ev));
    assert(!hal_input_process_touch(false, 520, 520, 1220, false, true, &ev));
    assert(hal_input_process_touch(true, 540, 540, 1280, false, true, &ev));
    assert(ev.type == INPUT_TAP && ev.x == 540 && ev.y == 540);

    /* 2. Drag mode bypasses 280ms debounce and respects 8px threshold */
    hal_input_reset_gestures();
    assert(hal_input_process_touch(true, 300, 300, 2000, true, true, &ev));
    assert(ev.type == INPUT_DRAG && ev.is_start == true);
    assert(!hal_input_process_touch(true, 305, 300, 2010, true, true, &ev));
    assert(hal_input_process_touch(true, 308, 300, 2020, true, true, &ev));
    assert(ev.type == INPUT_DRAG && ev.is_start == false && ev.x == 308);
    assert(!hal_input_process_touch(false, 308, 300, 2030, true, true, &ev));
    assert(hal_input_process_touch(true, 400, 400, 2050, true, true, &ev));
    assert(ev.type == INPUT_DRAG && ev.is_start == true && ev.x == 400);

    /* 3. Parent trigger: 5 taps inside 160x160 with <1200ms gap */
    hal_input_reset_gestures();
    uint64_t t = 5000;
    for (int i = 0; i < 4; i++) {
        bool emitted = hal_input_process_touch(true, 40, 40, t, false, true, &ev);
        if (emitted) assert(ev.type == INPUT_TAP);
        hal_input_process_touch(false, 40, 40, t + 40, false, true, &ev);
        t += 150;
    }
    assert(hal_input_process_touch(true, 100, 100, t, false, true, &ev));
    assert(ev.type == INPUT_PARENT_TRIGGER);

    /* 4. Negative: tap outside resets count */
    hal_input_reset_gestures();
    t = 10000;
    for (int i = 0; i < 3; i++) {
        hal_input_process_touch(true, 50, 50, t, false, true, &ev);
        hal_input_process_touch(false, 50, 50, t + 30, false, true, &ev);
        t += 300;
    }
    hal_input_process_touch(true, 200, 50, t, false, true, &ev);
    hal_input_process_touch(false, 200, 50, t + 30, false, true, &ev);
    t += 300;
    for (int i = 0; i < 4; i++) {
        assert(hal_input_process_touch(true, 50, 50, t, false, true, &ev));
        assert(ev.type != INPUT_PARENT_TRIGGER);
        hal_input_process_touch(false, 50, 50, t + 30, false, true, &ev);
        t += 300;
    }
    assert(hal_input_process_touch(true, 50, 50, t, false, true, &ev));
    assert(ev.type == INPUT_PARENT_TRIGGER);

    /* 5. Negative: gap >= 1200ms resets count */
    hal_input_reset_gestures();
    t = 20000;
    for (int i = 0; i < 4; i++) {
        hal_input_process_touch(true, 30, 30, t, false, true, &ev);
        hal_input_process_touch(false, 30, 30, t + 30, false, true, &ev);
        t += 300;
    }
    t += 1500;
    assert(hal_input_process_touch(true, 30, 30, t, false, true, &ev));
    assert(ev.type != INPUT_PARENT_TRIGGER);

    printf("[PASS] test_input_debounce_drag_and_parent_trigger\n");
}

static void test_gfx_primitives(void) {
    assert(hal_display_init() == 0);
    gfx_clear(COLOR_WHITE);

    gfx_fill_rect(-50, -50, 120, 120, COLOR_BLACK);
    gfx_draw_rect(SCREEN_W - 20, SCREEN_H - 20, 100, 100, 10, COLOR_BLACK);
    gfx_fill_circle(-10, -10, 40, COLOR_BLACK);
    gfx_draw_line_thick(-20, 100, SCREEN_W + 20, 100, 16, COLOR_BLACK);
    gfx_draw_dashed_line(10, 200, 400, 200, 6, 20, 20, COLOR_MID_GRAY);
    gfx_invert_rect(-10, -10, 40, 40);

    gfx_clear(COLOR_WHITE);
    gfx_draw_sprite_1bit(&SPRITE_FISH, 100, 100, 2, false, COLOR_BLACK, COLOR_WHITE, true);
    int left_sum_a = count_non_white(100, 100, 64, 128);
    int right_sum_a = count_non_white(164, 100, 64, 128);

    gfx_clear(COLOR_WHITE);
    gfx_draw_sprite_1bit(&SPRITE_FISH, 100, 100, 2, true, COLOR_BLACK, COLOR_WHITE, true);
    int left_sum_b = count_non_white(100, 100, 64, 128);
    int right_sum_b = count_non_white(164, 100, 64, 128);
    assert(left_sum_a == right_sum_b);
    assert(right_sum_a == left_sum_b);

    gfx_clear(COLOR_WHITE);
    gfx_fill_rect(200, 200, 100, 100, 0x33);
    gfx_invert_rect(200, 200, 100, 100);
    assert(hal_display_canvas()[250 * SCREEN_W + 250] == (0xFF - 0x33));
    gfx_invert_rect(200, 200, 100, 100);
    assert(hal_display_canvas()[250 * SCREEN_W + 250] == 0x33);

    printf("[PASS] test_gfx_primitives\n");
}

static bool has_cjk_cp(uint32_t cp) {
    for (int i = 0; i < FONT_CJK_COUNT; i++) {
        if (k_cjk_glyphs[i].codepoint == cp) return true;
    }
    return false;
}

static uint32_t next_cp(const char **p) {
    const unsigned char *s = (const unsigned char *)(*p);
    if (!*s) return 0;
    if (s[0] < 0x80) { *p += 1; return s[0]; }
    if ((s[0] & 0xE0) == 0xC0) { uint32_t c = ((uint32_t)(s[0] & 0x1F) << 6) | (s[1] & 0x3F); *p += 2; return c; }
    if ((s[0] & 0xF0) == 0xE0) { uint32_t c = ((uint32_t)(s[0] & 0x0F) << 12) | ((uint32_t)(s[1] & 0x3F) << 6) | (s[2] & 0x3F); *p += 3; return c; }
    *p += 1; return '?';
}

static void assert_all_glyphs(const char *label, const char *text) {
    if (!text) return;
    const char *p = text;
    uint32_t cp;
    while ((cp = next_cp(&p)) != 0) {
        if (cp >= 0x80 && !has_cjk_cp(cp)) {
            fprintf(stderr, "Missing glyph U+%04X in [%s]: %s\n", cp, label, text);
            assert(0);
        }
    }
}

static void test_font_coverage(void) {
    const char *ui_strings[] = {
        "家长控制面板", "已玩: 00 分钟  建议休息!", "已玩: 00 分钟  (共 16 款游戏)",
        "阶段一", "阶段二", "阶段三", "阶段四",
        "阶段一 · 6-9月龄  (点卡片即玩，点右侧「说明」看玩法)",
        "阶段二 · 9-12月龄 (点卡片即玩，点右侧「说明」看玩法)",
        "阶段三 · 12-18月龄 (点卡片即玩，点右侧「说明」看玩法)",
        "阶段四 · 18-24月龄+ (点卡片即玩，点右侧「说明」看玩法)",
        "说明", "背光: 关", "背光: 微亮", "手动全刷清残影",
        "重置当前游戏", "返回游戏", "当前游戏玩法说明", "安全退出到桌面",
        "玩法与介绍 (01 / 16)", "游戏介绍", "玩法与亲子引导",
        "上一款", "立即游玩", "下一款", "返回家长控制面板",
        "小兔吃萝卜!", "点击屏幕继续下一关"
    };
    for (size_t i = 0; i < sizeof(ui_strings) / sizeof(ui_strings[0]); i++) {
        assert_all_glyphs("ui", ui_strings[i]);
    }
    for (int i = 0; i < GAME_COUNT; i++) {
        const GameModule *g = k_games[i];
        assert(g->name && g->age_range && g->short_desc && g->intro && g->how_to_play);
        assert_all_glyphs(g->id, g->name);
        assert_all_glyphs(g->id, g->age_range);
        assert_all_glyphs(g->id, g->short_desc);
        assert_all_glyphs(g->id, g->intro);
        assert_all_glyphs(g->id, g->how_to_play);
    }
    printf("[PASS] test_font_coverage (all 16 games + UI + guides)\n");
}

static void solve_current_maze(void) {
    int n = g8_maze_grid_size();
    bool vis[4][4] = {{false}};
    int pr[16], pc[16], sp = 0;
    pr[0] = 0; pc[0] = 0; sp = 1; vis[0][0] = true;
    const int dr[4] = {-1, 0, 1, 0}, dc[4] = {0, 1, 0, -1};
    while (sp > 0) {
        int r = pr[sp - 1], c = pc[sp - 1];
        if (r == n - 1 && c == n - 1) break;
        bool moved = false;
        for (int d = 0; d < 4; d++) {
            int nr = r + dr[d], nc = c + dc[d];
            if (nr >= 0 && nr < n && nc >= 0 && nc < n &&
                !vis[nr][nc] && g8_maze_is_open(r, c, nr, nc)) {
                vis[nr][nc] = true;
                pr[sp] = nr; pc[sp] = nc; sp++;
                moved = true;
                break;
            }
        }
        if (!moved) sp--;
    }
    assert(sp > 0 && pr[sp - 1] == n - 1 && pc[sp - 1] == n - 1);
    for (int i = 1; i < sp; i++) {
        int cx = 0, cy = 0;
        g8_maze_cell_center(pr[i], pc[i], &cx, &cy);
        g8_rabbit_maze.on_tap(cx, cy);
    }
}

static void test_maze_1000_seeds(void) {
    assert(hal_display_init() == 0);
    for (uint32_t seed = 1; seed <= 1000; seed++) {
        game_srand(seed * 2654435761U + 7U);
        g8_rabbit_maze.init();
        assert(g8_maze_grid_size() == 3);
        assert(g8_maze_verify_solvable());
        if (seed <= 25) {
            for (int lvl = 0; lvl < 6; lvl++) {
                int expected_n = (lvl < 3) ? 3 : 4;
                assert(g8_maze_grid_size() == expected_n);
                assert(g8_maze_verify_solvable());
                solve_current_maze();
                g8_rabbit_maze.on_tap(500, 500);
            }
        }
    }
    for (int i = 0; i < 4; i++) {
        g8_rabbit_maze.on_tap(500, 500);
        solve_current_maze();
        g8_rabbit_maze.on_tap(500, 500);
    }
    assert(g8_maze_grid_size() == 4);
    assert(g8_maze_verify_solvable());
    printf("[PASS] test_maze_1000_seeds (1000x 3x3 + 25x6 full playthroughs + 4x4)\n");
}

static void test_all_16_games_and_parent_ui(void) {
    assert(hal_display_init() == 0);
    hal_mock_set_time_ms(1000);
    game_srand(42U);

    /* Smoke-test init + render + tap + tick on all 16 games */
    for (int i = 0; i < GAME_COUNT; i++) {
        GameModule *g = k_games[i];
        g->init();
        g->render(true);
        g->on_tap(536, 724);
        if (g->on_tick) {
            hal_mock_advance_ms(300);
            g->on_tick(hal_now_ms());
        }
    }

    /* G1: 8 taps trigger auto full refresh */
    g1_tap_flip.init();
    g1_tap_flip.render(true);
    hal_mock_display_reset_stats();
    for (int i = 0; i < 8; i++) g1_tap_flip.on_tap(500, 500);
    assert(hal_mock_display_full_count() >= 1);

    /* G5: double-tap eraser clears canvas */
    g5_finger_draw.init();
    g5_finger_draw.render(true);
    g5_finger_draw.on_drag(300, 300, true);
    g5_finger_draw.on_drag(600, 600, false);
    assert(count_non_white(400, 400, 100, 100) > 100);
    g5_finger_draw.on_drag(980, 1360, true);
    assert(count_non_white(400, 400, 100, 100) > 100);
    hal_mock_advance_ms(400);
    g5_finger_draw.on_drag(980, 1360, true);
    assert(count_non_white(400, 400, 100, 100) == 0);

    /* G9: Day & Night 6 flips trigger full refresh */
    g9_day_night.init();
    g9_day_night.render(true);
    hal_mock_display_reset_stats();
    for (int i = 0; i < 6; i++) g9_day_night.on_tap(500, 700);
    assert(hal_mock_display_full_count() >= 1);

    /* G11: Sticker stamp draws ink on canvas & double-tap eraser clears */
    g11_sticker_stamp.init();
    g11_sticker_stamp.render(true);
    g11_sticker_stamp.on_tap(400, 500);
    assert(count_non_white(300, 400, 200, 200) > 500);
    g11_sticker_stamp.on_tap(960, 1340); /* arm eraser */
    assert(count_non_white(300, 400, 200, 200) > 500);
    hal_mock_advance_ms(400);
    g11_sticker_stamp.on_tap(960, 1340); /* confirm clear */
    assert(count_non_white(300, 400, 200, 200) == 0);

    /* G16: Connect triangle dots completes and advances */
    g16_connect_dots.init();
    g16_connect_dots.render(true);
    g16_connect_dots.on_tap(536, 300);
    g16_connect_dots.on_tap(856, 1020);
    g16_connect_dots.on_tap(216, 1020);
    hal_mock_advance_ms(1600);
    g16_connect_dots.on_tick(hal_now_ms());

    /* Parent UI tabbed navigation + per-game Guide hit testing */
    parent_ui_render(k_games, GAME_COUNT, 0, 1, 120, 0);
    ParentAction a = parent_ui_handle_tap(k_games, GAME_COUNT, 1, 0, 600, 200);
    assert(a.type == PARENT_ACTION_SELECT_STAGE && a.index == 3);

    a = parent_ui_handle_tap(k_games, GAME_COUNT, 4, 10, 200, 400);
    assert(a.type == PARENT_ACTION_SWITCH_GAME && a.index == 10); /* g7_odd_one_out */

    /* Right-side Guide strip on card slot 0 in Stage 4 */
    a = parent_ui_handle_tap(k_games, GAME_COUNT, 4, 10, 470, 400);
    assert(a.type == PARENT_ACTION_OPEN_GUIDE && a.index == 10);

    /* Bottom controls */
    a = parent_ui_handle_tap(k_games, GAME_COUNT, 4, 10, 200, 1060);
    assert(a.type == PARENT_ACTION_TOGGLE_LIGHT);
    a = parent_ui_handle_tap(k_games, GAME_COUNT, 4, 10, 700, 1060);
    assert(a.type == PARENT_ACTION_FULL_REFRESH);
    a = parent_ui_handle_tap(k_games, GAME_COUNT, 4, 10, 200, 1190);
    assert(a.type == PARENT_ACTION_RESET_GAME);
    a = parent_ui_handle_tap(k_games, GAME_COUNT, 4, 10, 700, 1190);
    assert(a.type == PARENT_ACTION_CLOSE);
    a = parent_ui_handle_tap(k_games, GAME_COUNT, 4, 10, 200, 1320);
    assert(a.type == PARENT_ACTION_OPEN_GUIDE && a.index == 10);
    a = parent_ui_handle_tap(k_games, GAME_COUNT, 4, 10, 700, 1320);
    assert(a.type == PARENT_ACTION_EXIT);

    /* Guide page buttons */
    parent_ui_render_guide(k_games, GAME_COUNT, 10);
    assert(parent_ui_guide_handle_tap(200, 1160).type == PARENT_ACTION_GUIDE_PREV);
    assert(parent_ui_guide_handle_tap(500, 1160).type == PARENT_ACTION_GUIDE_PLAY);
    assert(parent_ui_guide_handle_tap(850, 1160).type == PARENT_ACTION_GUIDE_NEXT);
    assert(parent_ui_guide_handle_tap(500, 1300).type == PARENT_ACTION_GUIDE_BACK);

    printf("[PASS] test_all_16_games_and_parent_ui\n");
}

int main(void) {
    test_display_auto_full_refresh();
    test_input_debounce_drag_and_parent_trigger();
    test_gfx_primitives();
    test_font_coverage();
    test_maze_1000_seeds();
    test_all_16_games_and_parent_ui();
    printf("ALL TESTS PASSED\n");
    return 0;
}
