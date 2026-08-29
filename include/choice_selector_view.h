#ifndef CHOICE_SELECTOR_VIEW_H
#define CHOICE_SELECTOR_VIEW_H

#include <stdbool.h>

typedef struct ChoiceSelectorView {
    int x;
    int y;
    int width;
    int height;
} ChoiceSelectorView;

typedef enum ChoiceSelectorViewCommand {
    CHOICE_VIEW_NONE,
    CHOICE_VIEW_PREVIOUS,
    CHOICE_VIEW_NEXT
} ChoiceSelectorViewCommand;

ChoiceSelectorViewCommand choiceSelectorViewTouchCommandAt(
    const ChoiceSelectorView *view, int x, int y);
void choiceSelectorViewDraw(const ChoiceSelectorView *view,
                            const char *label, bool selected);

#endif
