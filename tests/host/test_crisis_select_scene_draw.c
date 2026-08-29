#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include "crisis_select_scene.h"
#include "graphics_service.h"
#include "localization.h"

static unsigned int top_text_count;
static unsigned int sub_text_count;
static CatId loaded_cat;

int fontTextWidth(const char *text, unsigned int scale)
{ (void)scale; return (int)strlen(text) * 4; }
const char *textGet(GameTextId id)
{ (void)id; return "Label"; }
bool catTextureLoad(CatId cat, CatAction action)
{ loaded_cat = cat; return action == CAT_ACTION_IDLE; }
void catTexturesReset(void) {}
void catTextureDraw(CatId cat, CatAction action, int x, int y, bool flip)
{ (void)action; (void)x; (void)y; assert(cat == loaded_cat); assert(!flip); }
void graphicsFrameBegin(void) {}
void graphicsFrameEnd(void) {}
void graphicsTopFillGradient(uint16_t a, uint16_t b, uint16_t c, uint16_t d)
{ (void)a; (void)b; (void)c; (void)d; }
void graphicsTopFillRect(int x, int y, int w, int h, uint16_t color)
{ (void)x; (void)y; (void)w; (void)h; (void)color; }
void graphicsSubClear(uint16_t color) { (void)color; }
void graphicsSubFillRect(int x, int y, int w, int h, uint16_t color)
{ assert(x >= 0 && y >= 0 && x + w <= 256 && y + h <= 192); (void)color; }
void graphicsTextDrawTop(int x, int y, unsigned int scale, uint16_t color,
                         const char *text)
{ assert(x >= 0 && x < 256 && y >= 0 && y < 192); (void)scale; (void)color; (void)text; ++top_text_count; }
void graphicsTextDrawSub(int x, int y, unsigned int scale, uint16_t color,
                         const char *text)
{ assert(x >= 0 && x < 256 && y >= 0 && y < 192); (void)scale; (void)color; (void)text; ++sub_text_count; }

int main(void)
{
    CatSelectionSession session;
    CrisisSelectState state = {13u, 15u, 13u};
    catSelectionInit(&session, CAT_TABBY, 1u);
    assert(crisisSelectScenePrepare(CAT_TABBY));
    crisisSelectSceneDraw(&session, 12u, &state, true, false);
    assert(loaded_cat == CAT_TABBY);
    assert(top_text_count >= 3u);
    assert(sub_text_count >= 4u);
    return 0;
}
