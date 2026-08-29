#ifndef CRISIS_SELECT_SCENE_H
#define CRISIS_SELECT_SCENE_H

#include <stdbool.h>
#include <stdint.h>

#include "cat_selection.h"

typedef struct CrisisSelectState {
    uint8_t minimum;
    uint8_t maximum;
    uint8_t value;
} CrisisSelectState;

typedef enum CrisisSelectCommand {
    CRISIS_SELECT_NONE,
    CRISIS_SELECT_PREVIOUS,
    CRISIS_SELECT_NEXT,
    CRISIS_SELECT_BACK,
    CRISIS_SELECT_CONFIRM
} CrisisSelectCommand;

typedef enum CrisisSelectSceneResult {
    CRISIS_SELECT_SCENE_UNAVAILABLE,
    CRISIS_SELECT_SCENE_BACK,
    CRISIS_SELECT_SCENE_CONFIRM
} CrisisSelectSceneResult;

void crisisSelectStateInit(CrisisSelectState *state, uint8_t status,
                           uint8_t previous, bool previous_valid);
void crisisSelectApplyCommand(CrisisSelectState *state,
                              CrisisSelectCommand command);
CrisisSelectCommand crisisSelectCommandForKeys(uint32_t keys_down);
CrisisSelectCommand crisisSelectTouchCommandAt(int x, int y);
bool crisisSelectScenePrepare(CatId player_cat);
void crisisSelectSceneDraw(const CatSelectionSession *session, uint8_t status,
                           const CrisisSelectState *state,
                           bool redraw_subscreen, bool save_warning);
CrisisSelectSceneResult crisisSelectSceneRun(CatSelectionSession *session,
                                             uint8_t status,
                                             bool save_warning);

#endif
