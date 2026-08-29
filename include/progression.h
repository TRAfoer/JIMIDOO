#ifndef PROGRESSION_H
#define PROGRESSION_H

#include <stdbool.h>
#include <stdint.h>

#include "fighter_config.h"
#include "game_config.h"

typedef enum BuffId {
    BUFF_STRONG,
    BUFF_FIERCE,
    BUFF_AGILE,
    BUFF_LOUD_VOICE,
    BUFF_GUM_EXPERT,
    BUFF_DODGE,
    BUFF_DANGER_SENSE,
    BUFF_RAGE_CAPACITY,
    BUFF_COUNT
} BuffId;

typedef struct ProgressionState {
    uint8_t status;
    uint32_t layers[CAT_COUNT][BUFF_COUNT];
} ProgressionState;

void progressionInit(ProgressionState *state);
uint8_t progressionChallengeMin(uint8_t status);
uint8_t progressionChallengeMax(uint8_t status);
uint16_t progressionRewardCount(uint8_t status_before, uint8_t crisis);
void progressionRecordVictory(ProgressionState *state, uint8_t crisis);
void progressionRecordDefeat(ProgressionState *state);
bool progressionBuffEligible(const ProgressionState *state, CatId cat,
                             BuffId buff);
bool progressionApplyBuff(ProgressionState *state, CatId cat, BuffId buff);
FighterSpec progressionPlayerSpec(const ProgressionState *state, CatId cat);

#endif
