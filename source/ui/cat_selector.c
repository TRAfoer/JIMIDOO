#include "cat_selector.h"

static const ChoiceOption concrete_options[CAT_COUNT] = {
    {CAT_CHOICE_ORANGE}, {CAT_CHOICE_TABBY}, {CAT_CHOICE_MAODIE},
    {CAT_CHOICE_CHOUJU}, {CAT_CHOICE_BANANA}
};

static const ChoiceOption random_options[CAT_COUNT + 1] = {
    {CAT_CHOICE_ORANGE}, {CAT_CHOICE_TABBY}, {CAT_CHOICE_MAODIE},
    {CAT_CHOICE_CHOUJU}, {CAT_CHOICE_BANANA}, {CAT_CHOICE_RANDOM}
};

bool catSelectorInit(ChoiceSelector *selector, bool allow_random,
                     CatChoice initial)
{
    if (!allow_random && initial == CAT_CHOICE_RANDOM) {
        initial = CAT_CHOICE_ORANGE;
    }
    return choiceSelectorInit(selector,
                              allow_random ? random_options : concrete_options,
                              (uint8_t)(allow_random ? CAT_COUNT + 1 : CAT_COUNT),
                              initial);
}

uint8_t catSelectorCount(const ChoiceSelector *selector)
{
    return selector == 0 ? 0u : selector->count;
}

CatChoice catSelectorChoice(const ChoiceSelector *selector)
{
    int value = choiceSelectorValue(selector, CAT_CHOICE_ORANGE);
    if (value < CAT_CHOICE_ORANGE || value > CAT_CHOICE_RANDOM) {
        return CAT_CHOICE_ORANGE;
    }
    return (CatChoice)value;
}

CatId catChoiceResolve(CatChoice choice, BattleRng *rng)
{
    if (choice == CAT_CHOICE_RANDOM) {
        return (CatId)(battleRngNext(rng) % CAT_COUNT);
    }
    if ((unsigned int)choice >= CAT_COUNT) {
        return CAT_ORANGE;
    }
    return (CatId)choice;
}
