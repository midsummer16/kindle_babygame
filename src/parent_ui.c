#include "parent_ui.h"
#include "gfx_draw.h"
#include "hal_display.h"

#include <stdio.h>

typedef struct {
    int x;
    int y;
    int w;
    int h;
} Rect;

/* Stage tabs (4 across) */
static const Rect k_stage_tabs[4] = {
    {  48, 168, 232, 92 },
    { 296, 168, 232, 92 },
    { 544, 168, 232, 92 },
    { 792, 168, 232, 92 }
};

static const char *k_stage_tab_labels[4] = {
    "阶段一",
    "阶段二",
    "阶段三",
    "阶段四"
};

static const char *k_stage_subtitles[4] = {
    "阶段一 · 6-9月龄  (点卡片即玩，点右侧「说明」看玩法)",
    "阶段二 · 9-12月龄 (点卡片即玩，点右侧「说明」看玩法)",
    "阶段三 · 12-18月龄 (点卡片即玩，点右侧「说明」看玩法)",
    "阶段四 · 18-24月龄+ (点卡片即玩，点右侧「说明」看玩法)"
};

/* Up to 6 game cards per stage (2 columns x 3 rows) */
static const Rect k_card_slots[6] = {
    {  48, 336, 472, 188 },
    { 552, 336, 472, 188 },
    {  48, 548, 472, 188 },
    { 552, 548, 472, 188 },
    {  48, 760, 472, 188 },
    { 552, 760, 472, 188 }
};
#define GUIDE_STRIP_W 100

/* Device controls at bottom of View A */
static const Rect k_btn_light     = {  48, 1016, 472, 106 };
static const Rect k_btn_refresh   = { 552, 1016, 472, 106 };
static const Rect k_btn_reset     = {  48, 1142, 472, 106 };
static const Rect k_btn_resume    = { 552, 1142, 472, 106 };
static const Rect k_btn_cur_guide = {  48, 1268, 472, 114 };
static const Rect k_btn_exit      = { 552, 1268, 472, 114 };

/* View B: Guide navigation buttons */
static const Rect k_guide_prev = {  48, 1112, 304, 114 };
static const Rect k_guide_play = { 384, 1112, 304, 114 };
static const Rect k_guide_next = { 720, 1112, 304, 114 };
static const Rect k_guide_back = {  48, 1254, 976, 114 };

static bool hit_rect(const Rect *r, int x, int y) {
    return (x >= r->x && x < r->x + r->w && y >= r->y && y < r->y + r->h);
}

static void draw_button(const Rect *r, const char *label, bool active, int scale) {
    uint8_t bg = active ? COLOR_BLACK : COLOR_WHITE;
    uint8_t fg = active ? COLOR_WHITE : COLOR_BLACK;
    gfx_fill_rounded_rect(r->x, r->y, r->w, r->h, 18, bg);
    gfx_draw_rounded_rect(r->x, r->y, r->w, r->h, 18, 6, COLOR_BLACK);
    gfx_draw_text_centered(r->x, r->y, r->w, r->h, label, scale, fg);
}

static void draw_game_card(const Rect *r, const GameModule *g, bool active) {
    uint8_t bg = active ? COLOR_BLACK : COLOR_WHITE;
    uint8_t fg = active ? COLOR_WHITE : COLOR_BLACK;
    int main_w = r->w - GUIDE_STRIP_W;

    gfx_fill_rounded_rect(r->x, r->y, r->w, r->h, 20, bg);
    gfx_draw_rounded_rect(r->x, r->y, r->w, r->h, 20, 6, COLOR_BLACK);

    /* Vertical divider before right-side Guide strip */
    int div_x = r->x + main_w;
    gfx_fill_rect(div_x - 2, r->y + 16, 4, r->h - 32, fg);

    /* Game name & short 1-line description */
    gfx_draw_text_centered(r->x + 12, r->y + 22, main_w - 24, 80, g->name, 2, fg);
    if (g->short_desc) {
        gfx_draw_text_centered(r->x + 12, r->y + 112, main_w - 24, 52, g->short_desc, 1, fg);
    }

    /* Right strip: "?" + "说明" */
    gfx_draw_text_centered(div_x, r->y + 34, GUIDE_STRIP_W, 56, "?", 2, fg);
    gfx_draw_text_centered(div_x, r->y + 104, GUIDE_STRIP_W, 52, "说明", 1, fg);
}

