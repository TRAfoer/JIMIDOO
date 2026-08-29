#ifndef CHOICE_SELECTOR_H
#define CHOICE_SELECTOR_H

#include <stdbool.h>
#include <stdint.h>

typedef struct ChoiceOption {
    int value;
} ChoiceOption;

typedef struct ChoiceSelector {
    const ChoiceOption *options;
    uint8_t count;
    uint8_t index;
} ChoiceSelector;

bool choiceSelectorInit(ChoiceSelector *selector,
                        const ChoiceOption *options,
                        uint8_t count,
                        int initial_value);
void choiceSelectorMove(ChoiceSelector *selector, int direction);
int choiceSelectorValue(const ChoiceSelector *selector, int fallback);
uint8_t choiceSelectorIndex(const ChoiceSelector *selector);

#endif
