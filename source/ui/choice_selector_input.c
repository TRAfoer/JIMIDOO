#include "choice_selector_view.h"

#include <stddef.h>

ChoiceSelectorViewCommand choiceSelectorViewTouchCommandAt(
    const ChoiceSelectorView *view, int x, int y)
{
    int quarter;
    if (view == NULL || view->width <= 0 || view->height <= 0 ||
        x < view->x || x >= view->x + view->width ||
        y < view->y || y >= view->y + view->height) return CHOICE_VIEW_NONE;
    quarter = view->width / 4;
    if (x < view->x + quarter) return CHOICE_VIEW_PREVIOUS;
    if (x >= view->x + view->width - quarter) return CHOICE_VIEW_NEXT;
    return CHOICE_VIEW_NONE;
}
