#ifndef BABYGAME_HAL_INPUT_H
#define BABYGAME_HAL_INPUT_H

#include <stdbool.h>
#include <stdint.h>
#include "hal_display.h"

#define INPUT_TAP_DEBOUNCE_MS      280U
#define INPUT_GLITCH_FLOOR_MS      50U
#define INPUT_DRAG_MIN_DIST_PX     8
#define INPUT_PARENT_ZONE_SIZE     160
#define INPUT_PARENT_TAP_COUNT     5
#define INPUT_PARENT_GAP_MS        1200U

typedef enum {
    INPUT_NONE = 0,
    INPUT_TAP,
    INPUT_DRAG,
    INPUT_PARENT_TRIGGER
} InputEventType;

typedef struct {
    InputEventType type;
    int x;
    int y;
    bool is_start; /* For INPUT_DRAG: true on finger down, false on motion */
} InputEvent;

int hal_input_init(const DisplayTouchQuirks *quirks);
void hal_input_close(void);
void hal_input_reset_gestures(void);

uint64_t hal_now_ms(void);

/* Poll up to timeout_ms for the next input event. Returns true if an event was emitted. */
bool hal_input_poll(bool drag_mode, bool allow_parent_trigger, int timeout_ms, InputEvent *out);

/* Core gesture state machine shared by evdev path and host unit tests. */
bool hal_input_process_touch(bool is_down, int sx, int sy, uint64_t now_ms,
                             bool drag_mode, bool allow_parent_trigger, InputEvent *out);

#ifdef HOST_BUILD
void hal_mock_set_time_ms(uint64_t ms);
void hal_mock_advance_ms(uint64_t delta_ms);
#endif

#endif /* BABYGAME_HAL_INPUT_H */
