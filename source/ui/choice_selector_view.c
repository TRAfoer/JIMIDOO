#include "choice_selector_view.h"

#include <stddef.h>

#include <nds.h>

#include "font_layout.h"
#include "graphics_service.h"

void choiceSelectorViewDraw(const ChoiceSelectorView *view,
                            const char *label, bool selected)
{
    uint16_t panel;
    uint16_t text_color = RGB15(31, 29, 23);
    int label_x;
    int text_y;

    if (view == NULL || label == NULL || view->width <= 0 ||
        view->height <= 0) {
        return;
    }
    panel = selected ? RGB15(7, 20, 20) : RGB15(7, 9, 13);
    graphicsSubFillRect(view->x, view->y, view->width, view->height, panel);
    label_x = view->x + (view->width - fontTextWidth(label, FONT_SCALE_HALF)) / 2;
    text_y = view->y + (view->height - 8) / 2;
    graphicsTextDrawSub(label_x, text_y, FONT_SCALE_HALF, text_color, label);
    graphicsTextDrawSub(view->x + 8, text_y, FONT_SCALE_HALF, text_color, "<");
    graphicsTextDrawSub(view->x + view->width - 12, text_y,
                        FONT_SCALE_HALF, text_color, ">");
}
