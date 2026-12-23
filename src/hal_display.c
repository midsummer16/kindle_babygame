#include "hal_display.h"

#include <stdio.h>
#include <string.h>

static uint8_t s_canvas[SCREEN_W * SCREEN_H];
static uint8_t s_rect_buf[SCREEN_W * SCREEN_H];
static int s_partial_count = 0;
static int s_frontlight_level = 0;
static DisplayTouchQuirks s_quirks = { false, false, false };

#ifndef HOST_BUILD

#include "fbink.h"
#include <stdlib.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

static int s_fbfd = FBFD_AUTO;
static FBInkConfig s_base_cfg;

static void make_cfg(FBInkConfig *cfg, RefreshMode mode) {
    *cfg = s_base_cfg;
    cfg->is_quiet = true;
    cfg->ignore_alpha = true;
    cfg->dithering_mode = HWD_PASSTHROUGH;
    cfg->no_refresh = false;
    switch (mode) {
        case REFRESH_FAST:
            cfg->wfm_mode = WFM_DU;
            cfg->is_flashing = false;
            break;
        case REFRESH_PARTIAL:
            cfg->wfm_mode = WFM_GC16;
            cfg->is_flashing = false;
            break;
        case REFRESH_FULL:
        default:
            cfg->wfm_mode = WFM_GC16;
            cfg->is_flashing = true;
            break;
    }
}

int hal_display_init(void) {
    memset(s_canvas, COLOR_WHITE, sizeof(s_canvas));
    memset(&s_base_cfg, 0, sizeof(s_base_cfg));
    s_base_cfg.is_quiet = true;
    s_base_cfg.ignore_alpha = true;
    s_base_cfg.dithering_mode = HWD_PASSTHROUGH;

    s_fbfd = fbink_open();
    if (s_fbfd < 0) {
        fprintf(stderr, "hal_display: fbink_open failed (%d)\n", s_fbfd);
        return -1;
    }
    if (fbink_init(s_fbfd, &s_base_cfg) != 0) {
        fprintf(stderr, "hal_display: fbink_init failed\n");
        fbink_close(s_fbfd);
        s_fbfd = FBFD_AUTO;
        return -1;
    }

    FBInkState state;
    memset(&state, 0, sizeof(state));
    fbink_get_state(&s_base_cfg, &state);
    s_quirks.touch_swap_axes = state.touch_swap_axes;
    s_quirks.touch_mirror_x = state.touch_mirror_x;
    s_quirks.touch_mirror_y = state.touch_mirror_y;

    s_partial_count = 0;
    s_frontlight_level = 0;
    return 0;
}

void hal_display_close(void) {
    if (s_fbfd >= 0) {
        fbink_close(s_fbfd);
        s_fbfd = FBFD_AUTO;
    }
}

void hal_display_flush(RefreshMode mode) {
    if (s_fbfd < 0) {
        return;
    }
    RefreshMode eff = mode;
    if (eff == REFRESH_PARTIAL) {
        s_partial_count++;
        if (s_partial_count >= MAX_PARTIAL_BEFORE_FULL) {
            eff = REFRESH_FULL;
            s_partial_count = 0;
        }
    } else if (eff == REFRESH_FULL) {
        s_partial_count = 0;
    }

    FBInkConfig cfg;
    make_cfg(&cfg, eff);
    (void)fbink_print_raw_data(s_fbfd, s_canvas, SCREEN_W, SCREEN_H,
                               (size_t)SCREEN_W * (size_t)SCREEN_H, 0, 0, &cfg);
}

void hal_display_flush_rect(int x, int y, int w, int h, RefreshMode mode) {
    if (s_fbfd < 0 || w <= 0 || h <= 0) {
        return;
    }
    int x0 = x < 0 ? 0 : x;
    int y0 = y < 0 ? 0 : y;
    int x1 = x + w > SCREEN_W ? SCREEN_W : x + w;
    int y1 = y + h > SCREEN_H ? SCREEN_H : y + h;
    if (x0 >= x1 || y0 >= y1) {
        return;
    }

    if (mode == REFRESH_FULL) {
        hal_display_flush(REFRESH_FULL);
        return;
    }
    if (mode == REFRESH_PARTIAL) {
        s_partial_count++;
        if (s_partial_count >= MAX_PARTIAL_BEFORE_FULL) {
            hal_display_flush(REFRESH_FULL);
            return;
        }
    }

    int rw = x1 - x0;
    int rh = y1 - y0;
    if (rw == SCREEN_W && rh == SCREEN_H) {
        FBInkConfig cfg;
        make_cfg(&cfg, mode);
        (void)fbink_print_raw_data(s_fbfd, s_canvas, SCREEN_W, SCREEN_H,
                                   (size_t)SCREEN_W * (size_t)SCREEN_H, 0, 0, &cfg);
        return;
    }

    /* Pack tightly without row stride padding, as required by fbink_print_raw_data */
    for (int row = 0; row < rh; row++) {
        memcpy(s_rect_buf + (size_t)row * (size_t)rw,
               s_canvas + (size_t)(y0 + row) * (size_t)SCREEN_W + (size_t)x0,
               (size_t)rw);
    }

    FBInkConfig cfg;
    make_cfg(&cfg, mode);
    (void)fbink_print_raw_data(s_fbfd, s_rect_buf, rw, rh,
                               (size_t)rw * (size_t)rh,
                               (short int)x0, (short int)y0, &cfg);
}

