#include "buff_reward.h"

#include <stddef.h>

uint32_t buffRewardWeight(uint32_t layers)
{
    uint64_t weight = UINT64_C(65536) / ((uint64_t)layers + 1u);
    return weight == 0u ? 1u : (uint32_t)weight;
}

void buffRewardInit(BuffRewardState *reward, uint16_t count, uint32_t seed)
{
    size_t i;
    if (reward == NULL) {
        return;
    }
    reward->remaining = count;
    for (i = 0u; i < BUFF_REWARD_CHOICE_COUNT; ++i) {
        reward->choice[i] = BUFF_COUNT;
    }
    battleRngSeed(&reward->rng, seed);
    reward->choices_valid = false;
}

bool buffRewardGenerate(BuffRewardState *reward,
                        const ProgressionState *progression, CatId cat)
{
    bool available[BUFF_COUNT];
    uint32_t weights[BUFF_COUNT];
    size_t available_count = 0u;
    size_t i;
    size_t draw;

    if (reward == NULL || progression == NULL || reward->remaining == 0u) {
        return false;
    }
    for (i = 0u; i < BUFF_COUNT; ++i) {
        BuffId buff = (BuffId)i;
        available[i] = progressionBuffEligible(progression, cat, buff);
        weights[i] = available[i]
                         ? buffRewardWeight(progression->layers[cat][buff])
                         : 0u;
        if (available[i]) {
            ++available_count;
        }
    }
    if (available_count < BUFF_REWARD_CHOICE_COUNT) {
        reward->choices_valid = false;
        return false;
    }

    for (draw = 0u; draw < BUFF_REWARD_CHOICE_COUNT; ++draw) {
        uint64_t total = 0u;
        uint64_t roll;
        uint64_t cursor = 0u;
        size_t selected = BUFF_COUNT;

        for (i = 0u; i < BUFF_COUNT; ++i) {
            if (available[i]) {
                total += weights[i];
            }
        }
        roll = (uint64_t)battleRngNext(&reward->rng) % total;
        for (i = 0u; i < BUFF_COUNT; ++i) {
            if (!available[i]) {
                continue;
            }
            cursor += weights[i];
            if (roll < cursor) {
                selected = i;
                break;
            }
        }
        if (selected >= BUFF_COUNT) {
            reward->choices_valid = false;
            return false;
        }
        reward->choice[draw] = (BuffId)selected;
        available[selected] = false;
    }
    reward->choices_valid = true;
    return true;
}

BuffId buffRewardChoice(const BuffRewardState *reward, size_t index)
{
    if (reward == NULL || !reward->choices_valid ||
        index >= BUFF_REWARD_CHOICE_COUNT) {
        return BUFF_COUNT;
    }
    return reward->choice[index];
}

bool buffRewardAdvance(BuffRewardState *reward, ProgressionState *progression,
                       CatId cat, size_t index)
{
    BuffId buff = buffRewardChoice(reward, index);
    if (reward == NULL || progression == NULL || buff == BUFF_COUNT ||
        reward->remaining == 0u ||
        !progressionApplyBuff(progression, cat, buff)) {
        return false;
    }
    --reward->remaining;
    reward->choices_valid = false;
    return true;
}
