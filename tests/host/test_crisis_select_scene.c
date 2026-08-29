#include <assert.h>
#include <nds.h>

#include "crisis_select_scene.h"

static void testLegalRangeAndMovement(void)
{
    CrisisSelectState state;

    crisisSelectStateInit(&state, 12u, 99u, false);
    assert(state.minimum == 13u && state.maximum == 15u);
    assert(state.value == 13u);
    crisisSelectApplyCommand(&state, CRISIS_SELECT_PREVIOUS);
    assert(state.value == 15u);
    crisisSelectApplyCommand(&state, CRISIS_SELECT_NEXT);
    assert(state.value == 13u);
    crisisSelectApplyCommand(&state, CRISIS_SELECT_NEXT);
    assert(state.value == 14u);
    crisisSelectStateInit(&state, 12u, 15u, true);
    assert(state.value == 15u);
    crisisSelectStateInit(&state, 12u, 12u, true);
    assert(state.value == 13u);

    crisisSelectStateInit(&state, 255u, 1u, false);
    assert(state.minimum == 255u && state.maximum == 255u);
    crisisSelectApplyCommand(&state, CRISIS_SELECT_NEXT);
    assert(state.value == 255u);
}

static void testKeysAndTouchMatch(void)
{
    assert(crisisSelectCommandForKeys(KEY_LEFT) == CRISIS_SELECT_PREVIOUS);
    assert(crisisSelectCommandForKeys(KEY_RIGHT) == CRISIS_SELECT_NEXT);
    assert(crisisSelectCommandForKeys(KEY_A) == CRISIS_SELECT_CONFIRM);
    assert(crisisSelectCommandForKeys(KEY_B) == CRISIS_SELECT_BACK);
    assert(crisisSelectTouchCommandAt(20, 96) == CRISIS_SELECT_PREVIOUS);
    assert(crisisSelectTouchCommandAt(236, 96) == CRISIS_SELECT_NEXT);
    assert(crisisSelectTouchCommandAt(64, 168) == CRISIS_SELECT_BACK);
    assert(crisisSelectTouchCommandAt(192, 168) == CRISIS_SELECT_CONFIRM);
    assert(crisisSelectTouchCommandAt(128, 20) == CRISIS_SELECT_NONE);
}

int main(void)
{
    testLegalRangeAndMovement();
    testKeysAndTouchMatch();
    return 0;
}
