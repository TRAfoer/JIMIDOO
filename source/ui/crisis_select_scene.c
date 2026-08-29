#include "crisis_select_scene.h"

#include <stddef.h>
#include <nds.h>

#include "progression.h"

void crisisSelectStateInit(CrisisSelectState *state, uint8_t status,
                           uint8_t previous, bool previous_valid)
{
    if (state == NULL) {
        return;
    }
    state->minimum = progressionChallengeMin(status);
    state->maximum = progressionChallengeMax(status);
    state->value = previous_valid && previous >= state->minimum &&
                           previous <= state->maximum
                       ? previous
                       : state->minimum;
}

void crisisSelectApplyCommand(CrisisSelectState *state,
                              CrisisSelectCommand command)
{
    if (state == NULL || state->minimum >= state->maximum) {
        return;
    }
    if (command == CRISIS_SELECT_PREVIOUS) {
        state->value = state->value <= state->minimum
                           ? state->maximum
                           : (uint8_t)(state->value - 1u);
    } else if (command == CRISIS_SELECT_NEXT) {
        state->value = state->value >= state->maximum
                           ? state->minimum
                           : (uint8_t)(state->value + 1u);
    }
}

CrisisSelectCommand crisisSelectCommandForKeys(uint32_t keys_down)
{
    if ((keys_down & KEY_A) != 0u) return CRISIS_SELECT_CONFIRM;
    if ((keys_down & KEY_B) != 0u) return CRISIS_SELECT_BACK;
    if ((keys_down & KEY_LEFT) != 0u) return CRISIS_SELECT_PREVIOUS;
    if ((keys_down & KEY_RIGHT) != 0u) return CRISIS_SELECT_NEXT;
    return CRISIS_SELECT_NONE;
}

CrisisSelectCommand crisisSelectTouchCommandAt(int x, int y)
{
    if (x < 0 || x >= 256 || y < 0 || y >= 192) {
        return CRISIS_SELECT_NONE;
    }
    if (y >= 144) {
        return x < 128 ? CRISIS_SELECT_BACK : CRISIS_SELECT_CONFIRM;
    }
    if (y >= 72 && y < 136) {
        if (x < 64) return CRISIS_SELECT_PREVIOUS;
        if (x >= 192) return CRISIS_SELECT_NEXT;
    }
    return CRISIS_SELECT_NONE;
}

#ifdef __NDS__
#include "audio_service.h"

CrisisSelectSceneResult crisisSelectSceneRun(CatSelectionSession *session,
                                             uint8_t status,
                                             bool save_warning)
{
    CrisisSelectState state;
    bool dirty = true;
    if (session == NULL || !crisisSelectScenePrepare(session->player_cat)) {
        return CRISIS_SELECT_SCENE_UNAVAILABLE;
    }
    crisisSelectStateInit(&state, status, session->crisis,
                          session->crisis_valid);
    if (!session->crisis_valid || session->crisis != state.value) {
        catSelectionSetCrisis(session, state.value);
    }
    while (1) {
        uint32_t keys;
        CrisisSelectCommand command;
        swiWaitForVBlank();
        scanKeys();
        keys = keysDown();
        command = crisisSelectCommandForKeys(keys);
        if (command == CRISIS_SELECT_NONE && (keys & KEY_TOUCH) != 0u) {
            touchPosition touch;
            touchRead(&touch);
            command = crisisSelectTouchCommandAt(touch.px, touch.py);
        }
        if (command == CRISIS_SELECT_BACK) {
            return CRISIS_SELECT_SCENE_BACK;
        }
        if (command == CRISIS_SELECT_CONFIRM) {
            catSelectionSetCrisis(session, state.value);
            return CRISIS_SELECT_SCENE_CONFIRM;
        }
        if (command == CRISIS_SELECT_PREVIOUS ||
            command == CRISIS_SELECT_NEXT) {
            uint8_t previous = state.value;
            crisisSelectApplyCommand(&state, command);
            if (state.value != previous) {
                catSelectionSetCrisis(session, state.value);
                dirty = true;
            }
        }
        audioUpdate();
        crisisSelectSceneDraw(session, status, &state, dirty, save_warning);
        dirty = false;
    }
}
#else
CrisisSelectSceneResult crisisSelectSceneRun(CatSelectionSession *session,
                                             uint8_t status,
                                             bool save_warning)
{
    (void)session;
    (void)status;
    (void)save_warning;
    return CRISIS_SELECT_SCENE_UNAVAILABLE;
}
#endif
