#include "buff_select_scene.h"

#include <stddef.h>
#include <nds.h>

void buffSelectStateInit(BuffSelectState *state)
{
    if (state != NULL) {
        state->selected = 0u;
    }
}

BuffSelectCommand buffSelectCommandForKeys(uint32_t keys_down)
{
    if ((keys_down & KEY_A) != 0u) return BUFF_SELECT_CONFIRM;
    if ((keys_down & KEY_LEFT) != 0u) return BUFF_SELECT_PREVIOUS;
    if ((keys_down & KEY_RIGHT) != 0u) return BUFF_SELECT_NEXT;
    return BUFF_SELECT_NONE;
}

void buffSelectApplyCommand(BuffSelectState *state, BuffSelectCommand command)
{
    if (state == NULL) {
        return;
    }
    if (command == BUFF_SELECT_PREVIOUS) {
        state->selected = state->selected == 0u
                              ? BUFF_REWARD_CHOICE_COUNT - 1u
                              : (uint8_t)(state->selected - 1u);
    } else if (command == BUFF_SELECT_NEXT) {
        state->selected = (uint8_t)((state->selected + 1u) %
                                    BUFF_REWARD_CHOICE_COUNT);
    }
}

int buffSelectTouchIndexAt(int x, int y)
{
    if (x < 8 || x >= 248) return -1;
    if (y >= 28 && y < 64) return 0;
    if (y >= 66 && y < 102) return 1;
    if (y >= 104 && y < 140) return 2;
    return -1;
}

bool buffSelectTouchConfirmsAt(int x, int y)
{
    return x >= 0 && x < 256 && y >= 144 && y < 192;
}

bool buffSelectResolve(const BuffSelectState *state,
                       const BuffRewardState *reward, BuffId *selected)
{
    BuffId choice;
    if (state == NULL || selected == NULL) {
        return false;
    }
    choice = buffRewardChoice(reward, state->selected);
    if (choice == BUFF_COUNT) {
        return false;
    }
    *selected = choice;
    return true;
}

#ifdef __NDS__
#include "audio_service.h"

BuffSelectSceneResult buffSelectSceneRun(const BuffRewardState *reward,
                                         bool save_warning,
                                         BuffId *selected)
{
    BuffSelectState state;
    bool dirty = true;
    if (reward == NULL || !reward->choices_valid || selected == NULL) {
        return BUFF_SELECT_SCENE_UNAVAILABLE;
    }
    buffSelectStateInit(&state);
    while (1) {
        uint32_t keys;
        BuffSelectCommand command;
        swiWaitForVBlank();
        scanKeys();
        keys = keysDown();
        command = buffSelectCommandForKeys(keys);
        if ((keys & KEY_TOUCH) != 0u) {
            touchPosition touch;
            int index;
            touchRead(&touch);
            index = buffSelectTouchIndexAt(touch.px, touch.py);
            if (index >= 0) {
                state.selected = (uint8_t)index;
                dirty = true;
            } else if (buffSelectTouchConfirmsAt(touch.px, touch.py)) {
                command = BUFF_SELECT_CONFIRM;
            }
        }
        if (command == BUFF_SELECT_CONFIRM &&
            buffSelectResolve(&state, reward, selected)) {
            return BUFF_SELECT_SCENE_CONFIRM;
        }
        if (command == BUFF_SELECT_PREVIOUS || command == BUFF_SELECT_NEXT) {
            buffSelectApplyCommand(&state, command);
            dirty = true;
        }
        audioUpdate();
        buffSelectSceneDraw(&state, reward, dirty, save_warning);
        dirty = false;
    }
}
#else
BuffSelectSceneResult buffSelectSceneRun(const BuffRewardState *reward,
                                         bool save_warning,
                                         BuffId *selected)
{
    (void)reward;
    (void)save_warning;
    (void)selected;
    return BUFF_SELECT_SCENE_UNAVAILABLE;
}
#endif
