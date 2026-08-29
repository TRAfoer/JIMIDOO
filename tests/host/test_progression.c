#include <assert.h>
#include <limits.h>
#include <stdint.h>

#include "progression.h"

static void testChallengeWindowAndBattleResults(void)
{
    ProgressionState state;

    progressionInit(&state);
    assert(state.status == 0u);
    assert(progressionChallengeMin(0u) == 1u);
    assert(progressionChallengeMax(0u) == 5u);
    assert(progressionChallengeMin(5u) == 6u);
    assert(progressionChallengeMax(5u) == 10u);
    assert(progressionChallengeMin(12u) == 13u);
    assert(progressionChallengeMax(12u) == 15u);
    assert(progressionChallengeMin(254u) == 255u);
    assert(progressionChallengeMax(254u) == 255u);
    assert(progressionChallengeMin(255u) == 255u);
    assert(progressionChallengeMax(255u) == 255u);

    assert(progressionRewardCount(12u, 15u) == 4u);
    assert(progressionRewardCount(15u, 15u) == 1u);
    assert(progressionRewardCount(255u, 255u) == 1u);
    assert(progressionRewardCount(0u, 255u) == 256u);

    state.status = 12u;
    state.layers[CAT_ORANGE][BUFF_STRONG] = 9u;
    progressionRecordVictory(&state, 15u);
    assert(state.status == 15u);
    progressionRecordDefeat(&state);
    assert(state.status == 10u);
    assert(state.layers[CAT_ORANGE][BUFF_STRONG] == 9u);
    state.status = 3u;
    progressionRecordDefeat(&state);
    assert(state.status == 0u);
    progressionRecordDefeat(&state);
    assert(state.status == 0u);
}

static void testEachCatOwnsItsBuffs(void)
{
    ProgressionState state;
    FighterSpec orange;
    FighterSpec tabby;

    progressionInit(&state);
    state.layers[CAT_ORANGE][BUFF_STRONG] = 2u;
    state.layers[CAT_ORANGE][BUFF_FIERCE] = 3u;
    state.layers[CAT_ORANGE][BUFF_AGILE] = 4u;
    state.layers[CAT_ORANGE][BUFF_LOUD_VOICE] = 5u;
    state.layers[CAT_ORANGE][BUFF_GUM_EXPERT] = 6u;
    state.layers[CAT_ORANGE][BUFF_DODGE] = 7u;
    state.layers[CAT_ORANGE][BUFF_DANGER_SENSE] = 8u;
    state.layers[CAT_ORANGE][BUFF_RAGE_CAPACITY] = 9u;

    orange = progressionPlayerSpec(&state, CAT_ORANGE);
    assert(orange.max_hp == 70);
    assert(orange.attack == 18);
    assert(orange.action_cd_frames == 108u);
    assert(orange.rage_per_tick == 10);
    assert(orange.heal_per_tick == 27);
    assert(orange.dodge_percent == 14);
    assert(orange.warning_percent == 70);
    assert(orange.rage_cap == 145);
    assert(orange.counter_percent == 40);

    tabby = progressionPlayerSpec(&state, CAT_TABBY);
    assert(tabby.max_hp == 65);
    assert(tabby.attack == 16);
    assert(tabby.action_cd_frames == 120u);
    assert(tabby.dodge_percent == 0);
    assert(tabby.warning_percent == 30);
}

static void testCapsAndSaturation(void)
{
    ProgressionState state;
    FighterSpec spec;

    progressionInit(&state);
    state.layers[CAT_ORANGE][BUFF_STRONG] = UINT32_MAX;
    state.layers[CAT_ORANGE][BUFF_FIERCE] = UINT32_MAX;
    state.layers[CAT_ORANGE][BUFF_AGILE] = UINT32_MAX;
    state.layers[CAT_ORANGE][BUFF_LOUD_VOICE] = UINT32_MAX;
    state.layers[CAT_ORANGE][BUFF_GUM_EXPERT] = UINT32_MAX;
    state.layers[CAT_ORANGE][BUFF_DODGE] = UINT32_MAX;
    state.layers[CAT_ORANGE][BUFF_DANGER_SENSE] = UINT32_MAX;
    state.layers[CAT_ORANGE][BUFF_RAGE_CAPACITY] = UINT32_MAX;
    spec = progressionPlayerSpec(&state, CAT_ORANGE);
    assert(spec.max_hp == INT_MAX);
    assert(spec.attack == INT_MAX);
    assert(spec.action_cd_frames == 30u);
    assert(spec.rage_per_tick == INT_MAX);
    assert(spec.heal_per_tick == INT_MAX);
    assert(spec.dodge_percent == 80);
    assert(spec.warning_percent == 100);
    assert(spec.rage_cap == INT_MAX);

    assert(!progressionBuffEligible(&state, CAT_ORANGE, BUFF_AGILE));
    assert(!progressionBuffEligible(&state, CAT_ORANGE, BUFF_DODGE));
    assert(!progressionBuffEligible(&state, CAT_ORANGE,
                                    BUFF_DANGER_SENSE));
    assert(progressionBuffEligible(&state, CAT_ORANGE, BUFF_STRONG));
    assert(progressionApplyBuff(&state, CAT_ORANGE, BUFF_STRONG));
    assert(state.layers[CAT_ORANGE][BUFF_STRONG] == UINT32_MAX);
    assert(!progressionApplyBuff(&state, CAT_ORANGE, BUFF_AGILE));
    assert(!progressionApplyBuff(&state, CAT_COUNT, BUFF_STRONG));
    assert(!progressionApplyBuff(&state, CAT_ORANGE, BUFF_COUNT));
}

static void testExactEligibilityBoundaries(void)
{
    ProgressionState state;

    progressionInit(&state);
    state.layers[CAT_BANANA][BUFF_AGILE] = 19u;
    assert(progressionBuffEligible(&state, CAT_BANANA, BUFF_AGILE));
    assert(progressionApplyBuff(&state, CAT_BANANA, BUFF_AGILE));
    assert(!progressionBuffEligible(&state, CAT_BANANA, BUFF_AGILE));

    state.layers[CAT_TABBY][BUFF_DODGE] = 39u;
    assert(progressionBuffEligible(&state, CAT_TABBY, BUFF_DODGE));
    assert(progressionApplyBuff(&state, CAT_TABBY, BUFF_DODGE));
    assert(!progressionBuffEligible(&state, CAT_TABBY, BUFF_DODGE));

    state.layers[CAT_MAODIE][BUFF_DANGER_SENSE] = 13u;
    assert(progressionBuffEligible(&state, CAT_MAODIE,
                                   BUFF_DANGER_SENSE));
    assert(progressionApplyBuff(&state, CAT_MAODIE,
                                BUFF_DANGER_SENSE));
    assert(!progressionBuffEligible(&state, CAT_MAODIE,
                                    BUFF_DANGER_SENSE));
}

int main(void)
{
    testChallengeWindowAndBattleResults();
    testEachCatOwnsItsBuffs();
    testCapsAndSaturation();
    testExactEligibilityBoundaries();
    return 0;
}
