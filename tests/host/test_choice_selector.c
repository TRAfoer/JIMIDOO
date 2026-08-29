#include <assert.h>
#include <stddef.h>

#include "choice_selector.h"

int main(void)
{
    static const ChoiceOption options[] = {{10}, {20}, {30}};
    ChoiceSelector selector;

    assert(choiceSelectorInit(&selector, options, 3u, 20));
    assert(choiceSelectorValue(&selector, -1) == 20);
    assert(choiceSelectorIndex(&selector) == 1u);
    choiceSelectorMove(&selector, 1);
    assert(choiceSelectorValue(&selector, -1) == 30);
    choiceSelectorMove(&selector, 1);
    assert(choiceSelectorValue(&selector, -1) == 10);
    choiceSelectorMove(&selector, -1);
    assert(choiceSelectorValue(&selector, -1) == 30);
    selector.index = 99u;
    assert(choiceSelectorValue(&selector, -1) == 10);
    choiceSelectorMove(&selector, 1);
    assert(choiceSelectorValue(&selector, -1) == 20);
    assert(!choiceSelectorInit(&selector, NULL, 0u, 10));
    assert(choiceSelectorValue(&selector, 99) == 99);
    return 0;
}
