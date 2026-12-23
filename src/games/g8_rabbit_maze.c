#include "games/game_interface.h"
#include "gfx_draw.h"
#include "hal_display.h"
#include "assets/sprites_1bit.h"

#include <stdlib.h>
#include <string.h>

#define MAZE_MAX_N  4
#define MAZE_SIZE   960
#define MAZE_ORIGIN_X ((SCREEN_W - MAZE_SIZE) / 2)   /* 56 */
#define MAZE_ORIGIN_Y ((SCREEN_H - MAZE_SIZE) / 2)   /* 244 */
#define WALL_THICK  20

/* Wall bits: bit0=North, bit1=East, bit2=South, bit3=West (1 = wall present) */
#define W_N (1U << 0)
#define W_E (1U << 1)
#define W_S (1U << 2)
#define W_W (1U << 3)
#define W_ALL (W_N | W_E | W_S | W_W)

static uint8_t s_walls[MAZE_MAX_N][MAZE_MAX_N];
static int s_n = 3;
static int s_level = 0;
static int s_rab_r = 0;
static int s_rab_c = 0;
static bool s_won = false;

static int cell_size(void) {
    return MAZE_SIZE / s_n;
}

static void generate_maze_dfs(void) {
    s_n = (s_level < 3) ? 3 : 4;
    for (int r = 0; r < s_n; r++) {
        for (int c = 0; c < s_n; c++) {
            s_walls[r][c] = W_ALL;
        }
    }

    bool visited[MAZE_MAX_N][MAZE_MAX_N];
    memset(visited, 0, sizeof(visited));

    int stack_r[MAZE_MAX_N * MAZE_MAX_N];
    int stack_c[MAZE_MAX_N * MAZE_MAX_N];
    int sp = 0;

    visited[0][0] = true;
    stack_r[sp] = 0;
    stack_c[sp] = 0;
    sp++;

    const int dr[4] = { -1, 0, 1, 0 };
    const int dc[4] = { 0, 1, 0, -1 };
    const uint8_t w_here[4] = { W_N, W_E, W_S, W_W };
    const uint8_t w_opp[4]  = { W_S, W_W, W_N, W_E };

    while (sp > 0) {
        int cr = stack_r[sp - 1];
        int cc = stack_c[sp - 1];

        int dirs[4];
        int dcount = 0;
        for (int d = 0; d < 4; d++) {
            int nr = cr + dr[d];
            int nc = cc + dc[d];
            if (nr >= 0 && nr < s_n && nc >= 0 && nc < s_n && !visited[nr][nc]) {
                dirs[dcount++] = d;
            }
        }

        if (dcount == 0) {
            sp--;
            continue;
        }

        int pick = dirs[game_rand_range(0, dcount)];
        int nr = cr + dr[pick];
        int nc = cc + dc[pick];
        s_walls[cr][cc] &= (uint8_t)(~w_here[pick]);
        s_walls[nr][nc] &= (uint8_t)(~w_opp[pick]);
        visited[nr][nc] = true;
        stack_r[sp] = nr;
        stack_c[sp] = nc;
        sp++;
    }

    s_rab_r = 0;
    s_rab_c = 0;
    s_won = false;
}

bool g8_maze_is_open(int r1, int c1, int r2, int c2) {
    if (r1 < 0 || r1 >= s_n || c1 < 0 || c1 >= s_n ||
        r2 < 0 || r2 >= s_n || c2 < 0 || c2 >= s_n) {
        return false;
    }
    int dr = r2 - r1;
    int dc = c2 - c1;
    if (abs(dr) + abs(dc) != 1) {
        return false;
    }
    if (dr == -1) return ((s_walls[r1][c1] & W_N) == 0) && ((s_walls[r2][c2] & W_S) == 0);
    if (dr ==  1) return ((s_walls[r1][c1] & W_S) == 0) && ((s_walls[r2][c2] & W_N) == 0);
    if (dc ==  1) return ((s_walls[r1][c1] & W_E) == 0) && ((s_walls[r2][c2] & W_W) == 0);
    return ((s_walls[r1][c1] & W_W) == 0) && ((s_walls[r2][c2] & W_E) == 0);
}

