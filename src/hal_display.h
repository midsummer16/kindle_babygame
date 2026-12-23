#ifndef BABYGAME_HAL_DISPLAY_H
#define BABYGAME_HAL_DISPLAY_H

#include <stdbool.h>
#include <stdint.h>

#define SCREEN_W 1072
#define SCREEN_H 1448
#define MAX_PARTIAL_BEFORE_FULL 10

#define COLOR_BLACK      0x00U
#define COLOR_DARK_GRAY  0x40U
#define COLOR_MID_GRAY   0x80U
#define COLOR_LIGHT_GRAY 0xC8U
#define COLOR_PALE_GRAY  0xE6U
#define COLOR_WHITE      0xFFU

typedef enum {
    REFRESH_FAST = 0,    /* WFM_DU: non-flashing, fast */
    REFRESH_PARTIAL,     /* WFM_GC16: non-flashing, 16-level grayscale */
    REFRESH_FULL         /* WFM_GC16 + is_flashing: clears ghosting */
} RefreshMode;

typedef struct {
    int x;
    int y;
    int w;
    int h;
} DirtyRect;

typedef struct {
    bool touch_swap_axes;
    bool touch_mirror_x;
    bool touch_mirror_y;
} DisplayTouchQuirks;

int hal_display_init(void);
void hal_display_close(void);
uint8_t *hal_display_canvas(void);
void hal_display_get_touch_quirks(DisplayTouchQuirks *out);

void hal_display_flush(RefreshMode mode);
void hal_display_flush_rect(int x, int y, int w, int h, RefreshMode mode);
void hal_display_reset_partial_count(void);
int hal_display_partial_count(void);

int hal_set_frontlight(int level);
int hal_get_frontlight(void);

#ifdef HOST_BUILD
int hal_display_save_pgm(const char *path);
void hal_mock_display_reset_stats(void);
int hal_mock_display_fast_count(void);
int hal_mock_display_partial_count(void);
int hal_mock_display_full_count(void);
DirtyRect hal_mock_display_last_rect(void);
#endif

#endif /* BABYGAME_HAL_DISPLAY_H */
