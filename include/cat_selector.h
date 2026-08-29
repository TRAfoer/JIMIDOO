#ifndef CAT_SELECTOR_H
#define CAT_SELECTOR_H

#include <stdbool.h>
#include <stdint.h>

#include "battle_rng.h"
#include "choice_selector.h"
#include "game_config.h"

typedef enum CatChoice {
    CAT_CHOICE_ORANGE = CAT_ORANGE,
    CAT_CHOICE_TABBY = CAT_TABBY,
    CAT_CHOICE_MAODIE = CAT_MAODIE,
    CAT_CHOICE_CHOUJU = CAT_CHOUJU,
    CAT_CHOICE_BANANA = CAT_BANANA,
    CAT_CHOICE_RANDOM = CAT_COUNT
} CatChoice;

bool catSelectorInit(ChoiceSelector *selector, bool allow_random,
                     CatChoice initial);
uint8_t catSelectorCount(const ChoiceSelector *selector);
CatChoice catSelectorChoice(const ChoiceSelector *selector);
CatId catChoiceResolve(CatChoice choice, BattleRng *rng);

#endif
