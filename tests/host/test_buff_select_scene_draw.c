#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include "buff_select_scene.h"
#include "graphics_service.h"
#include "localization.h"

static unsigned int top_text;
static unsigned int sub_text;
static unsigned int saving_panels;
static bool saw_saving_text;

int fontTextWidth(const char *text, unsigned int scale)
{ (void)scale; return (int)strlen(text) * 4; }
const char *textGet(GameTextId id)
{ return id == TEXT_STATUS_SAVING ? "Saving..." : "Label"; }
void graphicsFrameBegin(void) {}
void graphicsFrameEnd(void) {}
void graphicsTopFillGradient(uint16_t a, uint16_t b, uint16_t c, uint16_t d)
{ (void)a; (void)b; (void)c; (void)d; }
void graphicsSubClear(uint16_t color) { (void)color; }
void graphicsSubFillRect(int x, int y, int w, int h, uint16_t color)
{
    assert(x >= 0 && y >= 0 && x + w <= 256 && y + h <= 192);
    if (x == 32 && y == 68 && w == 192 && h == 56) ++saving_panels;
    (void)color;
}
void graphicsTextDrawTop(int x, int y, unsigned int scale, uint16_t color,
                         const char *text)
{ assert(x >= 0 && x < 256 && y >= 0 && y < 192); (void)scale; (void)color; (void)text; ++top_text; }
void graphicsTextDrawSub(int x, int y, unsigned int scale, uint16_t color,
                         const char *text)
{
    assert(x >= 0 && x < 256 && y >= 0 && y < 192);
    assert(x + fontTextWidth(text, scale) <= 256);
    if (strcmp(text, "Saving...") == 0) saw_saving_text = true;
    (void)color; ++sub_text;
}

int main(void)
{
    BuffSelectState state = {1u};
    BuffRewardState reward;
    buffRewardInit(&reward, 4u, 1u);
    reward.choice[0] = BUFF_STRONG;
    reward.choice[1] = BUFF_FIERCE;
    reward.choice[2] = BUFF_AGILE;
    reward.choices_valid = true;
    buffSelectSceneDraw(&state, &reward, true, true);
    assert(top_text >= 3u);
    assert(sub_text >= 5u);
    buffSelectSceneDrawSaving();
    assert(saving_panels == 1u);
    assert(saw_saving_text);
    return 0;
}
