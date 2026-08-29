#include "progression_flow.h"

FormalTransition progressionFlowApplyBattleResult(
    ProgressionState *progression, BattleResult result, uint8_t crisis)
{
    FormalTransition transition = {
        FORMAL_ROUTE_CRISIS_SELECT, 0u, false
    };
    if (progression == NULL) {
        return transition;
    }
    if (result == BATTLE_PLAYER_WIN) {
        transition.reward_count = progressionRewardCount(progression->status,
                                                          crisis);
        progressionRecordVictory(progression, crisis);
        transition.route = FORMAL_ROUTE_REWARDS;
        transition.save_required = true;
    } else if (result == BATTLE_PLAYER_DEAD) {
        progressionRecordDefeat(progression);
        transition.route = FORMAL_ROUTE_CAT_SELECT;
        transition.save_required = true;
    }
    return transition;
}
