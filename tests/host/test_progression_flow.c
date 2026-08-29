#include <assert.h>

#include "progression_flow.h"

static void testVictoryUsesPrebattleStatus(void)
{
    ProgressionState progression;
    FormalTransition transition;
    progressionInit(&progression);
    progression.status = 12u;
    transition = progressionFlowApplyBattleResult(
        &progression, BATTLE_PLAYER_WIN, 15u);
    assert(progression.status == 15u);
    assert(transition.route == FORMAL_ROUTE_REWARDS);
    assert(transition.reward_count == 4u);
    assert(transition.save_required);
}

static void testDefeatAndAbort(void)
{
    ProgressionState progression;
    ProgressionState before;
    FormalTransition transition;
    progressionInit(&progression);
    progression.status = 12u;
    progression.layers[CAT_TABBY][BUFF_FIERCE] = 7u;
    transition = progressionFlowApplyBattleResult(
        &progression, BATTLE_PLAYER_DEAD, 15u);
    assert(progression.status == 7u);
    assert(progression.layers[CAT_TABBY][BUFF_FIERCE] == 7u);
    assert(transition.route == FORMAL_ROUTE_CAT_SELECT);
    assert(transition.reward_count == 0u);
    assert(transition.save_required);

    before = progression;
    transition = progressionFlowApplyBattleResult(
        &progression, BATTLE_ABORTED, 15u);
    assert(progression.status == before.status);
    assert(progression.layers[CAT_TABBY][BUFF_FIERCE] == 7u);
    assert(transition.route == FORMAL_ROUTE_CRISIS_SELECT);
    assert(transition.reward_count == 0u);
    assert(!transition.save_required);
}

int main(void)
{
    testVictoryUsesPrebattleStatus();
    testDefeatAndAbort();
    return 0;
}
