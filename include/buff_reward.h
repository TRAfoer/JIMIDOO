#ifndef BUFF_REWARD_H
#define BUFF_REWARD_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "battle_rng.h"
#include "progression.h"

enum { BUFF_REWARD_CHOICE_COUNT = 3 };

typedef struct BuffRewardState {
    uint16_t remaining;
    BuffId choice[BUFF_REWARD_CHOICE_COUNT];
    BattleRng rng;
    bool choices_valid;
} BuffRewardState;

uint32_t buffRewardWeight(uint32_t layers);
void buffRewardInit(BuffRewardState *reward, uint16_t count, uint32_t seed);
bool buffRewardGenerate(BuffRewardState *reward,
                        const ProgressionState *progression, CatId cat);
BuffId buffRewardChoice(const BuffRewardState *reward, size_t index);
bool buffRewardAdvance(BuffRewardState *reward, ProgressionState *progression,
                       CatId cat, size_t index);

#endif
