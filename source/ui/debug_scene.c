#include "debug_scene.h"

#include <stddef.h>
#include <nds.h>
#include "choice_selector_view.h"

bool debugSceneEntryRequested(uint32_t keys_down, uint32_t keys_held)
{ return debugTitleLaunchForKeys(keys_down, keys_held) == DEBUG_TITLE_LAUNCH_MENU; }

DebugTitleLaunch debugTitleLaunchForKeys(uint32_t keys_down,
                                        uint32_t keys_held)
{
    if ((keys_down & KEY_START) == 0u) return DEBUG_TITLE_LAUNCH_NONE;
    return (keys_held & KEY_L) != 0u ? DEBUG_TITLE_LAUNCH_MENU :
                                      DEBUG_TITLE_LAUNCH_QUICK_BATTLE;
}

void debugSceneStateInit(DebugSceneState *state)
{
    if (state == NULL) return;
    state->crisis = 1u;
    state->row = DEBUG_ROW_CRISIS;
    (void)catSelectorInit(&state->player_selector, true, CAT_CHOICE_ORANGE);
    (void)catSelectorInit(&state->enemy_selector, true, CAT_CHOICE_TABBY);
}

DebugSceneCommand debugSceneKeyCommand(uint32_t keys_down)
{
    if ((keys_down & KEY_A) != 0u) return DEBUG_COMMAND_START;
    if ((keys_down & KEY_B) != 0u) return DEBUG_COMMAND_BACK;
    if ((keys_down & KEY_UP) != 0u) return DEBUG_COMMAND_ROW_PREVIOUS;
    if ((keys_down & KEY_DOWN) != 0u) return DEBUG_COMMAND_ROW_NEXT;
    if ((keys_down & KEY_L) != 0u) return DEBUG_COMMAND_MINUS_10;
    if ((keys_down & KEY_R) != 0u) return DEBUG_COMMAND_PLUS_10;
    if ((keys_down & KEY_LEFT) != 0u) return DEBUG_COMMAND_PREVIOUS;
    if ((keys_down & KEY_RIGHT) != 0u) return DEBUG_COMMAND_NEXT;
    return DEBUG_COMMAND_NONE;
}

static void adjustCrisis(DebugSceneState *state, int amount)
{
    int value = state->crisis < 1u ? 1 : state->crisis;
    value += amount;
    if (value < 1) value = 1;
    if (value > 255) value = 255;
    state->crisis = (uint8_t)value;
}

void debugSceneApplyCommand(DebugSceneState *state, DebugSceneCommand command)
{
    ChoiceSelector *selector;
    if (state == NULL) return;
    if (command == DEBUG_COMMAND_ROW_PREVIOUS) {
        state->row = state->row == DEBUG_ROW_CRISIS ? DEBUG_ROW_ENEMY :
                     (DebugSceneRow)(state->row - 1);
        return;
    }
    if (command == DEBUG_COMMAND_ROW_NEXT) {
        state->row = (DebugSceneRow)((state->row + 1) % DEBUG_ROW_COUNT);
        return;
    }
    if (state->row == DEBUG_ROW_CRISIS) {
        if (command == DEBUG_COMMAND_PREVIOUS) adjustCrisis(state, -1);
        if (command == DEBUG_COMMAND_NEXT) adjustCrisis(state, 1);
        if (command == DEBUG_COMMAND_MINUS_10) adjustCrisis(state, -10);
        if (command == DEBUG_COMMAND_PLUS_10) adjustCrisis(state, 10);
        return;
    }
    selector = state->row == DEBUG_ROW_PLAYER ? &state->player_selector :
                                                &state->enemy_selector;
    if (command == DEBUG_COMMAND_PREVIOUS) choiceSelectorMove(selector, -1);
    if (command == DEBUG_COMMAND_NEXT) choiceSelectorMove(selector, 1);
}

void debugSceneApplyTouch(DebugSceneState *state, int x, int y)
{
    ChoiceSelectorView view;
    ChoiceSelectorViewCommand command;
    if (state == NULL || x < 0 || x >= 256 || y < 0 || y >= 132) return;
    if (y < 44) { state->row = DEBUG_ROW_CRISIS; view = (ChoiceSelectorView){8,4,240,36}; }
    else if (y < 88) { state->row = DEBUG_ROW_PLAYER; view = (ChoiceSelectorView){8,44,240,40}; }
    else { state->row = DEBUG_ROW_ENEMY; view = (ChoiceSelectorView){8,88,240,40}; }
    command = choiceSelectorViewTouchCommandAt(&view, x, y);
    if (command == CHOICE_VIEW_PREVIOUS) debugSceneApplyCommand(state, DEBUG_COMMAND_PREVIOUS);
    if (command == CHOICE_VIEW_NEXT) debugSceneApplyCommand(state, DEBUG_COMMAND_NEXT);
}

bool debugSceneResolve(const DebugSceneState *state, BattleRng *rng,
                       DebugBattleSelection *selection)
{
    if (state == NULL || rng == NULL || selection == NULL) return false;
    selection->crisis = state->crisis < 1u ? 1u : state->crisis;
    selection->player_cat = catChoiceResolve(
        catSelectorChoice(&state->player_selector), rng);
    selection->enemy_cat = catChoiceResolve(
        catSelectorChoice(&state->enemy_selector), rng);
    return true;
}
