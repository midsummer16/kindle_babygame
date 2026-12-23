#ifndef BABYGAME_GAME_INTERFACE_H
#define BABYGAME_GAME_INTERFACE_H

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    const char *id;
    const char *name;
    int stage;          /* 1..4 */
    bool needs_drag;    /* true for drawing board */
    void (*init)(void);
    void (*on_tap)(int x, int y);
    void (*on_drag)(int x, int y, bool is_start);
    void (*render)(bool force_full_refresh);
    void (*on_tick)(uint64_t now_ms); /* optional timer hook */
    const char *age_range;
    const char *short_desc;
    const char *intro;
    const char *how_to_play;
} GameModule;

#define GAME_COUNT 16

void game_srand(uint32_t seed);
uint32_t game_rand_u32(void);
int game_rand_range(int lo, int hi_exclusive);

/* Stage 1: 6-9 months */
extern GameModule g1_tap_flip;
extern GameModule g2_giant_ball;
extern GameModule g9_day_night;

/* Stage 2: 9-12 months */
extern GameModule g3_peekaboo;
extern GameModule g4_star_sky;
extern GameModule g10_bubble_pop;

/* Stage 3: 12-18 months */
extern GameModule g5_finger_draw;
extern GameModule g6_two_choice;
extern GameModule g11_sticker_stamp;
extern GameModule g12_feed_animal;

/* Stage 4: 18-24+ months */
extern GameModule g7_odd_one_out;
extern GameModule g8_rabbit_maze;
extern GameModule g13_shadow_match;
extern GameModule g14_memory_flip;
extern GameModule g15_size_order;
extern GameModule g16_connect_dots;

/* Exposed for deterministic testing & verification */
bool g8_maze_verify_solvable(void);
int g8_maze_grid_size(void);
void g8_maze_get_rabbit_pos(int *row, int *col);
void g8_maze_cell_center(int row, int col, int *cx, int *cy);
bool g8_maze_is_open(int r1, int c1, int r2, int c2);

#endif /* BABYGAME_GAME_INTERFACE_H */
