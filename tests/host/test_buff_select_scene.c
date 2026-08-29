#include <assert.h>
#include <nds.h>

#include "buff_select_scene.h"

int main(void)
{
    BuffSelectState state;
    BuffRewardState reward;
    BuffId selected;

    buffSelectStateInit(&state);
    assert(state.selected == 0u);
    assert(buffSelectCommandForKeys(KEY_LEFT) == BUFF_SELECT_PREVIOUS);
    assert(buffSelectCommandForKeys(KEY_RIGHT) == BUFF_SELECT_NEXT);
    assert(buffSelectCommandForKeys(KEY_A) == BUFF_SELECT_CONFIRM);
    assert(buffSelectCommandForKeys(KEY_B) == BUFF_SELECT_NONE);
    buffSelectApplyCommand(&state, BUFF_SELECT_PREVIOUS);
    assert(state.selected == 2u);
    buffSelectApplyCommand(&state, BUFF_SELECT_NEXT);
    assert(state.selected == 0u);
    assert(buffSelectTouchIndexAt(128, 44) == 0);
    assert(buffSelectTouchIndexAt(128, 82) == 1);
    assert(buffSelectTouchIndexAt(128, 120) == 2);
    assert(buffSelectTouchIndexAt(128, 10) == -1);
    assert(buffSelectTouchConfirmsAt(128, 168));

    buffRewardInit(&reward, 1u, 1u);
    reward.choice[0] = BUFF_STRONG;
    reward.choice[1] = BUFF_FIERCE;
    reward.choice[2] = BUFF_AGILE;
    reward.choices_valid = true;
    state.selected = 1u;
    assert(buffSelectResolve(&state, &reward, &selected));
    assert(selected == BUFF_FIERCE);
    reward.choices_valid = false;
    assert(!buffSelectResolve(&state, &reward, &selected));
    return 0;
}
