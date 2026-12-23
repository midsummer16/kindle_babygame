#ifndef BABYGAME_PARENT_UI_H
#define BABYGAME_PARENT_UI_H

#include <stdbool.h>
#include <stdint.h>
#include "games/game_interface.h"

typedef enum {
    PARENT_ACTION_NONE = 0,
    PARENT_ACTION_CLOSE,
    PARENT_ACTION_SELECT_STAGE,
    PARENT_ACTION_SWITCH_GAME,
    PARENT_ACTION_OPEN_GUIDE,
    PARENT_ACTION_GUIDE_PREV,
    PARENT_ACTION_GUIDE_NEXT,
    PARENT_ACTION_GUIDE_PLAY,
    PARENT_ACTION_GUIDE_BACK,
    PARENT_ACTION_RESET_GAME,
    PARENT_ACTION_FULL_REFRESH,
    PARENT_ACTION_TOGGLE_LIGHT,
    PARENT_ACTION_EXIT
} ParentActionType;

typedef struct {
    ParentActionType type;
    int index; /* stage (1..4) or game_index (0..game_count-1) */
} ParentAction;

void parent_ui_render(GameModule *const games[], int game_count, int current_idx,
                      int selected_stage, uint64_t elapsed_sec, int frontlight_level);

void parent_ui_render_guide(GameModule *const games[], int game_count, int guide_idx);

ParentAction parent_ui_handle_tap(GameModule *const games[], int game_count,
                                  int selected_stage, int current_idx, int x, int y);

ParentAction parent_ui_guide_handle_tap(int x, int y);

#endif /* BABYGAME_PARENT_UI_H */
