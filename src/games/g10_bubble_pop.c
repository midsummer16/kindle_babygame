#include "games/game_interface.h"
#include "gfx_draw.h"
#include "hal_display.h"
#include "hal_input.h"

#include <math.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

#define BUBBLE_COUNT     6
#define POP_ANIM_MS      180U
#define RESPAWN_DELAY_MS 400U
#define HIT_PADDING      35

typedef enum {
    BUBBLE_ALIVE = 0,
    BUBBLE_POPPING,
    BUBBLE_GONE
} BubbleState;

typedef struct {
    int cx;
    int cy;
    int r;
    BubbleState state;
    uint64_t pop_end_ms;
} Bubble;

static Bubble s_bubbles[BUBBLE_COUNT];
static bool s_respawn_waiting = false;
static uint64_t s_respawn_at_ms = 0;

static void draw_bubble_gloss(int cx, int cy, int r) {
    /* Glossy curved highlight arc on top-left inside bubble */
    int hr = (r * 62) / 100;
    int thick = r / 11;
    if (thick < 6) thick = 6;
    int prev_x = 0, prev_y = 0;
    const int steps = 8;
    for (int i = 0; i <= steps; i++) {
        double deg = 200.0 + (55.0 * (double)i / (double)steps);
        double rad = deg * M_PI / 180.0;
        int px = cx + (int)lround((double)hr * cos(rad));
        int py = cy + (int)lround((double)hr * sin(rad));
        if (i > 0) {
            gfx_draw_line_thick(prev_x, prev_y, px, py, thick, COLOR_BLACK);
        }
        prev_x = px;
        prev_y = py;
    }
    gfx_fill_circle(cx - (r * 30) / 100, cy - (r * 42) / 100, thick / 2 + 2, COLOR_BLACK);
}

static void draw_bubble(const Bubble *b) {
    int pad = b->r + 22;
    gfx_fill_rect(b->cx - pad, b->cy - pad, pad * 2, pad * 2, COLOR_WHITE);

    if (b->state == BUBBLE_ALIVE) {
        gfx_fill_circle(b->cx, b->cy, b->r, COLOR_WHITE);
        gfx_draw_circle(b->cx, b->cy, b->r, 12, COLOR_BLACK);
        draw_bubble_gloss(b->cx, b->cy, b->r);
    } else if (b->state == BUBBLE_POPPING) {
        /* 1-frame starburst pop effect */
        for (int i = 0; i < 8; i++) {
            double ang = (double)i * (M_PI / 4.0);
            int x0 = b->cx + (int)lround((double)(b->r * 32 / 100) * cos(ang));
            int y0 = b->cy + (int)lround((double)(b->r * 32 / 100) * sin(ang));
            int x1 = b->cx + (int)lround((double)(b->r + 12) * cos(ang));
            int y1 = b->cy + (int)lround((double)(b->r + 12) * sin(ang));
            gfx_draw_line_thick(x0, y0, x1, y1, 10, COLOR_BLACK);
        }
        gfx_fill_star(b->cx, b->cy, b->r * 42 / 100, b->r * 18 / 100, COLOR_BLACK);
    }
}

static void spawn_bubbles(void) {
    s_respawn_waiting = false;
    s_respawn_at_ms = 0;
    for (int i = 0; i < BUBBLE_COUNT; i++) {
        int r = game_rand_range(85, 136);
        int cx = SCREEN_W / 2;
        int cy = SCREEN_H / 2;
        bool placed = false;
        for (int tries = 0; tries < 200; tries++) {
            int tx = game_rand_range(r + 48, SCREEN_W - r - 48);
            int ty = game_rand_range(r + 72, SCREEN_H - r - 72);
            bool ok = true;
            for (int j = 0; j < i; j++) {
                long long dx = (long long)tx - s_bubbles[j].cx;
                long long dy = (long long)ty - s_bubbles[j].cy;
                long long min_d = (long long)(r + s_bubbles[j].r + 44);
                if (dx * dx + dy * dy < min_d * min_d) {
                    ok = false;
                    break;
                }
            }
            if (ok) {
                cx = tx;
                cy = ty;
                placed = true;
                break;
            }
        }
        if (!placed) {
            /* Deterministic well-spaced fallback grid (2x3) */
            int col = i % 2;
            int row = i / 2;
            cx = 280 + col * 512;
            cy = 280 + row * 440;
            r = 105;
        }
        s_bubbles[i].cx = cx;
        s_bubbles[i].cy = cy;
        s_bubbles[i].r = r;
        s_bubbles[i].state = BUBBLE_ALIVE;
        s_bubbles[i].pop_end_ms = 0;
    }
}