bool g8_maze_verify_solvable(void) {
    /* 1. Verify wall symmetry across all adjacent pairs */
    for (int r = 0; r < s_n; r++) {
        for (int c = 0; c < s_n; c++) {
            if (r + 1 < s_n) {
                bool a = (s_walls[r][c] & W_S) != 0;
                bool b = (s_walls[r + 1][c] & W_N) != 0;
                if (a != b) return false;
            }
            if (c + 1 < s_n) {
                bool a = (s_walls[r][c] & W_E) != 0;
                bool b = (s_walls[r][c + 1] & W_W) != 0;
                if (a != b) return false;
            }
        }
    }

    /* 2. BFS reachability from (0,0) to (n-1,n-1) */
    bool seen[MAZE_MAX_N][MAZE_MAX_N];
    memset(seen, 0, sizeof(seen));
    int qr[MAZE_MAX_N * MAZE_MAX_N];
    int qc[MAZE_MAX_N * MAZE_MAX_N];
    int head = 0, tail = 0;
    qr[tail] = 0;
    qc[tail] = 0;
    tail++;
    seen[0][0] = true;

    const int dr[4] = { -1, 0, 1, 0 };
    const int dc[4] = { 0, 1, 0, -1 };

    while (head < tail) {
        int r = qr[head];
        int c = qc[head];
        head++;
        if (r == s_n - 1 && c == s_n - 1) {
            return true;
        }
        for (int d = 0; d < 4; d++) {
            int nr = r + dr[d];
            int nc = c + dc[d];
            if (nr >= 0 && nr < s_n && nc >= 0 && nc < s_n &&
                !seen[nr][nc] && g8_maze_is_open(r, c, nr, nc)) {
                seen[nr][nc] = true;
                qr[tail] = nr;
                qc[tail] = nc;
                tail++;
            }
        }
    }
    return false;
}

int g8_maze_grid_size(void) {
    return s_n;
}

void g8_maze_get_rabbit_pos(int *row, int *col) {
    if (row) *row = s_rab_r;
    if (col) *col = s_rab_c;
}

void g8_maze_cell_center(int row, int col, int *cx, int *cy) {
    int cs = cell_size();
    if (cx) *cx = MAZE_ORIGIN_X + col * cs + cs / 2;
    if (cy) *cy = MAZE_ORIGIN_Y + row * cs + cs / 2;
}

static void draw_cell_content(int r, int c) {
    int cs = cell_size();
    int x = MAZE_ORIGIN_X + c * cs + WALL_THICK / 2 + 4;
    int y = MAZE_ORIGIN_Y + r * cs + WALL_THICK / 2 + 4;
    int w = cs - WALL_THICK - 8;
    int h = cs - WALL_THICK - 8;

    gfx_fill_rect(x, y, w, h, COLOR_WHITE);

    int scale = (s_n == 3) ? 4 : 3;
    int dim = 64 * scale;
    int sx = MAZE_ORIGIN_X + c * cs + (cs - dim) / 2;
    int sy = MAZE_ORIGIN_Y + r * cs + (cs - dim) / 2;

    if (r == s_rab_r && c == s_rab_c) {
        gfx_draw_sprite_1bit(&SPRITE_RABBIT, sx, sy, scale, false, COLOR_BLACK, COLOR_WHITE, true);
    } else if (r == s_n - 1 && c == s_n - 1) {
        gfx_draw_sprite_1bit(&SPRITE_CARROT, sx, sy, scale, false, COLOR_BLACK, COLOR_WHITE, true);
    }
}

static void draw_all_walls(void) {
    int cs = cell_size();
    int hw = WALL_THICK / 2;
    /* Outer bold frame */
    gfx_draw_rect(MAZE_ORIGIN_X - hw, MAZE_ORIGIN_Y - hw,
                  MAZE_SIZE + WALL_THICK, MAZE_SIZE + WALL_THICK,
                  WALL_THICK, COLOR_BLACK);

    for (int r = 0; r < s_n; r++) {
        for (int c = 0; c < s_n; c++) {
            int x0 = MAZE_ORIGIN_X + c * cs;
            int y0 = MAZE_ORIGIN_Y + r * cs;
            if (c + 1 < s_n && (s_walls[r][c] & W_E)) {
                gfx_fill_rect(x0 + cs - hw, y0 - hw, WALL_THICK, cs + WALL_THICK, COLOR_BLACK);
            }
            if (r + 1 < s_n && (s_walls[r][c] & W_S)) {
                gfx_fill_rect(x0 - hw, y0 + cs - hw, cs + WALL_THICK, WALL_THICK, COLOR_BLACK);
            }
        }
    }
}