void parent_ui_render(GameModule *const games[], int game_count, int current_idx,
                      int selected_stage, uint64_t elapsed_sec, int frontlight_level) {
    if (selected_stage < 1 || selected_stage > 4) {
        selected_stage = 1;
    }

    gfx_clear(COLOR_WHITE);

    uint64_t mins = elapsed_sec / 60ULL;
    bool need_rest = (elapsed_sec > 600ULL);

    /* Top header bar: inverted black with rest warning after 10 minutes */
    if (need_rest) {
        gfx_fill_rect(0, 0, SCREEN_W, 152, COLOR_BLACK);
        gfx_draw_text_centered(0, 10, SCREEN_W, 68, "家长控制面板", 2, COLOR_WHITE);
        char status[96];
        snprintf(status, sizeof(status), "已玩: %02llu 分钟  建议休息!", (unsigned long long)mins);
        gfx_draw_text_centered(0, 80, SCREEN_W, 60, status, 2, COLOR_WHITE);
    } else {
        gfx_fill_rect(0, 146, SCREEN_W, 6, COLOR_BLACK);
        gfx_draw_text_centered(0, 10, SCREEN_W, 68, "家长控制面板", 2, COLOR_BLACK);
        char status[96];
        snprintf(status, sizeof(status), "已玩: %02llu 分钟  (共 %d 款游戏)",
                 (unsigned long long)mins, game_count);
        gfx_draw_text_centered(0, 80, SCREEN_W, 58, status, 2, COLOR_BLACK);
    }

    /* 4 Stage tabs */
    for (int s = 0; s < 4; s++) {
        draw_button(&k_stage_tabs[s], k_stage_tab_labels[s], (selected_stage == s + 1), 2);
    }

    /* Stage subtitle line */
    gfx_draw_text_centered(48, 272, SCREEN_W - 96, 54,
                           k_stage_subtitles[selected_stage - 1], 1, COLOR_BLACK);

    /* Render games belonging to selected_stage */
    int slot = 0;
    for (int i = 0; i < game_count && slot < 6; i++) {
        if (games[i]->stage == selected_stage) {
            draw_game_card(&k_card_slots[slot], games[i], (i == current_idx));
            slot++;
        }
    }

    /* Divider before device controls */
    gfx_fill_rect(48, 996, SCREEN_W - 96, 4, COLOR_BLACK);

    /* Device control buttons */
    const char *light_label = (frontlight_level > 0) ? "背光: 微亮" : "背光: 关";
    draw_button(&k_btn_light, light_label, frontlight_level > 0, 2);
    draw_button(&k_btn_refresh, "手动全刷清残影", false, 2);
    draw_button(&k_btn_reset, "重置当前游戏", false, 2);
    draw_button(&k_btn_resume, "返回游戏", true, 2);
    draw_button(&k_btn_cur_guide, "当前游戏玩法说明", false, 2);
    draw_button(&k_btn_exit, "安全退出到桌面", false, 2);

    hal_display_flush(REFRESH_FULL);
}

