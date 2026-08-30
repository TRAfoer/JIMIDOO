#ifndef BUFF_SELECT_SCENE_H
#define BUFF_SELECT_SCENE_H

#include <stdbool.h>
#include <stdint.h>

#include "buff_reward.h"

typedef struct BuffSelectState {
    uint8_t selected;
} BuffSelectState;

typedef enum BuffSelectCommand {
    BUFF_SELECT_NONE,
    BUFF_SELECT_PREVIOUS,
    BUFF_SELECT_NEXT,
    BUFF_SELECT_CONFIRM
} BuffSelectCommand;

typedef enum BuffSelectSceneResult {
    BUFF_SELECT_SCENE_UNAVAILABLE,
    BUFF_SELECT_SCENE_CONFIRM
} BuffSelectSceneResult;

void buffSelectStateInit(BuffSelectState *state);
BuffSelectCommand buffSelectCommandForKeys(uint32_t keys_down);
void buffSelectApplyCommand(BuffSelectState *state, BuffSelectCommand command);
int buffSelectTouchIndexAt(int x, int y);
bool buffSelectTouchConfirmsAt(int x, int y);
bool buffSelectResolve(const BuffSelectState *state,
                       const BuffRewardState *reward, BuffId *selected);
void buffSelectSceneDraw(const BuffSelectState *state,
                         const BuffRewardState *reward,
                         bool redraw_subscreen, bool save_warning);
void buffSelectSceneDrawSaving(void);
BuffSelectSceneResult buffSelectSceneRun(const BuffRewardState *reward,
                                         bool save_warning,
                                         BuffId *selected);

#endif