static void draw_win_screen(void) {
    gfx_clear(COLOR_WHITE);
    gfx_draw_rounded_rect(48, 84, SCREEN_W - 96, SCREEN_H - 168, 40, 20, COLOR_BLACK);

    /* Big celebratory stars */
    gfx_fill_star(210, 250, 74, 30, COLOR_BLACK);
    gfx_fill_star(SCREEN_W - 210, 250, 74, 30, COLOR_BLACK);
    gfx_fill_star(210, 1180, 60, 25, COLOR_BLACK);
    gfx_fill_star(SCREEN_W - 210, 1180, 60, 25, COLOR_BLACK);

    /* Title */
    gfx_draw_text_centered(0, 180, SCREEN_W, 120, "小兔吃萝卜!", 3, COLOR_BLACK);

    /* Draw rabbit & carrot side-by-side cleanly centered */
    gfx_draw_sprite_1bit(&SPRITE_RABBIT, 146, 440, 6, false, COLOR_BLACK, COLOR_WHITE, true);
    gfx_draw_sprite_1bit(&SPRITE_CARROT, 542, 440, 6, false, COLOR_BLACK, COLOR_WHITE, true);

    /* Happy smiley + prompt */
    gfx_draw_smiley(SCREEN_W / 2, 980, 96, COLOR_BLACK, COLOR_WHITE);
    gfx_draw_text_centered(0, 1140, SCREEN_W, 90, "点击屏幕继续下一关", 2, COLOR_BLACK);
}

static void g8_init(void) {
    s_level = 0;
    do {
        generate_maze_dfs();
    } while (!g8_maze_verify_solvable());
}

static void g8_render(bool force_full_refresh) {
    if (s_won) {
        draw_win_screen();
        hal_display_flush(REFRESH_FULL);
        return;
    }
    gfx_clear(COLOR_WHITE);
    gfx_draw_text_centered(0, 90, SCREEN_W, 90, "小兔找萝卜", 3, COLOR_BLACK);
    for (int r = 0; r < s_n; r++) {
        for (int c = 0; c < s_n; c++) {
            draw_cell_content(r, c);
        }
    }
    draw_all_walls();
    hal_display_flush(force_full_refresh ? REFRESH_FULL : REFRESH_PARTIAL);
}

static void g8_on_tap(int x, int y) {
    if (s_won) {
        s_level++;
        do {
            generate_maze_dfs();
        } while (!g8_maze_verify_solvable());
        g8_render(true);
        return;
    }

    if (x < MAZE_ORIGIN_X || x >= MAZE_ORIGIN_X + MAZE_SIZE ||
        y < MAZE_ORIGIN_Y || y >= MAZE_ORIGIN_Y + MAZE_SIZE) {
        return;
    }

    int cs = cell_size();
    int tc = (x - MAZE_ORIGIN_X) / cs;
    int tr = (y - MAZE_ORIGIN_Y) / cs;

    if (!g8_maze_is_open(s_rab_r, s_rab_c, tr, tc)) {
        return;
    }

    int old_r = s_rab_r;
    int old_c = s_rab_c;
    s_rab_r = tr;
    s_rab_c = tc;

    if (s_rab_r == s_n - 1 && s_rab_c == s_n - 1) {
        s_won = true;
        draw_win_screen();
        hal_display_flush(REFRESH_FULL);
        return;
    }

    draw_cell_content(old_r, old_c);
    draw_cell_content(s_rab_r, s_rab_c);

    int min_r = old_r < s_rab_r ? old_r : s_rab_r;
    int max_r = old_r > s_rab_r ? old_r : s_rab_r;
    int min_c = old_c < s_rab_c ? old_c : s_rab_c;
    int max_c = old_c > s_rab_c ? old_c : s_rab_c;

    int rx = MAZE_ORIGIN_X + min_c * cs;
    int ry = MAZE_ORIGIN_Y + min_r * cs;
    int rw = (max_c - min_c + 1) * cs;
    int rh = (max_r - min_r + 1) * cs;
    hal_display_flush_rect(rx, ry, rw, rh, REFRESH_PARTIAL);
}

static void g8_on_drag(int x, int y, bool is_start) {
    (void)x;
    (void)y;
    (void)is_start;
}

GameModule g8_rabbit_maze = {
    .id = "g8_rabbit_maze",
    .name = "小兔找萝卜",
    .stage = 4,
    .needs_drag = false,
    .init = g8_init,
    .on_tap = g8_on_tap,
    .on_drag = g8_on_drag,
    .render = g8_render,
    .on_tick = 0,
    .age_range = "18-24月龄+",
    .short_desc = "路径规划小迷宫",
    .intro = "前3关为3x3简单迷宫，第4关起升级4x4，算法自动保证每一关都100%有通路可达。",
    .how_to_play = "1. 点击小兔上下左右相邻且无墙阻挡的格子，一步步跳向右下角胡萝卜。\n2. 吃到萝卜后全屏庆祝，点击任意处生成下一张随机迷宫。"
};
