#include <assert.h>
#include <stdint.h>

#include "buff_reward.h"

static void testWeightUsesWideDenominator(void)
{
    assert(buffRewardWeight(0u) == UINT32_C(65536));
    assert(buffRewardWeight(1u) == UINT32_C(32768));
    assert(buffRewardWeight(3u) == UINT32_C(16384));
    assert(buffRewardWeight(UINT32_MAX) == 1u);
}

static void testChoicesAreDistinctAndReproducible(void)
{
    ProgressionState progression;
    BuffRewardState first;
    BuffRewardState second;
    unsigned int i;

    progressionInit(&progression);
    buffRewardInit(&first, 256u, UINT32_C(0xB00F1234));
    buffRewardInit(&second, 256u, UINT32_C(0xB00F1234));
    assert(buffRewardGenerate(&first, &progression, CAT_ORANGE));
    assert(buffRewardGenerate(&second, &progression, CAT_ORANGE));
    assert(first.remaining == 256u);
    assert(first.choice[0] != first.choice[1]);
    assert(first.choice[0] != first.choice[2]);
    assert(first.choice[1] != first.choice[2]);
    for (i = 0u; i < 3u; ++i) {
        assert(first.choice[i] == second.choice[i]);
        assert(buffRewardChoice(&first, i) == first.choice[i]);
    }
    assert(buffRewardChoice(&first, 3u) == BUFF_COUNT);
}

static void testCappedBuffsAreExcluded(void)
{
    ProgressionState progression;
    BuffRewardState reward;
    unsigned int i;

    progressionInit(&progression);
    progression.layers[CAT_BANANA][BUFF_AGILE] = 20u;
    progression.layers[CAT_BANANA][BUFF_DODGE] = 40u;
    progression.layers[CAT_BANANA][BUFF_DANGER_SENSE] = 14u;
    buffRewardInit(&reward, 1u, 77u);
    assert(buffRewardGenerate(&reward, &progression, CAT_BANANA));
    for (i = 0u; i < 3u; ++i) {
        assert(reward.choice[i] != BUFF_AGILE);
        assert(reward.choice[i] != BUFF_DODGE);
        assert(reward.choice[i] != BUFF_DANGER_SENSE);
    }
}

static void testAdvanceConsumesOnlyValidChoice(void)
{
    ProgressionState progression;
    BuffRewardState reward;
    BuffId selected;

    progressionInit(&progression);
    buffRewardInit(&reward, 2u, 91u);
    assert(buffRewardGenerate(&reward, &progression, CAT_TABBY));
    assert(!buffRewardAdvance(&reward, &progression, CAT_TABBY, 3u));
    assert(reward.remaining == 2u);
    assert(reward.choices_valid);

    selected = buffRewardChoice(&reward, 1u);
    assert(progression.layers[CAT_TABBY][selected] == 0u);
    assert(buffRewardAdvance(&reward, &progression, CAT_TABBY, 1u));
    assert(progression.layers[CAT_TABBY][selected] == 1u);
    assert(reward.remaining == 1u);
    assert(!reward.choices_valid);
    assert(!buffRewardAdvance(&reward, &progression, CAT_TABBY, 0u));

    assert(buffRewardGenerate(&reward, &progression, CAT_TABBY));
    assert(buffRewardAdvance(&reward, &progression, CAT_TABBY, 0u));
    assert(reward.remaining == 0u);
    assert(!buffRewardGenerate(&reward, &progression, CAT_TABBY));
}

static void testRewardRngDoesNotTouchBattleRng(void)
{
    ProgressionState progression;
    BuffRewardState reward;
    BattleRng battle;
    BattleRng control;

    progressionInit(&progression);
    battleRngSeed(&battle, UINT32_C(0x12345678));
    battleRngSeed(&control, UINT32_C(0x12345678));
    buffRewardInit(&reward, 3u, UINT32_C(0x87654321));
    assert(buffRewardGenerate(&reward, &progression, CAT_MAODIE));
    assert(buffRewardAdvance(&reward, &progression, CAT_MAODIE, 0u));
    assert(buffRewardGenerate(&reward, &progression, CAT_MAODIE));
    assert(battleRngNext(&battle) == battleRngNext(&control));
}

int main(void)
{
    testWeightUsesWideDenominator();
    testChoicesAreDistinctAndReproducible();
    testCappedBuffsAreExcluded();
    testAdvanceConsumesOnlyValidChoice();
    testRewardRngDoesNotTouchBattleRng();
    return 0;
}