static void g10_init(void) {
    spawn_bubbles();
}

static void g10_render(bool force_full_refresh) {
    (void)force_full_refresh;
    gfx_clear(COLOR_WHITE);
    for (int i = 0; i < BUBBLE_COUNT; i++) {
        if (s_bubbles[i].state != BUBBLE_GONE) {
            draw_bubble(&s_bubbles[i]);
        }
    }
    hal_display_flush(REFRESH_FULL);
}

static void check_all_popped(uint64_t now_ms) {
    for (int i = 0; i < BUBBLE_COUNT; i++) {
        if (s_bubbles[i].state != BUBBLE_GONE) {
            return;
        }
    }
    if (!s_respawn_waiting) {
        s_respawn_waiting = true;
        s_respawn_at_ms = now_ms + RESPAWN_DELAY_MS;
    }
}

static void g10_on_tap(int x, int y) {
    if (s_respawn_waiting) {
        spawn_bubbles();
        g10_render(true);
        return;
    }
    uint64_t now_ms = hal_now_ms();
    for (int i = 0; i < BUBBLE_COUNT; i++) {
        Bubble *b = &s_bubbles[i];
        if (b->state != BUBBLE_ALIVE) {
            continue;
        }
        long long dx = (long long)x - b->cx;
        long long dy = (long long)y - b->cy;
        long long hit_r = (long long)(b->r + HIT_PADDING);
        if (dx * dx + dy * dy <= hit_r * hit_r) {
            b->state = BUBBLE_POPPING;
            b->pop_end_ms = now_ms + POP_ANIM_MS;
            draw_bubble(b);
            int pad = b->r + 22;
            hal_display_flush_rect(b->cx - pad, b->cy - pad, pad * 2, pad * 2, REFRESH_FAST);
            return;
        }
    }
}

static void g10_on_tick(uint64_t now_ms) {
    for (int i = 0; i < BUBBLE_COUNT; i++) {
        Bubble *b = &s_bubbles[i];
        if (b->state == BUBBLE_POPPING && now_ms >= b->pop_end_ms) {
            b->state = BUBBLE_GONE;
            int pad = b->r + 22;
            gfx_fill_rect(b->cx - pad, b->cy - pad, pad * 2, pad * 2, COLOR_WHITE);
            hal_display_flush_rect(b->cx - pad, b->cy - pad, pad * 2, pad * 2, REFRESH_FAST);
            check_all_popped(now_ms);
        }
    }
    if (s_respawn_waiting && now_ms >= s_respawn_at_ms) {
        spawn_bubbles();
        g10_render(true);
    }
}

static void g10_on_drag(int x, int y, bool is_start) {
    (void)x;
    (void)y;
    (void)is_start;
}

GameModule g10_bubble_pop = {
    .id = "g10_bubble_pop",
    .name = "戳泡泡",
    .stage = 2,
    .needs_drag = false,
    .init = g10_init,
    .on_tap = g10_on_tap,
    .on_drag = g10_on_drag,
    .render = g10_render,
    .on_tick = g10_on_tick,
    .age_range = "9-12月龄",
    .short_desc = "精准指戳戳破",
    .intro = "屏幕上浮现6个大小不一的粗线泡泡，锻炼食指指戳和手眼追踪，局刷极快无闪烁。",
    .how_to_play = "1. 戳中任意泡泡会变成爆裂星芒并消失；6个全部戳完会自动吹出新一屏泡泡。\n2. 家长陪玩：每戳破一个配音「啵！破掉啦！」"
};
