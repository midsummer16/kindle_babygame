#include "hal_input.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/* Gesture state */
static bool s_was_down = false;
static int s_last_drag_x = 0;
static int s_last_drag_y = 0;
static uint64_t s_last_tap_ms = 0;
static bool s_has_tap = false;

static int s_corner_taps = 0;
static uint64_t s_last_corner_ms = 0;
static bool s_has_corner_tap = false;

void hal_input_reset_gestures(void) {
    s_was_down = false;
    s_last_drag_x = 0;
    s_last_drag_y = 0;
    s_last_tap_ms = 0;
    s_has_tap = false;
    s_corner_taps = 0;
    s_last_corner_ms = 0;
    s_has_corner_tap = false;
}

static int clamp_int(int v, int lo, int hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

bool hal_input_process_touch(bool is_down, int sx, int sy, uint64_t now_ms,
                             bool drag_mode, bool allow_parent_trigger, InputEvent *out) {
    if (!out) {
        return false;
    }
    memset(out, 0, sizeof(*out));
    sx = clamp_int(sx, 0, SCREEN_W - 1);
    sy = clamp_int(sy, 0, SCREEN_H - 1);

    bool rising = (!s_was_down && is_down);

    if (rising) {
        /* 1. Check global hidden parent trigger first (bypasses 280ms baby tap debounce) */
        if (allow_parent_trigger) {
            if (sx < INPUT_PARENT_ZONE_SIZE && sy < INPUT_PARENT_ZONE_SIZE) {
                if (!s_has_corner_tap) {
                    s_corner_taps = 1;
                    s_last_corner_ms = now_ms;
                    s_has_corner_tap = true;
                } else {
                    uint64_t gap = (now_ms >= s_last_corner_ms) ? (now_ms - s_last_corner_ms) : 0;
                    if (gap < INPUT_GLITCH_FLOOR_MS) {
                        /* Ignore sub-50ms electrical contact bounce */
                        s_was_down = is_down;
                        return false;
                    }
                    if (gap < INPUT_PARENT_GAP_MS) {
                        s_corner_taps++;
                    } else {
                        s_corner_taps = 1;
                    }
                    s_last_corner_ms = now_ms;
                }
                if (s_corner_taps >= INPUT_PARENT_TAP_COUNT) {
                    s_corner_taps = 0;
                    s_has_corner_tap = false;
                    s_was_down = is_down;
                    out->type = INPUT_PARENT_TRIGGER;
                    out->x = sx;
                    out->y = sy;
                    out->is_start = false;
                    return true;
                }
            } else {
                s_corner_taps = 0;
                s_has_corner_tap = false;
            }
        }

        s_was_down = true;

        /* 2. Drag mode bypasses 280ms tap debounce */
        if (drag_mode) {
            s_last_drag_x = sx;
            s_last_drag_y = sy;
            out->type = INPUT_DRAG;
            out->x = sx;
            out->y = sy;
            out->is_start = true;
            return true;
        }

        /* 3. Standard tap with 280ms debounce */
        if (!s_has_tap || (now_ms >= s_last_tap_ms && (now_ms - s_last_tap_ms) >= INPUT_TAP_DEBOUNCE_MS)) {
            s_last_tap_ms = now_ms;
            s_has_tap = true;
            out->type = INPUT_TAP;
            out->x = sx;
            out->y = sy;
            out->is_start = false;
            return true;
        }
        return false;
    }

    if (is_down && s_was_down && drag_mode) {
        int dx = sx - s_last_drag_x;
        int dy = sy - s_last_drag_y;
        if (dx * dx + dy * dy >= INPUT_DRAG_MIN_DIST_PX * INPUT_DRAG_MIN_DIST_PX) {
            s_last_drag_x = sx;
            s_last_drag_y = sy;
            out->type = INPUT_DRAG;
            out->x = sx;
            out->y = sy;
            out->is_start = false;
            return true;
        }
        return false;
    }

    if (!is_down) {
        s_was_down = false;
    }
    return false;
}

#ifndef HOST_BUILD

#include <errno.h>
#include <fcntl.h>
#include <linux/input.h>
#include <poll.h>
#include <sys/ioctl.h>
#include <unistd.h>

#define MAX_SLOTS 10
#define EV_QUEUE_CAP 64

typedef struct {
    int tracking_id;
    int x;
    int y;
    bool active;
} TouchSlot;

static int s_evfd = -1;
static bool s_is_mt = false;
static int s_min_x = 0, s_max_x = SCREEN_W;
static int s_min_y = 0, s_max_y = SCREEN_H;
static DisplayTouchQuirks s_quirks = { false, false, false };

static int s_cur_slot = 0;
static int s_primary_slot = -1;
static TouchSlot s_slots[MAX_SLOTS];
static bool s_st_down = false;
static int s_st_x = 0;
static int s_st_y = 0;
static bool s_btn_touch = false;

static InputEvent s_queue[EV_QUEUE_CAP];
static int s_q_head = 0;
static int s_q_tail = 0;
static int s_q_count = 0;

static void queue_push(const InputEvent *ev) {
    if (s_q_count >= EV_QUEUE_CAP) {
        return;
    }
    s_queue[s_q_tail] = *ev;
    s_q_tail = (s_q_tail + 1) % EV_QUEUE_CAP;
    s_q_count++;
}

static bool queue_pop(InputEvent *out) {
    if (s_q_count <= 0) {
        return false;
    }
    *out = s_queue[s_q_head];
    s_q_head = (s_q_head + 1) % EV_QUEUE_CAP;
    s_q_count--;
    return true;
}

static inline bool test_bit(const unsigned long *arr, int bit) {
    const unsigned long bits_per_long = sizeof(unsigned long) * 8;
    return (arr[bit / bits_per_long] & (1UL << (bit % bits_per_long))) != 0;
}

static int map_axis(int raw, int min_v, int max_v, int screen_size) {
    if (min_v == 0 && (max_v == screen_size || max_v == screen_size - 1)) {
        return clamp_int(raw, 0, screen_size - 1);
    }
    int span = max_v - min_v;
    if (span <= 0) {
        return clamp_int(raw, 0, screen_size - 1);
    }
    long long scaled = ((long long)(raw - min_v) * (long long)(screen_size - 1)) / span;
    return clamp_int((int)scaled, 0, screen_size - 1);
}

static void map_coords(int raw_x, int raw_y, int *out_x, int *out_y) {
    int nx = map_axis(raw_x, s_min_x, s_max_x, s_quirks.touch_swap_axes ? SCREEN_H : SCREEN_W);
    int ny = map_axis(raw_y, s_min_y, s_max_y, s_quirks.touch_swap_axes ? SCREEN_W : SCREEN_H);
    int sx = s_quirks.touch_swap_axes ? ny : nx;
    int sy = s_quirks.touch_swap_axes ? nx : ny;
    if (s_quirks.touch_mirror_x) {
        sx = (SCREEN_W - 1) - sx;
    }
    if (s_quirks.touch_mirror_y) {
        sy = (SCREEN_H - 1) - sy;
    }
    *out_x = clamp_int(sx, 0, SCREEN_W - 1);
    *out_y = clamp_int(sy, 0, SCREEN_H - 1);
}

uint64_t hal_now_ms(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000ULL + (uint64_t)(ts.tv_nsec / 1000000ULL);
}

static void reset_slot_state(void) {
    s_cur_slot = 0;
    s_primary_slot = -1;
    s_st_down = false;
    s_st_x = 0;
    s_st_y = 0;
    s_btn_touch = false;
    for (int i = 0; i < MAX_SLOTS; i++) {
        s_slots[i].tracking_id = -1;
        s_slots[i].x = 0;
        s_slots[i].y = 0;
        s_slots[i].active = false;
    }
    s_q_head = s_q_tail = s_q_count = 0;
}

int hal_input_init(const DisplayTouchQuirks *quirks) {
    hal_input_close();
    hal_input_reset_gestures();
    reset_slot_state();

    if (quirks) {
        s_quirks = *quirks;
    } else {
        memset(&s_quirks, 0, sizeof(s_quirks));
    }

    int best_fd = -1;
    bool best_mt = false;
    int best_min_x = 0, best_max_x = SCREEN_W;
    int best_min_y = 0, best_max_y = SCREEN_H;

    for (int i = 0; i <= 15; i++) {
        char path[32];
        snprintf(path, sizeof(path), "/dev/input/event%d", i);
        int fd = open(path, O_RDONLY | O_NONBLOCK);
        if (fd < 0) {
            continue;
        }

        unsigned long evbit[(EV_MAX + 7) / (sizeof(unsigned long) * 8) + 1];
        unsigned long absbit[(ABS_MAX + 7) / (sizeof(unsigned long) * 8) + 1];
        memset(evbit, 0, sizeof(evbit));
        memset(absbit, 0, sizeof(absbit));

        if (ioctl(fd, EVIOCGBIT(0, sizeof(evbit)), evbit) < 0 ||
            !test_bit(evbit, EV_ABS) || !test_bit(evbit, EV_KEY)) {
            close(fd);
            continue;
        }

        if (ioctl(fd, EVIOCGBIT(EV_ABS, sizeof(absbit)), absbit) < 0) {
            close(fd);
            continue;
        }

        bool has_mt = test_bit(absbit, ABS_MT_POSITION_X) && test_bit(absbit, ABS_MT_POSITION_Y);
        bool has_st = test_bit(absbit, ABS_X) && test_bit(absbit, ABS_Y);
        if (!has_mt && !has_st) {
            close(fd);
            continue;
        }

        int code_x = has_mt ? ABS_MT_POSITION_X : ABS_X;
        int code_y = has_mt ? ABS_MT_POSITION_Y : ABS_Y;
        struct input_absinfo ax, ay;
        memset(&ax, 0, sizeof(ax));
        memset(&ay, 0, sizeof(ay));
        if (ioctl(fd, EVIOCGABS(code_x), &ax) < 0 ||
            ioctl(fd, EVIOCGABS(code_y), &ay) < 0) {
            close(fd);
            continue;
        }

        /* Prefer multi-touch device over legacy single-touch */
        if (best_fd < 0 || (has_mt && !best_mt)) {
            if (best_fd >= 0) {
                close(best_fd);
            }
            best_fd = fd;
            best_mt = has_mt;
            best_min_x = ax.minimum;
            best_max_x = ax.maximum > ax.minimum ? ax.maximum : SCREEN_W;
            best_min_y = ay.minimum;
            best_max_y = ay.maximum > ay.minimum ? ay.maximum : SCREEN_H;
            if (has_mt) {
                break;
            }
        } else {
            close(fd);
        }
    }

    if (best_fd < 0) {
        fprintf(stderr, "hal_input: no touchscreen device found\n");
        return -1;
    }

    if (ioctl(best_fd, EVIOCGRAB, 1) < 0) {
        fprintf(stderr, "hal_input: warning: EVIOCGRAB failed: %s\n", strerror(errno));
    }

    s_evfd = best_fd;
    s_is_mt = best_mt;
    s_min_x = best_min_x;
    s_max_x = best_max_x;
    s_min_y = best_min_y;
    s_max_y = best_max_y;
    return 0;
}

void hal_input_close(void) {
    if (s_evfd >= 0) {
        (void)ioctl(s_evfd, EVIOCGRAB, 0);
        close(s_evfd);
        s_evfd = -1;
    }
    reset_slot_state();
}

static void handle_syn_report(bool drag_mode, bool allow_parent_trigger, uint64_t now_ms) {
    bool is_down = false;
    int rx = 0, ry = 0;

    if (s_is_mt) {
        if (s_primary_slot >= 0 && s_primary_slot < MAX_SLOTS && s_slots[s_primary_slot].active) {
            is_down = true;
            rx = s_slots[s_primary_slot].x;
            ry = s_slots[s_primary_slot].y;
        } else {
            /* Pick first active slot if primary lifted */
            s_primary_slot = -1;
            for (int i = 0; i < MAX_SLOTS; i++) {
                if (s_slots[i].active) {
                    s_primary_slot = i;
                    is_down = true;
                    rx = s_slots[i].x;
                    ry = s_slots[i].y;
                    break;
                }
            }
            if (!is_down && s_st_down) {
                is_down = true;
                rx = s_st_x;
                ry = s_st_y;
            }
        }
    } else {
        is_down = s_btn_touch;
        rx = s_st_x;
        ry = s_st_y;
    }

    int sx = 0, sy = 0;
    map_coords(rx, ry, &sx, &sy);
    InputEvent ev;
    if (hal_input_process_touch(is_down, sx, sy, now_ms, drag_mode, allow_parent_trigger, &ev)) {
        queue_push(&ev);
    }
}

bool hal_input_poll(bool drag_mode, bool allow_parent_trigger, int timeout_ms, InputEvent *out) {
    if (queue_pop(out)) {
        return true;
    }
    if (s_evfd < 0) {
        return false;
    }

    struct pollfd pfd;
    pfd.fd = s_evfd;
    pfd.events = POLLIN;
    pfd.revents = 0;
    int pr = poll(&pfd, 1, timeout_ms);
    if (pr <= 0 || !(pfd.revents & POLLIN)) {
        return false;
    }

    struct input_event evs[32];
    for (;;) {
        ssize_t n = read(s_evfd, evs, sizeof(evs));
        if (n < 0) {
            if (errno == EAGAIN || errno == EWOULDBLOCK) {
                break;
            }
            break;
        }
        if (n == 0) {
            break;
        }
        int count = (int)(n / (ssize_t)sizeof(evs[0]));
        uint64_t now_ms = hal_now_ms();
        for (int i = 0; i < count; i++) {
            const struct input_event *e = &evs[i];
            if (e->type == EV_ABS) {
                if (e->code == ABS_MT_SLOT) {
                    s_cur_slot = clamp_int(e->value, 0, MAX_SLOTS - 1);
                } else if (e->code == ABS_MT_TRACKING_ID) {
                    if (e->value >= 0) {
                        s_slots[s_cur_slot].tracking_id = e->value;
                        s_slots[s_cur_slot].active = true;
                        if (s_primary_slot < 0) {
                            s_primary_slot = s_cur_slot;
                        }
                    } else {
                        s_slots[s_cur_slot].tracking_id = -1;
                        s_slots[s_cur_slot].active = false;
                        if (s_primary_slot == s_cur_slot) {
                            s_primary_slot = -1;
                        }
                    }
                } else if (e->code == ABS_MT_POSITION_X) {
                    s_slots[s_cur_slot].x = e->value;
                    if (s_cur_slot == 0) {
                        s_st_x = e->value;
                    }
                    if (s_slots[s_cur_slot].tracking_id >= 0) {
                        s_slots[s_cur_slot].active = true;
                    }
                } else if (e->code == ABS_MT_POSITION_Y) {
                    s_slots[s_cur_slot].y = e->value;
                    if (s_cur_slot == 0) {
                        s_st_y = e->value;
                    }
                    if (s_slots[s_cur_slot].tracking_id >= 0) {
                        s_slots[s_cur_slot].active = true;
                    }
                } else if (e->code == ABS_X) {
                    s_st_x = e->value;
                } else if (e->code == ABS_Y) {
                    s_st_y = e->value;
                }
            } else if (e->type == EV_KEY && e->code == BTN_TOUCH) {
                s_btn_touch = (e->value != 0);
                s_st_down = s_btn_touch;
                if (!s_btn_touch && s_is_mt) {
                    /* Ensure all slots release if panel reports BTN_TOUCH=0 */
                    for (int s = 0; s < MAX_SLOTS; s++) {
                        s_slots[s].active = false;
                        s_slots[s].tracking_id = -1;
                    }
                    s_primary_slot = -1;
                }
            } else if (e->type == EV_SYN && e->code == SYN_REPORT) {
                handle_syn_report(drag_mode, allow_parent_trigger, now_ms);
            }
        }
    }

    return queue_pop(out);
}

#else /* HOST_BUILD */

static uint64_t s_mock_time_ms = 1000ULL;

uint64_t hal_now_ms(void) {
    return s_mock_time_ms;
}

void hal_mock_set_time_ms(uint64_t ms) {
    s_mock_time_ms = ms;
}

void hal_mock_advance_ms(uint64_t delta_ms) {
    s_mock_time_ms += delta_ms;
}

int hal_input_init(const DisplayTouchQuirks *quirks) {
    (void)quirks;
    hal_input_reset_gestures();
    return 0;
}

void hal_input_close(void) {
    hal_input_reset_gestures();
}

bool hal_input_poll(bool drag_mode, bool allow_parent_trigger, int timeout_ms, InputEvent *out) {
    (void)drag_mode;
    (void)allow_parent_trigger;
    (void)timeout_ms;
    (void)out;
    return false;
}

#endif /* HOST_BUILD */
