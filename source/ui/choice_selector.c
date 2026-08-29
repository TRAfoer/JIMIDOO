#include "choice_selector.h"

#include <stddef.h>

bool choiceSelectorInit(ChoiceSelector *selector,
                        const ChoiceOption *options,
                        uint8_t count,
                        int initial_value)
{
    uint8_t index;

    if (selector == NULL) {
        return false;
    }
    selector->options = options;
    selector->count = count;
    selector->index = 0u;
    if (options == NULL || count == 0u) {
        selector->options = NULL;
        selector->count = 0u;
        return false;
    }
    for (index = 0u; index < count; ++index) {
        if (options[index].value == initial_value) {
            selector->index = index;
            break;
        }
    }
    return true;
}

void choiceSelectorMove(ChoiceSelector *selector, int direction)
{
    if (selector == NULL || selector->options == NULL ||
        selector->count == 0u || direction == 0) {
        return;
    }
    if (selector->index >= selector->count) {
        selector->index = 0u;
    }
    if (direction > 0) {
        selector->index = (uint8_t)((selector->index + 1u) % selector->count);
    } else if (selector->index == 0u) {
        selector->index = (uint8_t)(selector->count - 1u);
    } else {
        --selector->index;
    }
}

int choiceSelectorValue(const ChoiceSelector *selector, int fallback)
{
    if (selector == NULL || selector->options == NULL ||
        selector->count == 0u) {
        return fallback;
    }
    return selector->options[selector->index < selector->count ?
                             selector->index : 0u].value;
}

uint8_t choiceSelectorIndex(const ChoiceSelector *selector)
{
    if (selector == NULL || selector->index >= selector->count) {
        return 0u;
    }
    return selector->index;
}