int hal_set_frontlight(int level) {
    if (level < 0) level = 0;
    if (level > 24) level = 24;
    char val[16];
    snprintf(val, sizeof(val), "%d", level);

    pid_t pid = fork();
    if (pid == 0) {
        execlp("lipc-set-prop", "lipc-set-prop",
               "com.lab126.powerd", "flIntensity", val, (char *)NULL);
        _exit(127);
    }
    if (pid < 0) {
        return -1;
    }
    int status = 0;
    if (waitpid(pid, &status, 0) < 0) {
        return -1;
    }
    s_frontlight_level = level;
    return (WIFEXITED(status) && WEXITSTATUS(status) == 0) ? 0 : -1;
}

#else /* HOST_BUILD */

static int s_mock_fast = 0;
static int s_mock_partial = 0;
static int s_mock_full = 0;
static DirtyRect s_mock_last_rect = { 0, 0, 0, 0 };

int hal_display_init(void) {
    memset(s_canvas, COLOR_WHITE, sizeof(s_canvas));
    memset(s_rect_buf, COLOR_WHITE, sizeof(s_rect_buf));
    s_partial_count = 0;
    s_frontlight_level = 0;
    s_quirks.touch_swap_axes = false;
    s_quirks.touch_mirror_x = false;
    s_quirks.touch_mirror_y = false;
    hal_mock_display_reset_stats();
    return 0;
}

void hal_display_close(void) {
    /* Nothing to close in host mock */
}

void hal_display_flush(RefreshMode mode) {
    RefreshMode eff = mode;
    if (eff == REFRESH_PARTIAL) {
        s_partial_count++;
        if (s_partial_count >= MAX_PARTIAL_BEFORE_FULL) {
            eff = REFRESH_FULL;
            s_partial_count = 0;
        }
    } else if (eff == REFRESH_FULL) {
        s_partial_count = 0;
    }

    if (eff == REFRESH_FAST) {
        s_mock_fast++;
    } else if (eff == REFRESH_PARTIAL) {
        s_mock_partial++;
    } else {
        s_mock_full++;
    }
    s_mock_last_rect.x = 0;
    s_mock_last_rect.y = 0;
    s_mock_last_rect.w = SCREEN_W;
    s_mock_last_rect.h = SCREEN_H;
}

void hal_display_flush_rect(int x, int y, int w, int h, RefreshMode mode) {
    if (w <= 0 || h <= 0) {
        return;
    }
    int x0 = x < 0 ? 0 : x;
    int y0 = y < 0 ? 0 : y;
    int x1 = x + w > SCREEN_W ? SCREEN_W : x + w;
    int y1 = y + h > SCREEN_H ? SCREEN_H : y + h;
    if (x0 >= x1 || y0 >= y1) {
        return;
    }

    if (mode == REFRESH_FULL) {
        hal_display_flush(REFRESH_FULL);
        return;
    }
    if (mode == REFRESH_PARTIAL) {
        s_partial_count++;
        if (s_partial_count >= MAX_PARTIAL_BEFORE_FULL) {
            hal_display_flush(REFRESH_FULL);
            return;
        }
        s_mock_partial++;
    } else {
        s_mock_fast++;
    }

    int rw = x1 - x0;
    int rh = y1 - y0;
    for (int row = 0; row < rh; row++) {
        memcpy(s_rect_buf + (size_t)row * (size_t)rw,
               s_canvas + (size_t)(y0 + row) * (size_t)SCREEN_W + (size_t)x0,
               (size_t)rw);
    }
    s_mock_last_rect.x = x0;
    s_mock_last_rect.y = y0;
    s_mock_last_rect.w = rw;
    s_mock_last_rect.h = rh;
}

int hal_set_frontlight(int level) {
    if (level < 0) level = 0;
    if (level > 24) level = 24;
    s_frontlight_level = level;
    return 0;
}

int hal_display_save_pgm(const char *path) {
    FILE *fp = fopen(path, "wb");
    if (!fp) {
        return -1;
    }
    fprintf(fp, "P5\n%d %d\n255\n", SCREEN_W, SCREEN_H);
    size_t total = (size_t)SCREEN_W * (size_t)SCREEN_H;
    size_t written = fwrite(s_canvas, 1, total, fp);
    fclose(fp);
    return written == total ? 0 : -1;
}

void hal_mock_display_reset_stats(void) {
    s_mock_fast = 0;
    s_mock_partial = 0;
    s_mock_full = 0;
    s_mock_last_rect.x = 0;
    s_mock_last_rect.y = 0;
    s_mock_last_rect.w = 0;
    s_mock_last_rect.h = 0;
}

int hal_mock_display_fast_count(void) { return s_mock_fast; }
int hal_mock_display_partial_count(void) { return s_mock_partial; }
int hal_mock_display_full_count(void) { return s_mock_full; }
DirtyRect hal_mock_display_last_rect(void) { return s_mock_last_rect; }

#endif /* HOST_BUILD */

uint8_t *hal_display_canvas(void) {
    return s_canvas;
}

void hal_display_get_touch_quirks(DisplayTouchQuirks *out) {
    if (out) {
        *out = s_quirks;
    }
}

void hal_display_reset_partial_count(void) {
    s_partial_count = 0;
}

int hal_display_partial_count(void) {
    return s_partial_count;
}

int hal_get_frontlight(void) {
    return s_frontlight_level;
}
