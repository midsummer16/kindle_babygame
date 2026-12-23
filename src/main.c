#include "games/game_interface.h"
#include "hal_display.h"
#include "hal_input.h"
#include "parent_ui.h"

#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Simple xorshift32 PRNG shared across games (zero heap allocation) */
static uint32_t s_rng_state = 0x5A17C3E9U;

void game_srand(uint32_t seed) {
    s_rng_state = (seed != 0U) ? seed : 0x5A17C3E9U;
}

uint32_t game_rand_u32(void) {
    uint32_t x = s_rng_state;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    s_rng_state = x;
    return x;
}

int game_rand_range(int lo, int hi_exclusive) {
    if (hi_exclusive <= lo) {
        return lo;
    }
    uint32_t span = (uint32_t)(hi_exclusive - lo);
    return lo + (int)(game_rand_u32() % span);
}

static GameModule *const k_games[GAME_COUNT] = {
    /* Stage 1: 6-9 months */
    &g1_tap_flip,
    &g2_giant_ball,
    &g9_day_night,
    /* Stage 2: 9-12 months */
    &g3_peekaboo,
    &g4_star_sky,
    &g10_bubble_pop,
    /* Stage 3: 12-18 months */
    &g5_finger_draw,
    &g6_two_choice,
    &g11_sticker_stamp,
    &g12_feed_animal,
    /* Stage 4: 18-24+ months */
    &g7_odd_one_out,
    &g8_rabbit_maze,
    &g13_shadow_match,
    &g14_memory_flip,
    &g15_size_order,
    &g16_connect_dots
};

#ifndef HOST_BUILD
static volatile sig_atomic_t s_running = 1;

static void handle_signal(int sig) {
    (void)sig;
    s_running = 0;
}
#endif

#ifdef HOST_BUILD
static int dump_all_previews(const char *dir) {
    char path[512];
    if (hal_display_init() != 0) {
        return 1;
    }
    hal_mock_set_time_ms(1000ULL);
    game_srand(20261222U);

    /* G9: Day & Night */
    g9_day_night.init();
    g9_day_night.render(true);
    snprintf(path, sizeof(path), "%s/g9_day.pgm", dir);
    hal_display_save_pgm(path);
    g9_day_night.on_tap(500, 700);
    snprintf(path, sizeof(path), "%s/g9_night.pgm", dir);
    hal_display_save_pgm(path);

    /* G10: Bubble Pop */
    g10_bubble_pop.init();
    g10_bubble_pop.render(true);
    snprintf(path, sizeof(path), "%s/g10_bubbles.pgm", dir);
    hal_display_save_pgm(path);

    /* G11: Sticker Stamp (stamp several sprites) */
    g11_sticker_stamp.init();
    g11_sticker_stamp.render(true);
    g11_sticker_stamp.on_tap(260, 1020); /* cat */
    g11_sticker_stamp.on_tap(260, 1340); /* select duck */
    g11_sticker_stamp.on_tap(560, 1030);
    g11_sticker_stamp.on_tap(430, 1340); /* select car */
    g11_sticker_stamp.on_tap(820, 1020);
    g11_sticker_stamp.on_tap(600, 1340); /* select flower */
    g11_sticker_stamp.on_tap(360, 420);
    g11_sticker_stamp.on_tap(770, 1340); /* select heart */
    g11_sticker_stamp.on_tap(720, 360);
    snprintf(path, sizeof(path), "%s/g11_stamps.pgm", dir);
    hal_display_save_pgm(path);

    /* G12: Feed Animal */
    g12_feed_animal.init();
    g12_feed_animal.render(true);
    snprintf(path, sizeof(path), "%s/g12_feed.pgm", dir);
    hal_display_save_pgm(path);

    /* G13: Shadow Match */
    g13_shadow_match.init();
    g13_shadow_match.render(true);
    snprintf(path, sizeof(path), "%s/g13_shadow.pgm", dir);
    hal_display_save_pgm(path);

    /* G14: Memory Flip (2 face up) */
    g14_memory_flip.init();
    g14_memory_flip.render(true);
    g14_memory_flip.on_tap(250, 350);
    g14_memory_flip.on_tap(750, 1000);
    snprintf(path, sizeof(path), "%s/g14_memory.pgm", dir);
    hal_display_save_pgm(path);

    /* G15: Size Order */
    g15_size_order.init();
    g15_size_order.render(true);
    snprintf(path, sizeof(path), "%s/g15_size.pgm", dir);
    hal_display_save_pgm(path);

    /* G16: Connect the Dots (house shape partially connected) */
    g16_connect_dots.init();
    g16_connect_dots.on_tap(536, 300);
    g16_connect_dots.on_tap(856, 1020);
    g16_connect_dots.on_tap(216, 1020); /* wins triangle */
    g16_connect_dots.on_tap(500, 500);  /* square */
    g16_connect_dots.on_tap(236, 424);
    g16_connect_dots.on_tap(836, 424);
    g16_connect_dots.on_tap(836, 1024);
    g16_connect_dots.on_tap(236, 1024); /* wins square */
    g16_connect_dots.on_tap(500, 500);  /* house */
    g16_connect_dots.on_tap(536, 260);  /* dot 1 */
    g16_connect_dots.on_tap(866, 560);  /* dot 2 */
    snprintf(path, sizeof(path), "%s/g16_dots.pgm", dir);
    hal_display_save_pgm(path);

    /* Parent UI: Stage 3 tab & Stage 4 tab (with >10min warning) */
    parent_ui_render(k_games, GAME_COUNT, 6, 3, 240ULL, 0);
    snprintf(path, sizeof(path), "%s/parent_s3.pgm", dir);
    hal_display_save_pgm(path);

    parent_ui_render(k_games, GAME_COUNT, 12, 4, 720ULL, 4);
    snprintf(path, sizeof(path), "%s/parent_s4_rest.pgm", dir);
    hal_display_save_pgm(path);

    /* Guide pages: sample Stage 1 (g9) and Stage 4 (g16) */
    parent_ui_render_guide(k_games, GAME_COUNT, 2);
    snprintf(path, sizeof(path), "%s/guide_g9.pgm", dir);
    hal_display_save_pgm(path);

    parent_ui_render_guide(k_games, GAME_COUNT, 15);
    snprintf(path, sizeof(path), "%s/guide_g16.pgm", dir);
    hal_display_save_pgm(path);

    hal_display_close();
    printf("Dumped preview PGMs into %s\n", dir);
    return 0;
}
#endif