void parent_ui_render_guide(GameModule *const games[], int game_count, int guide_idx) {
    if (game_count <= 0) return;
    if (guide_idx < 0) guide_idx = 0;
    if (guide_idx >= game_count) guide_idx = game_count - 1;
    const GameModule *g = games[guide_idx];

    gfx_clear(COLOR_WHITE);

    /* Inverted header bar */
    gfx_fill_rect(0, 0, SCREEN_W, 164, COLOR_BLACK);
    char hdr[64];
    snprintf(hdr, sizeof(hdr), "玩法与介绍 (%02d / %02d)", guide_idx + 1, game_count);
    gfx_draw_text_centered(0, 14, SCREEN_W, 64, hdr, 2, COLOR_WHITE);

    char sub[96];
    snprintf(sub, sizeof(sub), "%s · %s", g->name, g->age_range ? g->age_range : "");
    gfx_draw_text_centered(0, 84, SCREEN_W, 68, sub, 2, COLOR_WHITE);

    /* Box 1: Game introduction */
    gfx_draw_rounded_rect(48, 192, 976, 332, 22, 6, COLOR_BLACK);
    gfx_fill_rounded_rect(76, 212, 272, 58, 12, COLOR_BLACK);
    gfx_draw_text_centered(76, 212, 272, 58, "游戏介绍", 2, COLOR_WHITE);
    if (g->intro) {
        gfx_draw_text_multiline(80, 294, 912, 64, g->intro, 2, COLOR_BLACK);
    }

    /* Box 2: Gameplay & parent voice-over script */
    gfx_draw_rounded_rect(48, 552, 976, 528, 22, 6, COLOR_BLACK);
    gfx_fill_rounded_rect(76, 572, 360, 58, 12, COLOR_BLACK);
    gfx_draw_text_centered(76, 572, 360, 58, "玩法与亲子引导", 2, COLOR_WHITE);
    if (g->how_to_play) {
        gfx_draw_text_multiline(80, 656, 912, 64, g->how_to_play, 2, COLOR_BLACK);
    }

    /* Bottom navigation buttons */
    draw_button(&k_guide_prev, "上一款", false, 2);
    draw_button(&k_guide_play, "立即游玩", true, 2);
    draw_button(&k_guide_next, "下一款", false, 2);
    draw_button(&k_guide_back, "返回家长控制面板", false, 2);

    hal_display_flush(REFRESH_FULL);
}

ParentAction parent_ui_handle_tap(GameModule *const games[], int game_count,
                                  int selected_stage, int current_idx, int x, int y) {
    ParentAction act = { PARENT_ACTION_NONE, -1 };

    /* 1. Stage tabs */
    for (int s = 0; s < 4; s++) {
        if (hit_rect(&k_stage_tabs[s], x, y)) {
            act.type = PARENT_ACTION_SELECT_STAGE;
            act.index = s + 1;
            return act;
        }
    }

    /* 2. Game cards in current stage */
    int slot = 0;
    for (int i = 0; i < game_count && slot < 6; i++) {
        if (games[i]->stage != selected_stage) continue;
        const Rect *r = &k_card_slots[slot];
        if (hit_rect(r, x, y)) {
            int guide_x = r->x + (r->w - GUIDE_STRIP_W);
            if (x >= guide_x) {
                act.type = PARENT_ACTION_OPEN_GUIDE;
                act.index = i;
            } else {
                act.type = PARENT_ACTION_SWITCH_GAME;
                act.index = i;
            }
            return act;
        }
        slot++;
    }

    /* 3. Device control buttons */
    if (hit_rect(&k_btn_light, x, y)) {
        act.type = PARENT_ACTION_TOGGLE_LIGHT;
        return act;
    }
    if (hit_rect(&k_btn_refresh, x, y)) {
        act.type = PARENT_ACTION_FULL_REFRESH;
        return act;
    }
    if (hit_rect(&k_btn_reset, x, y)) {
        act.type = PARENT_ACTION_RESET_GAME;
        return act;
    }
    if (hit_rect(&k_btn_resume, x, y)) {
        act.type = PARENT_ACTION_CLOSE;
        return act;
    }
    if (hit_rect(&k_btn_cur_guide, x, y)) {
        act.type = PARENT_ACTION_OPEN_GUIDE;
        act.index = current_idx;
        return act;
    }
    if (hit_rect(&k_btn_exit, x, y)) {
        act.type = PARENT_ACTION_EXIT;
        return act;
    }
    return act;
}

ParentAction parent_ui_guide_handle_tap(int x, int y) {
    ParentAction act = { PARENT_ACTION_NONE, -1 };
    if (hit_rect(&k_guide_prev, x, y)) {
        act.type = PARENT_ACTION_GUIDE_PREV;
        return act;
    }
    if (hit_rect(&k_guide_play, x, y)) {
        act.type = PARENT_ACTION_GUIDE_PLAY;
        return act;
    }
    if (hit_rect(&k_guide_next, x, y)) {
        act.type = PARENT_ACTION_GUIDE_NEXT;
        return act;
    }
    if (hit_rect(&k_guide_back, x, y)) {
        act.type = PARENT_ACTION_GUIDE_BACK;
        return act;
    }
    return act;
}
