#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include "choice_selector_view.h"
#include "graphics_service.h"

static unsigned int fill_count;
static unsigned int text_count;
static char last_text[32];

int fontTextWidth(const char *text, unsigned int scale)
{ (void)scale; return (int)strlen(text) * 4; }
void graphicsSubFillRect(int x, int y, int w, int h, uint16_t color)
{ (void)x; (void)y; (void)w; (void)h; (void)color; ++fill_count; }
void graphicsTextDrawSub(int x, int y, unsigned int scale, uint16_t color,
                         const char *text)
{
    (void)x; (void)y; (void)scale; (void)color;
    ++text_count;
    strcpy_s(last_text, sizeof(last_text), text);
}

int main(void)
{
    ChoiceSelectorView view = {20, 40, 200, 48};
    assert(choiceSelectorViewTouchCommandAt(&view, 20, 50) ==
           CHOICE_VIEW_PREVIOUS);
    assert(choiceSelectorViewTouchCommandAt(&view, 219, 50) ==
           CHOICE_VIEW_NEXT);
    assert(choiceSelectorViewTouchCommandAt(&view, 120, 50) ==
           CHOICE_VIEW_NONE);
    assert(choiceSelectorViewTouchCommandAt(&view, 10, 50) ==
           CHOICE_VIEW_NONE);
    choiceSelectorViewDraw(&view, "Tabby Cat", true);
    assert(fill_count == 1u);
    assert(text_count == 3u);
    assert(strcmp(last_text, ">") == 0);
    return 0;
}