int main(int argc, char **argv) {
#ifdef HOST_BUILD
    if (argc >= 3 && strcmp(argv[1], "--dump-all") == 0) {
        return dump_all_previews(argv[2]);
    }
    printf("Usage: %s --dump-all <output_dir>\n", argv[0]);
    return 0;
#else
    (void)argc;
    (void)argv;

    signal(SIGINT, handle_signal);
    signal(SIGTERM, handle_signal);

    if (hal_display_init() != 0) {
        fprintf(stderr, "Failed to initialize display HAL\n");
        return 1;
    }

    DisplayTouchQuirks quirks;
    hal_display_get_touch_quirks(&quirks);
    if (hal_input_init(&quirks) != 0) {
        fprintf(stderr, "Failed to initialize touch input HAL\n");
        hal_display_close();
        return 1;
    }

    uint64_t start_ms = hal_now_ms();
    game_srand((uint32_t)(start_ms ^ 0xA5A5F0F0U));

    int current_idx = 0;
    bool in_parent_ui = false;
    bool in_guide = false;
    int selected_stage = k_games[0]->stage;
    int guide_idx = 0;
    uint64_t last_parent_min = 0;

    k_games[current_idx]->init();
    k_games[current_idx]->render(true);

    while (s_running) {
        GameModule *cur = k_games[current_idx];
        InputEvent ev;
        bool got = hal_input_poll(!in_parent_ui && cur->needs_drag,
                                  !in_parent_ui,
                                  50,
                                  &ev);
        uint64_t now_ms = hal_now_ms();

        if (got) {
            if (ev.type == INPUT_PARENT_TRIGGER) {
                in_parent_ui = true;
                in_guide = false;
                selected_stage = cur->stage;
                hal_input_reset_gestures();
                uint64_t elapsed_sec = (now_ms >= start_ms) ? ((now_ms - start_ms) / 1000ULL) : 0;
                last_parent_min = elapsed_sec / 60ULL;
                parent_ui_render(k_games, GAME_COUNT, current_idx,
                                 selected_stage, elapsed_sec, hal_get_frontlight());
                continue;
            }

            if (in_parent_ui && ev.type == INPUT_TAP) {
                uint64_t elapsed_sec = (now_ms >= start_ms) ? ((now_ms - start_ms) / 1000ULL) : 0;
                if (in_guide) {
                    ParentAction act = parent_ui_guide_handle_tap(ev.x, ev.y);
                    switch (act.type) {
                        case PARENT_ACTION_GUIDE_PREV:
                            guide_idx = (guide_idx + GAME_COUNT - 1) % GAME_COUNT;
                            parent_ui_render_guide(k_games, GAME_COUNT, guide_idx);
                            break;
                        case PARENT_ACTION_GUIDE_NEXT:
                            guide_idx = (guide_idx + 1) % GAME_COUNT;
                            parent_ui_render_guide(k_games, GAME_COUNT, guide_idx);
                            break;
                        case PARENT_ACTION_GUIDE_PLAY:
                            current_idx = guide_idx;
                            selected_stage = k_games[current_idx]->stage;
                            in_guide = false;
                            in_parent_ui = false;
                            hal_input_reset_gestures();
                            k_games[current_idx]->init();
                            k_games[current_idx]->render(true);
                            break;
                        case PARENT_ACTION_GUIDE_BACK:
                            in_guide = false;
                            selected_stage = k_games[guide_idx]->stage;
                            parent_ui_render(k_games, GAME_COUNT, current_idx,
                                             selected_stage, elapsed_sec, hal_get_frontlight());
                            break;
                        default:
                            break;
                    }
                } else {
                    ParentAction act = parent_ui_handle_tap(k_games, GAME_COUNT,
                                                            selected_stage, current_idx,
                                                            ev.x, ev.y);
                    switch (act.type) {
                        case PARENT_ACTION_SELECT_STAGE:
                            selected_stage = act.index;
                            parent_ui_render(k_games, GAME_COUNT, current_idx,
                                             selected_stage, elapsed_sec, hal_get_frontlight());
                            break;
                        case PARENT_ACTION_OPEN_GUIDE:
                            guide_idx = act.index;
                            in_guide = true;
                            parent_ui_render_guide(k_games, GAME_COUNT, guide_idx);
                            break;
                        case PARENT_ACTION_SWITCH_GAME:
                            current_idx = act.index;
                            selected_stage = k_games[current_idx]->stage;
                            in_parent_ui = false;
                            hal_input_reset_gestures();
                            k_games[current_idx]->init();
                            k_games[current_idx]->render(true);
                            break;
                        case PARENT_ACTION_RESET_GAME:
                            in_parent_ui = false;
                            hal_input_reset_gestures();
                            k_games[current_idx]->init();
                            k_games[current_idx]->render(true);
                            break;
                        case PARENT_ACTION_CLOSE:
                            in_parent_ui = false;
                            hal_input_reset_gestures();
                            k_games[current_idx]->render(true);
                            break;
                        case PARENT_ACTION_FULL_REFRESH:
                            hal_display_flush(REFRESH_FULL);
                            break;
                        case PARENT_ACTION_TOGGLE_LIGHT: {
                            int next_lvl = (hal_get_frontlight() > 0) ? 0 : 4;
                            (void)hal_set_frontlight(next_lvl);
                            parent_ui_render(k_games, GAME_COUNT, current_idx,
                                             selected_stage, elapsed_sec, hal_get_frontlight());
                            break;
                        }
                        case PARENT_ACTION_EXIT:
                            s_running = 0;
                            break;
                        case PARENT_ACTION_NONE:
                        default:
                            break;
                    }
                }
            } else if (!in_parent_ui) {
                if (ev.type == INPUT_DRAG && cur->needs_drag) {
                    cur->on_drag(ev.x, ev.y, ev.is_start);
                } else if (ev.type == INPUT_TAP) {
                    cur->on_tap(ev.x, ev.y);
                }
            }
        }

        if (!in_parent_ui && cur->on_tick) {
            cur->on_tick(now_ms);
        } else if (in_parent_ui && !in_guide) {
            uint64_t elapsed_sec = (now_ms >= start_ms) ? ((now_ms - start_ms) / 1000ULL) : 0;
            uint64_t cur_min = elapsed_sec / 60ULL;
            if (cur_min != last_parent_min) {
                last_parent_min = cur_min;
                parent_ui_render(k_games, GAME_COUNT, current_idx,
                                 selected_stage, elapsed_sec, hal_get_frontlight());
            }
        }
    }

    hal_input_close();
    hal_display_close();
    return 0;
#endif
}
